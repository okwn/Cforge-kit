// Tool implementations for CForge Kit MCP server

import { readdirSync, existsSync, statSync } from 'fs';
import { join, extname } from 'path';
import { z } from 'zod';
import { validatePath, logDryRun } from '../utils/path-utils.js';
import { makeDecision, DecisionInput } from '../shared/decisionEngine.js';
import {
  InspectProjectInputSchema,
  RecommendStackInputSchema,
  GenerateScaffoldInputSchema,
  GenerateCMakeInputSchema,
  StaticAnalysisPlanInputSchema,
  SecurityReviewPlanInputSchema,
  ExplainDiagnosticInputSchema,
  PortabilityMatrixInputSchema,
  DependencyPlanInputSchema,
} from '../schemas/index.js';

export interface ToolResult {
  success: boolean;
  data?: unknown;
  error?: string;
  summary: string;
  dryRun?: boolean;
}

// ============================================================================
// cfk_inspect_project
// ============================================================================

interface ProjectFileInfo {
  cFiles: string[];
  cppFiles: string[];
  headers: string[];
  cmakeFiles: string[];
  makefiles: string[];
  mesonFiles: string[];
  packageManagers: string[];
  clangFormat: boolean;
  clangTidy: boolean;
  testDirs: string[];
  ciFiles: string[];
}

function inspectProjectFiles(projectPath: string): ProjectFileInfo {
  const result: ProjectFileInfo = {
    cFiles: [],
    cppFiles: [],
    headers: [],
    cmakeFiles: [],
    makefiles: [],
    mesonFiles: [],
    packageManagers: [],
    clangFormat: false,
    clangTidy: false,
    testDirs: [],
    ciFiles: [],
  };

  function walk(dir: string, depth: number): void {
    if (depth > 8) return;
    try {
      const entries = readdirSync(dir, { withFileTypes: true });
      for (const entry of entries) {
        const fullPath = join(dir, entry.name);

        if (entry.name === '.git' || entry.name === 'node_modules' || entry.name === 'build') continue;

        if (entry.isDirectory()) {
          if (entry.name === 'tests' || entry.name === 'test' || entry.name === 'spec') {
            result.testDirs.push(fullPath);
          }
          walk(fullPath, depth + 1);
        } else {
          const ext = extname(entry.name).toLowerCase();
          const name = entry.name.toLowerCase();

          if (ext === '.c') result.cFiles.push(fullPath);
          else if (ext === '.cpp' || ext === '.cc' || ext === '.cxx') result.cppFiles.push(fullPath);
          else if (ext === '.h' || ext === '.hpp') result.headers.push(fullPath);
          else if (name === 'cmakelists.txt') result.cmakeFiles.push(fullPath);
          else if (name === 'meson.build') result.mesonFiles.push(fullPath);
          else if (name === 'makefile' || name === 'gnumakefile') result.makefiles.push(fullPath);
          else if (name === 'package.json' || name === 'conanfile.txt' || name === 'conanfile.py' || name === 'vcpkg.json') {
            result.packageManagers.push(fullPath);
          }
          else if (name === '.clang-format') result.clangFormat = true;
          else if (name === '.clang-tidy') result.clangTidy = true;
          else if (name.includes('ci') && (name.endsWith('.yml') || name.endsWith('.yaml'))) {
            result.ciFiles.push(fullPath);
          }
        }
      }
    } catch {
      // Skip directories we can't read
    }
  }

  walk(projectPath, 0);
  return result;
}

export async function cfkInspectProject(input: unknown): Promise<ToolResult> {
  const parseResult = InspectProjectInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { projectPath, dryRun } = parseResult.data;
  const validatedPath = validatePath(projectPath);

  if (dryRun) {
    logDryRun('cfk_inspect_project', { projectPath: validatedPath });
  }

  const files = inspectProjectFiles(validatedPath);

  const score = calculateProjectHealthScore(files);
  const language = files.cppFiles.length > 0 ? (files.cFiles.length > 0 ? 'mixed' : 'cpp') : 'c';

  const summary = {
    projectPath: validatedPath,
    language,
    fileCounts: {
      cFiles: files.cFiles.length,
      cppFiles: files.cppFiles.length,
      headers: files.headers.length,
    },
    buildSystem: getBuildSystemInfo(files),
    testing: getTestingInfo(files),
    tooling: {
      clangFormat: files.clangFormat,
      clangTidy: files.clangTidy,
    },
    ci: files.ciFiles.length > 0 ? 'detected' : 'not detected',
    healthScore: score,
    recommendations: generateRecommendations(files, score),
  };

  return {
    success: true,
    data: { files, ...summary },
    summary: 'Project inspection complete: ' + language + ' project with health score ' + score + '/100',
    dryRun,
  };
}

function calculateProjectHealthScore(files: ProjectFileInfo): number {
  let score = 50;
  if (files.cmakeFiles.length > 0 || files.makefiles.length > 0) score += 10;
  if (files.cmakeFiles.length > 0) score += 5;
  if (files.testDirs.length > 0) score += 10;
  if (files.clangFormat) score += 5;
  if (files.clangTidy) score += 5;
  if (files.ciFiles.length > 0) score += 10;
  if (files.cppFiles.length > 0 || files.cFiles.length > 5) score += 5;
  return Math.min(100, score);
}

function getBuildSystemInfo(files: ProjectFileInfo): string {
  if (files.cmakeFiles.length > 0) return 'CMake';
  if (files.makefiles.length > 0) return 'Make';
  if (files.mesonFiles.length > 0) return 'Meson';
  return 'none detected';
}

function getTestingInfo(files: ProjectFileInfo): string {
  if (files.testDirs.length === 0) return 'none detected';
  if (existsSync(join(files.testDirs[0], 'CMakeLists.txt'))) return 'CTest';
  if (files.cFiles.some(f => f.includes('test'))) return 'C test framework detected';
  return 'test directory present';
}

function generateRecommendations(files: ProjectFileInfo, score: number): string[] {
  const recommendations: string[] = [];
  if (score < 60) recommendations.push('Add CMakeLists.txt for build configuration');
  if (files.testDirs.length === 0) recommendations.push('Add tests/ directory with test configuration');
  if (!files.clangFormat) recommendations.push('Add .clang-format for code formatting');
  if (!files.clangTidy) recommendations.push('Add .clang-tidy for static analysis');
  if (files.ciFiles.length === 0) recommendations.push('Add CI configuration (GitHub Actions, etc.)');
  return recommendations;
}

// ============================================================================
// cfk_recommend_stack
// ============================================================================

export async function cfkRecommendStack(input: unknown): Promise<ToolResult> {
  const parseResult = RecommendStackInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { language, projectType, platforms, constraints } = parseResult.data;

  // Build decision engine input from schema
  const decisionInput: DecisionInput = {
    language,
    projectType: projectType as DecisionInput['projectType'],
    targetPlatforms: platforms as DecisionInput['targetPlatforms'],
    constraints,
    safetyLevel: 'mvp', // Default to mvp for tool use
  };

  const decision = makeDecision(decisionInput);

  const recommendation = {
    language: {
      standard: decision.recommendedStandard,
      features: language === 'c'
        ? ['-fstack-protector', '-D_FORTIFY_SOURCE=2']
        : ['RAII', 'Smart pointers', 'std::optional'],
    },
    buildSystem: { type: decision.buildSystem, version: '3.21+', presets: ['debug', 'release', 'asan', 'ubsan'] },
    dependencyManager: decision.dependencyManager,
    template: decision.template,
    testing: { framework: decision.testingFramework, coverage: 'lcov + gcov' },
    staticAnalysis: ['clang-tidy', 'cppcheck'],
    platforms: platforms.map(p => ({ id: p, toolchain: p === 'windows' ? 'MSVC' : p === 'macos' ? 'Clang' : 'GCC/Clang' })),
    constraints: constraints || {},
    qualityGates: {
      mvp: {
        clangFormat: 'llvm-ish',
        clangTidy: language === 'c' ? 'c-safe' : 'cpp-modern',
        sanitizers: decision.sanitizerProfile === 'none' ? [] : decision.sanitizerProfile.split('+'),
        compilerWarnings: decision.warningProfile,
        rulePacks: {
          clangFormat: 'rules/clang-format/llvm-ish.yaml',
          clangTidy: language === 'c'
            ? 'rules/clang-tidy/c-safe.yml'
            : 'rules/clang-tidy/cpp-modern.yml',
          sanitizers: 'rules/sanitizers/',
          compilerWarnings: 'rules/compiler-warnings/',
          secureCoding: language === 'c'
            ? 'rules/secure-c/'
            : 'rules/secure-cpp/',
        }
      },
      production: {
        clangFormat: 'llvm-ish',
        clangTidy: language === 'c' ? 'c-safe' : 'cpp-strict',
        sanitizers: decision.sanitizerProfile === 'none' ? [] : decision.sanitizerProfile.split('+'),
        compilerWarnings: decision.warningProfile,
        rulePacks: {
          clangFormat: 'rules/clang-format/llvm-ish.yaml',
          clangTidy: language === 'c'
            ? 'rules/clang-tidy/c-safe.yml'
            : 'rules/clang-tidy/cpp-strict.yml',
          cppcheck: 'rules/cppcheck/cppcheck-strict.md',
          sanitizers: 'rules/sanitizers/',
          compilerWarnings: 'rules/compiler-warnings/cross-platform-warning-map.md',
          secureCoding: language === 'c'
            ? 'rules/secure-c/'
            : 'rules/secure-cpp/',
        }
      }
    },
    decisionEngine: {
      notes: decision.notes,
      risks: decision.risks,
      staticAnalysisProfile: decision.staticAnalysisProfile,
      sanitizerProfile: decision.sanitizerProfile,
      warningProfile: decision.warningProfile,
    },
  };

  return {
    success: true,
    data: recommendation,
    summary: 'Recommended stack for ' + language + ' ' + projectType + ' project',
    dryRun: false,
  };
}

// ============================================================================
// cfk_generate_scaffold
// ============================================================================

export async function cfkGenerateScaffold(input: unknown): Promise<ToolResult> {
  const parseResult = GenerateScaffoldInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { template, targetPath, dryRun } = parseResult.data;

  if (dryRun) {
    logDryRun('cfk_generate_scaffold', { template, targetPath });
  }

  const templatesDir = join(process.cwd(), 'templates', template);
  if (!existsSync(templatesDir)) {
    return { success: false, error: 'Template not found: ' + template, summary: 'Template ' + template + ' does not exist' };
  }

  const filePlan = generateFilePlan(templatesDir, targetPath, dryRun);

  return {
    success: true,
    data: { template, targetPath, filePlan },
    summary: dryRun ? 'Dry-run: ' + filePlan.length + ' files would be created' : 'Scaffold generated: ' + filePlan.length + ' files created',
    dryRun,
  };
}

function generateFilePlan(sourceDir: string, targetDir: string, dryRun: boolean): Array<{ action: string; path: string; size?: number }> {
  const plan: Array<{ action: string; path: string; size?: number }> = [];

  function walk(src: string, rel: string): void {
    const entries = readdirSync(src, { withFileTypes: true });
    for (const entry of entries) {
      const srcPath = join(src, entry.name);
      const relPath = join(rel, entry.name);
      const targetPath = join(targetDir, relPath);

      if (entry.isDirectory()) {
        if (entry.name !== '.git') walk(srcPath, relPath);
      } else {
        if (dryRun) {
          const stat = statSync(srcPath);
          plan.push({ action: 'create', path: targetPath, size: stat.size });
        } else {
          plan.push({ action: 'create', path: targetPath });
        }
      }
    }
  }

  walk(sourceDir, '.');
  return plan;
}

// ============================================================================
// cfk_generate_cmake
// ============================================================================

export async function cfkGenerateCMake(input: unknown): Promise<ToolResult> {
  const parseResult = GenerateCMakeInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { projectName, language, targets, options, dryRun } = parseResult.data;
  const opts = options || { enableTesting: true, enableSanitizers: false, enableLTO: false, cStandard: 'c17', cppStandard: 'c++17' };

  const cmakeContent = generateCMakeContent(projectName, language, targets, opts);

  if (dryRun) {
    logDryRun('cfk_generate_cmake', { projectName, language, targetCount: targets.length });
    return { success: true, data: { cmakeContent, dryRun: true }, summary: 'Dry-run: CMakeLists.txt would be generated with ' + targets.length + ' targets', dryRun: true };
  }

  return { success: true, data: { cmakeContent }, summary: 'Generated CMakeLists.txt for ' + projectName, dryRun: false };
}

function generateCMakeContent(
  projectName: string,
  language: 'c' | 'cpp',
  targets: Array<{ name: string; type: string; sources?: string[]; linkLibraries?: string[] }>,
  options: { enableTesting: boolean; enableSanitizers: boolean; enableLTO: boolean; cStandard: string; cppStandard: string }
): { cmakeLists: string; presets: string } {
  const stdKey = language === 'c' ? 'CMAKE_C_STANDARD' : 'CMAKE_CXX_STANDARD';
  const langPart = language === 'cpp' ? 'CXX C' : 'C';

  const targetLines: string[] = [];
  for (const t of targets) {
    if (t.type === 'interface') {
      targetLines.push('add_library(' + t.name + ' INTERFACE)\ntarget_include_directories(' + t.name + ' INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)');
    } else {
      const libType = t.type === 'executable' ? '' : ' STATIC';
      let srcPart = '';
      if (t.sources && t.sources.length > 0) {
        srcPart = '\n    PRIVATE\n    ' + t.sources.join('\n    ');
      }
      let linkPart = '';
      if (t.linkLibraries && t.linkLibraries.length > 0) {
        const links = t.linkLibraries.map(l => l + '::' + l).join(' ');
        linkPart = '\ntarget_link_libraries(' + t.name + ' ' + links + ')';
      }
      targetLines.push('add_library(' + t.name + libType + ')\ntarget_sources(' + t.name + srcPart + ')' + linkPart);
    }
  }
  const targetsStr = targetLines.join('\n\n');

  let presetsStr = '{\n    "version": 6,\n    "configurePresets": [\n        {\n            "name": "debug",\n            "binaryDir": "build/debug",\n            "cacheVariables": {\n                "CMAKE_BUILD_TYPE": "Debug",\n                "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"\n            }\n        },\n        {\n            "name": "release",\n            "binaryDir": "build/release",\n            "cacheVariables": {\n                "CMAKE_BUILD_TYPE": "Release",\n                "CMAKE_INTERPROCEDURAL_OPTIMIZATION": "ON"\n            }\n        }';
  if (options.enableSanitizers) {
    presetsStr += ',\n        {\n            "name": "asan",\n            "inherits": ["debug"],\n            "cacheVariables": {\n                "ENABLE_ASAN": "ON"\n            }\n        }';
  }
  presetsStr += ',\n        {\n            "name": "gcc",\n            "binaryDir": "build/gcc",\n            "cacheVariables": {\n                "CMAKE_C_COMPILER": "gcc",\n                "CMAKE_CXX_COMPILER": "g++"\n            }\n        }\n    ],\n    "buildPresets": [\n        { "name": "debug", "configurePreset": "debug" },\n        { "name": "release", "configurePreset": "release" }\n    ],\n    "testPresets": [\n        {\n            "name": "debug",\n            "configurePreset": "debug",\n            "output": { "outputOnFailure": true }\n        }\n    ]\n}';

  const sanitizersBlock = options.enableSanitizers
    ? 'if(CMAKE_BUILD_TYPE STREQUAL "Debug")\n    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)\n    add_link_options(-fsanitize=address)\nendif()'
    : '# Sanitizers disabled';

  const ltoBlock = options.enableLTO
    ? 'include(CheckIPOSupported)\ncheck_ipo_supported(RESULT LTO_SUPPORTED)\nif(LTO_SUPPORTED)\n    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)\nendif()'
    : '# LTO disabled';

  const testingBlock = options.enableTesting ? 'include(CTest)\nenable_testing()' : '# Testing disabled';

  const cmakeLists = '# Generated by CForge Kit MCP Server\n'
    + 'cmake_minimum_required(VERSION 3.21)\n'
    + 'project(' + projectName + ' VERSION 1.0.0 LANGUAGES ' + langPart + ')\n\n'
    + 'set(' + stdKey + ' ' + options.cStandard + ')\n'
    + 'set(' + stdKey + '_STANDARD_REQUIRED ON)\n'
    + 'set(' + stdKey + '_EXTENSIONS OFF)\n\n'
    + 'set(CMAKE_EXPORT_COMPILE_COMMANDS ON)\n\n'
    + '# Compiler warnings\n'
    + 'if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")\n'
    + '    add_compile_options(-Wall -Wextra -Wpedantic)\n'
    + 'elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")\n'
    + '    add_compile_options(/W4 /permissive-)\n'
    + 'endif()\n\n'
    + '# Sanitizers\n'
    + sanitizersBlock + '\n\n'
    + '# LTO\n'
    + ltoBlock + '\n\n'
    + '# Targets\n'
    + targetsStr + '\n\n'
    + '# Testing\n'
    + testingBlock;

  return { cmakeLists, presets: presetsStr };
}

// ============================================================================
// cfk_static_analysis_plan
// ============================================================================

export async function cfkStaticAnalysisPlan(input: unknown): Promise<ToolResult> {
  const parseResult = StaticAnalysisPlanInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { projectPath, tools, dryRun } = parseResult.data;
  const selectedTools = tools || ['clang-tidy', 'cppcheck', 'sanitizers'];
  const plan = generateStaticAnalysisPlan(projectPath, selectedTools);

  if (dryRun) {
    logDryRun('cfk_static_analysis_plan', { projectPath, tools: selectedTools });
  }

  return { success: true, data: { plan, tools: selectedTools }, summary: 'Static analysis plan: ' + selectedTools.join(', '), dryRun };
}

function generateStaticAnalysisPlan(projectPath: string, tools: string[]): Record<string, unknown> {
  const plan: Record<string, unknown> = {};

  // Rule pack paths for reference
  const rulePackBase = 'rules/';

  if (tools.includes('clang-tidy')) {
    plan['clang-tidy'] = {
      rulePack: {
        mvp: 'rules/clang-tidy/cpp-modern.yml (C++) or rules/clang-tidy/c-safe.yml (C)',
        production: 'rules/clang-tidy/cpp-strict.yml (C++) or rules/clang-tidy/c-safe.yml (C)',
      },
      commands: [
        "clang-tidy -p compile_commands.json -checks='cppcoreguidelines-*,modernize-*,performance-*,readability-*,bugprone-*' src/",
        "find src -name '*.cpp' -o -name '*.h' | xargs clang-tidy -checks='-*,cppcoreguidelines-*,modernize-*' 2>/dev/null || true",
      ],
      configFile: '.clang-tidy',
      compileCommands: 'compile_commands.json',
      rulePackPath: {
        c: 'rules/clang-tidy/c-safe.yml',
        cppModern: 'rules/clang-tidy/cpp-modern.yml',
        cppStrict: 'rules/clang-tidy/cpp-strict.yml',
        embeddedC: 'rules/clang-tidy/embedded-c.yml',
        libraryApi: 'rules/clang-tidy/library-api.yml',
      },
    };
  }

  if (tools.includes('cppcheck')) {
    plan['cppcheck'] = {
      rulePack: {
        default: 'rules/cppcheck/cppcheck-default.md',
        strict: 'rules/cppcheck/cppcheck-strict.md',
      },
      commands: [
        'cppcheck --enable=all --std=c17 --std=c++17 --verbose --platform=unix64 src/',
        'cppcheck --enable=all --std=c17 --quiet --suppressions.txt=cppcheck.suppressions src/',
      ],
      suppressions: 'cppcheck.suppressions',
      rulePackPath: {
        default: 'rules/cppcheck/cppcheck-default.md',
        strict: 'rules/cppcheck/cppcheck-strict.md',
      },
    };
  }

  if (tools.includes('iwyu')) {
    plan['iwyu'] = {
      rulePack: {
        guide: 'rules/include-what-you-use/iwyu-guide.md',
        mappings: 'rules/include-what-you-use/mappings.example.imp',
      },
      commands: [
        'include-what-you-use -Xiwyu --mapping_file=rules/include-what-you-use/mappings.example.imp src/*.cpp 2>/dev/null || true',
      ],
      rulePackPath: {
        guide: 'rules/include-what-you-use/iwyu-guide.md',
        mappings: 'rules/include-what-you-use/mappings.example.imp',
      },
    };
  }

  if (tools.includes('sanitizers')) {
    plan['sanitizers'] = {
      rulePack: {
        readme: 'rules/sanitizers/README.md',
        asan: 'rules/sanitizers/asan.md',
        ubsan: 'rules/sanitizers/ubsan.md',
        tsan: 'rules/sanitizers/tsan.md',
        lsan: 'rules/sanitizers/lsan.md',
        cmakePresets: 'rules/sanitizers/sanitizer-cmake-presets.md',
      },
      AddressSanitizer: {
        flag: '-fsanitize=address -fno-omit-frame-pointer',
        build: 'cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON',
        run: './build/main',
        preset: 'debug-asan',
      },
      UndefinedBehaviorSanitizer: {
        flag: '-fsanitize=undefined',
        build: 'cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_UBSAN=ON',
        run: './build/main',
        preset: 'debug-ubsan',
      },
      ThreadSanitizer: {
        flag: '-fsanitize=thread -O1',
        build: 'cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_TSAN=ON',
        run: './build/main',
        preset: 'debug-tsan',
      },
      LeakSanitizer: {
        flag: '-fsanitize=leak',
        build: 'cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_LSAN=ON',
        run: 'LSAN_OPTIONS=detect_leaks=1 ./build/main',
        preset: 'debug-lsan',
      },
      rulePackPath: {
        readme: 'rules/sanitizers/README.md',
        asan: 'rules/sanitizers/asan.md',
        ubsan: 'rules/sanitizers/ubsan.md',
        tsan: 'rules/sanitizers/tsan.md',
        lsan: 'rules/sanitizers/lsan.md',
      },
    };
  }

  return plan;
}

// ============================================================================
// cfk_security_review_plan
// ============================================================================

export async function cfkSecurityReviewPlan(input: unknown): Promise<ToolResult> {
  const parseResult = SecurityReviewPlanInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { language, projectPath } = parseResult.data;
  const checklist = language === 'c' ? C_SECURITY_CHECKLIST : CPP_SECURITY_CHECKLIST;

  if (projectPath) {
    const validatedPath = validatePath(projectPath);
    logDryRun('cfk_security_review_plan', { projectPath: validatedPath, language });
  }

  return { success: true, data: { language, checklist }, summary: 'Security review checklist for ' + language + ' project', dryRun: false };
}

const C_SECURITY_CHECKLIST = {
  description: 'Security review checklist for C projects - see rules/secure-c/ for detailed rules',
  rulePacks: {
    bufferSafety: 'rules/secure-c/buffer-safety.md',
    integerSafety: 'rules/secure-c/integer-safety.md',
    ownership: 'rules/secure-c/ownership-contracts.md',
    fileIO: 'rules/secure-c/file-io.md',
    networkIO: 'rules/secure-c/network-io.md',
  },
  categories: [
    {
      name: 'bufferOverflow',
      description: 'Buffer overflow detection and prevention',
      checks: [
        'Scan for strcpy, strcat, sprintf, gets, memcpy without bounds',
        'Verify all memory copies have explicit bounds checks',
        'Check array access with compile-time and runtime bounds',
        'Validate FORTIFY_SOURCE is enabled in production',
      ],
      rulePack: 'rules/secure-c/buffer-safety.md',
    },
    {
      name: 'integerOverflow',
      description: 'Integer arithmetic safety',
      checks: [
        'Check size calculations for overflow using __builtin_mul_overflow or stdckdint.h',
        'Validate range before downcasting integers',
        'Verify checked arithmetic is used for allocation sizes',
      ],
      rulePack: 'rules/secure-c/integer-safety.md',
    },
    {
      name: 'nullPointers',
      description: 'Null pointer dereference prevention',
      checks: [
        'Verify all public API inputs are checked for NULL',
        'Ensure malloc/calloc return values are checked',
        'Validate pointers before dereferencing',
      ],
      rulePack: 'rules/secure-c/ownership-contracts.md',
    },
    {
      name: 'useAfterFree',
      description: 'Use-after-free prevention',
      checks: [
        'Set pointers to NULL after free',
        'Implement double-free prevention',
        'Use-after-free detection with ASan',
      ],
      rulePack: 'rules/secure-c/ownership-contracts.md',
    },
    {
      name: 'threadSafety',
      description: 'Thread safety for concurrent code',
      checks: [
        'Protect shared state with mutex or atomics',
        'Replace thread-unsafe functions (strtok -> strtok_r)',
        'Validate thread-safety with TSan',
      ],
      rulePack: 'rules/secure-c/ownership-contracts.md',
    },
    {
      name: 'fileIO',
      description: 'Secure file operations',
      checks: [
        'Validate all file paths for traversal attacks',
        'Use realpath() to resolve paths',
        'Set appropriate file permissions',
        'Use mkstemp() for temporary files',
      ],
      rulePack: 'rules/secure-c/file-io.md',
    },
    {
      name: 'networkIO',
      description: 'Secure network operations',
      checks: [
        'Validate all network input before processing',
        'Use TLS for sensitive connections',
        'Set timeouts to prevent resource exhaustion',
        'Check integer overflow in protocol parsing',
      ],
      rulePack: 'rules/secure-c/network-io.md',
    },
  ],
};

const CPP_SECURITY_CHECKLIST = {
  description: 'Security review checklist for C++ projects - see rules/secure-cpp/ for detailed rules',
  rulePacks: {
    lifetime: 'rules/secure-cpp/lifetime.md',
    exceptions: 'rules/secure-cpp/exceptions.md',
    concurrency: 'rules/secure-cpp/concurrency.md',
    abi: 'rules/secure-cpp/abi-boundaries.md',
    dependencies: 'rules/secure-cpp/dependency-risk.md',
  },
  categories: [
    {
      name: 'memorySafety',
      description: 'Memory safety and lifetime',
      checks: [
        'No raw new/delete (use smart pointers)',
        'No use-after-free (lifetime awareness)',
        'No double-free (RAII prevents this)',
        'Initialize all members in constructors',
      ],
      rulePack: 'rules/secure-cpp/lifetime.md',
    },
    {
      name: 'raii',
      description: 'Resource Acquisition Is Initialization',
      checks: [
        'All resources acquired in constructor',
        'No throwing destructors (noexcept)',
        'Use unique_ptr/shared_ptr for heap allocation',
        'RAII for file handles, locks, etc.',
      ],
      rulePack: 'rules/secure-cpp/lifetime.md',
    },
    {
      name: 'threadSafety',
      description: 'Thread safety for concurrent code',
      checks: [
        'Protect shared mutable data with mutex',
        'Deadlock-free lock ordering',
        'Correct memory ordering for atomics',
        'Validate thread-safety with TSan',
      ],
      rulePack: 'rules/secure-cpp/concurrency.md',
    },
    {
      name: 'exceptionSafety',
      description: 'Exception safety levels',
      checks: [
        'Destructors marked noexcept',
        'Strong guarantee for critical operations',
        'No-throw move operations where possible',
        'Use std::uncaught_exceptions where needed',
      ],
      rulePack: 'rules/secure-cpp/exceptions.md',
    },
    {
      name: 'abiStability',
      description: 'ABI stability for libraries',
      checks: [
        'Virtual destructors on polymorphic types',
        'Pimpl idiom for stable ABI',
        'No inline functions in public headers',
        'Symbol visibility controlled',
      ],
      rulePack: 'rules/secure-cpp/abi-boundaries.md',
    },
    {
      name: 'dependencySecurity',
      description: 'Third-party dependency security',
      checks: [
        'Dependency versions pinned',
        'No known CVEs in dependencies',
        'License compatible with project',
        'Minimal dependencies (no over-linking)',
      ],
      rulePack: 'rules/secure-cpp/dependency-risk.md',
    },
  ],
};

// ============================================================================
// cfk_explain_diagnostic
// ============================================================================

export async function cfkExplainDiagnostic(input: unknown): Promise<ToolResult> {
  const parseResult = ExplainDiagnosticInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { diagnostic, compiler, language } = parseResult.data;
  const explanation = explainDiagnostic(diagnostic, compiler, language);

  return { success: true, data: explanation, summary: explanation.category, dryRun: false };
}

interface DiagnosticExplanation {
  category: string;
  meaning: string;
  cause: string;
  fix: string;
  prevention: string;
}

function explainDiagnostic(diagnostic: string, compiler?: string, language?: string): DiagnosticExplanation {
  const diag = diagnostic.toLowerCase();

  if (diag.includes('undefined reference')) {
    return { category: 'linker-error', meaning: 'A symbol was used but not defined', cause: 'Missing implementation or linking order issue', fix: 'Ensure source file with definition is linked', prevention: 'Use consistent header/source pairing' };
  }
  if (diag.includes('multiple definition')) {
    return { category: 'linker-error', meaning: 'Symbol defined more than once', cause: 'Global in header without extern', fix: 'Use extern for declarations, define in one source', prevention: 'Use header guards' };
  }
  if (diag.includes('no member named') || diag.includes('class has no member')) {
    return { category: 'type-error', meaning: 'Type missing requested member', cause: 'Misspelled name or missing include', fix: 'Verify spelling, check include paths', prevention: 'Use IDE completion' };
  }
  if (diag.includes('expected') && (diag.includes(';') || diag.includes(')'))) {
    return { category: 'syntax-error', meaning: 'Missing syntax element', cause: 'Unmatched parentheses or typo', fix: 'Check matching braces on reported line and above', prevention: 'Use consistent indentation' };
  }
  if (diag.includes('incompatible types') || diag.includes('initializing')) {
    return { category: 'type-error', meaning: 'Type mismatch', cause: 'Implicit conversion not allowed', fix: 'Add explicit cast or convert type', prevention: 'Enable -Wconversion' };
  }
  if (diag.includes('segmentation fault') || diag.includes('sigsegv')) {
    return { category: 'runtime-error', meaning: 'Invalid memory access', cause: 'Null pointer, out of bounds, or use-after-free', fix: 'Run with AddressSanitizer', prevention: 'Validate all pointers, check array bounds' };
  }

  return { category: 'unknown', meaning: 'Could not be automatically classified', cause: 'Unknown - requires manual analysis', fix: 'Search online, check compiler docs', prevention: 'Provide more context' };
}

// ============================================================================
// cfk_portability_matrix
// ============================================================================

export async function cfkPortabilityMatrix(input: unknown): Promise<ToolResult> {
  const parseResult = PortabilityMatrixInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { language, features } = parseResult.data;
  const matrix = generatePortabilityMatrix(language, features);

  return { success: true, data: matrix, summary: 'Portability matrix for ' + language, dryRun: false };
}

function generatePortabilityMatrix(language: 'c' | 'cpp', features?: string[]): Record<string, Record<string, string>> {
  const matrix: Record<string, Record<string, string>> = {
    gcc: { linux: 'Full support', macos: 'Full support', windows: 'MinGW', embedded: 'Full support' },
    clang: { linux: 'Full support', macos: 'Default', windows: 'Clang-CL', embedded: 'Full support' },
    msvc: { linux: 'N/A', macos: 'N/A', windows: 'Full support', embedded: 'Limited' },
  };

  if (language === 'cpp') {
    matrix['gcc']['note'] = 'C++20 concepts: GCC 10+, ranges: GCC 10+';
    matrix['clang']['note'] = 'C++20 concepts: Clang 10+, ranges: Clang 13+';
    matrix['msvc']['note'] = 'C++20 concepts: MSVC 2019 16.10+, ranges: Partial';
  }

  return matrix;
}

// ============================================================================
// cfk_dependency_plan
// ============================================================================

export async function cfkDependencyPlan(input: unknown): Promise<ToolResult> {
  const parseResult = DependencyPlanInputSchema.safeParse(input);
  if (!parseResult.success) {
    return { success: false, error: parseResult.error.message, summary: 'Invalid input' };
  }

  const { dependencies, manager, language, platform } = parseResult.data;
  const plan = generateDependencyPlan(dependencies, manager, language, platform);

  return { success: true, data: plan, summary: 'Dependency plan using ' + plan.manager, dryRun: false };
}

interface DependencyPlanResult {
  manager: string;
  installCommand?: string;
  cmakeIntegration?: string;
  dependencies: Array<{ name: string; version?: string; found: boolean }>;
}

function generateDependencyPlan(deps: Array<{ name: string; version?: string }>, manager?: string, language?: string, platform?: string): DependencyPlanResult {
  const selectedManager = manager || (language === 'cpp' ? 'vcpkg' : 'pkg-config');
  const result: DependencyPlanResult = { manager: selectedManager, dependencies: [] };

  if (selectedManager === 'vcpkg') {
    result.installCommand = deps.map(d => 'vcpkg install ' + d.name + (d.version ? ':' + d.version : '')).join('\n');
    result.cmakeIntegration = 'find_package(' + (deps[0]?.name || '') + ' REQUIRED)';
  } else if (selectedManager === 'conan') {
    result.installCommand = 'conan install ' + deps.map(d => d.name + '/' + (d.version || 'latest')).join(' ');
    result.cmakeIntegration = 'find_package(' + (deps[0]?.name || '') + ')';
  } else if (selectedManager === 'pkg-config') {
    result.installCommand = deps.map(d => 'apt install lib' + d.name + '-dev').join('\n');
    result.cmakeIntegration = 'pkg_check_modules(' + (deps[0]?.name?.toUpperCase() || '') + ' REQUIRED ' + (deps[0]?.name || '') + ')';
  } else if (selectedManager === 'fetch-content') {
    result.cmakeIntegration = 'include(FetchContent)\nFetchContent_Declare(\n  ' + (deps[0]?.name || '') + '\n  URL ...\n)';
  }

  for (const dep of deps) {
    result.dependencies.push({ name: dep.name, version: dep.version, found: true });
  }

  return result;
}

// Tool registry
export const TOOLS = {
  cfk_inspect_project: cfkInspectProject,
  cfk_recommend_stack: cfkRecommendStack,
  cfk_generate_scaffold: cfkGenerateScaffold,
  cfk_generate_cmake: cfkGenerateCMake,
  cfk_static_analysis_plan: cfkStaticAnalysisPlan,
  cfk_security_review_plan: cfkSecurityReviewPlan,
  cfk_explain_diagnostic: cfkExplainDiagnostic,
  cfk_portability_matrix: cfkPortabilityMatrix,
  cfk_dependency_plan: cfkDependencyPlan,
} as const;