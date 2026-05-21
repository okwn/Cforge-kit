// cfk inspect command - Inspect project and print health summary

import { Command } from 'commander';
import { readdirSync, existsSync, statSync } from 'fs';
import { join, extname } from 'path';
import { validatePath, printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface InspectOptions {
  path?: string;
  json?: boolean;
}

interface ProjectInfo {
  cFiles: number;
  cppFiles: number;
  headers: number;
  cmakeFiles: number;
  makefiles: number;
  testDirs: string[];
  clangFormat: boolean;
  clangTidy: boolean;
  ciFiles: string[];
}

function inspectProjectDir(projectPath: string): ProjectInfo {
  const info: ProjectInfo = {
    cFiles: 0,
    cppFiles: 0,
    headers: 0,
    cmakeFiles: 0,
    makefiles: 0,
    testDirs: [],
    clangFormat: false,
    clangTidy: false,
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
            info.testDirs.push(fullPath);
          }
          walk(fullPath, depth + 1);
        } else {
          const ext = extname(entry.name).toLowerCase();
          const name = entry.name.toLowerCase();

          if (ext === '.c') info.cFiles++;
          else if (ext === '.cpp' || ext === '.cc' || ext === '.cxx') info.cppFiles++;
          else if (ext === '.h' || ext === '.hpp') info.headers++;
          else if (name === 'cmakelists.txt') info.cmakeFiles++;
          else if (name === 'makefile' || name === 'gnumakefile') info.makefiles++;
          else if (name === '.clang-format') info.clangFormat = true;
          else if (name === '.clang-tidy') info.clangTidy = true;
          else if (name.includes('ci') && (name.endsWith('.yml') || name.endsWith('.yaml'))) {
            info.ciFiles.push(fullPath);
          }
        }
      }
    } catch {
      // Skip directories we can't read
    }
  }

  walk(projectPath, 0);
  return info;
}

function calculateHealthScore(info: ProjectInfo): number {
  let score = 50;
  if (info.cmakeFiles > 0 || info.makefiles > 0) score += 10;
  if (info.cmakeFiles > 0) score += 5;
  if (info.testDirs.length > 0) score += 10;
  if (info.clangFormat) score += 5;
  if (info.clangTidy) score += 5;
  if (info.ciFiles.length > 0) score += 10;
  if (info.cppFiles > 0 || info.cFiles > 5) score += 5;
  return Math.min(100, score);
}

function getBuildSystem(info: ProjectInfo): string {
  if (info.cmakeFiles > 0) return 'CMake';
  if (info.makefiles > 0) return 'Make';
  return 'none detected';
}

export const command = new Command('inspect')
  .description('Inspect current project and print health summary')
  .option('--path <path>', 'Project path (default: current directory)')
  .option('--json', 'Output as JSON')
  .action(async (opts: InspectOptions) => {
    const projectPath = opts.path ? validatePath(opts.path) : process.cwd();

    if (!existsSync(projectPath)) {
      const error = `Project path does not exist: ${projectPath}`;
      if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
        printJson({ success: false, error });
      } else {
        console.error(`Error: ${error}`);
      }
      process.exit(ExitCode.NotFound);
    }

    const info = inspectProjectDir(projectPath);
    const score = calculateHealthScore(info);
    const language = info.cppFiles > 0 ? (info.cFiles > 0 ? 'mixed' : 'cpp') : (info.cFiles > 0 ? 'c' : 'unknown');

    const output = {
      success: true,
      projectPath,
      language,
      fileCounts: {
        cFiles: info.cFiles,
        cppFiles: info.cppFiles,
        headers: info.headers,
      },
      buildSystem: getBuildSystem(info),
      testing: info.testDirs.length > 0 ? 'detected' : 'none',
      tooling: {
        clangFormat: info.clangFormat,
        clangTidy: info.clangTidy,
      },
      ci: info.ciFiles.length > 0 ? 'detected' : 'none',
      healthScore: score,
      recommendations: [
        score < 60 && info.cmakeFiles === 0 ? 'Add CMakeLists.txt for build configuration' : null,
        info.testDirs.length === 0 ? 'Add tests/ directory with test configuration' : null,
        !info.clangFormat ? 'Add .clang-format for code formatting' : null,
        !info.clangTidy ? 'Add .clang-tidy for static analysis' : null,
        info.ciFiles.length === 0 ? 'Add CI configuration (GitHub Actions, etc.)' : null,
      ].filter(Boolean),
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== Project Inspection ===\n');
      console.log(`Path: ${projectPath}`);
      console.log(`Language: ${language}`);
      console.log(`Health Score: ${score}/100`);
      console.log(`Build System: ${output.buildSystem}`);
      console.log(`\nFiles:`);
      console.log(`  C: ${info.cFiles}, C++: ${info.cppFiles}, Headers: ${info.headers}`);
      console.log(`\nTooling:`);
      console.log(`  clang-format: ${info.clangFormat ? 'yes' : 'no'}`);
      console.log(`  clang-tidy: ${info.clangTidy ? 'yes' : 'no'}`);
      console.log(`  CI: ${info.ciFiles.length > 0 ? 'detected' : 'no'}`);
      console.log(`  Tests: ${info.testDirs.length > 0 ? info.testDirs.join(', ') : 'none'}`);
      if (output.recommendations.length > 0) {
        console.log(`\nRecommendations:`);
        for (const rec of output.recommendations) {
          console.log(`  • ${rec}`);
        }
      }
      console.log('');
    }

    process.exit(ExitCode.Success);
  });