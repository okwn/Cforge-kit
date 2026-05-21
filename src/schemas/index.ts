// Schema definitions for all tool inputs using Zod

import { z } from 'zod';

// ============================================================================
// Common Schemas
// ============================================================================

export const DryRunSchema = z.object({
  dryRun: z.boolean().default(true).describe('If true, return plan without executing'),
});

export const TargetPathSchema = z.object({
  targetPath: z.string().describe('Target directory path'),
}).transform(val => {
  // Path traversal prevention
  if (val.targetPath.includes('..') || val.targetPath.startsWith('/') && val.targetPath !== '/tmp') {
    throw new Error('Path traversal not allowed');
  }
  return val;
});

export const LanguageSchema = z.enum(['c', 'cpp']).describe('Programming language');

export const ProjectTypeSchema = z.enum([
  'library',
  'cli',
  'service',
  'embedded',
  'game',
  'header-only'
]).describe('Type of project');

export const PlatformsSchema = z.array(z.enum([
  'linux',
  'macos',
  'windows',
  'freebsd',
  'wasm'
])).describe('Target platforms');

export const ConstraintsSchema = z.object({
  noDynamicAllocation: z.boolean().optional().describe('Embedded/no-heap constraint'),
  noExceptions: z.boolean().optional().describe('C++ no exceptions'),
  noRtti: z.boolean().optional().describe('C++ no RTTI'),
  singleThreaded: z.boolean().optional().describe('Single-threaded only'),
  minimalDeps: z.boolean().optional().describe('Minimal dependencies'),
});

// ============================================================================
// Tool Input Schemas
// ============================================================================

export const InspectProjectInputSchema = DryRunSchema.extend({
  projectPath: z.string().describe('Path to project root'),
});

export const RecommendStackInputSchema = z.object({
  language: LanguageSchema,
  projectType: ProjectTypeSchema,
  platforms: PlatformsSchema.default(['linux', 'macos', 'windows']),
  constraints: ConstraintsSchema.optional(),
});

export const GenerateScaffoldInputSchema = z.object({
  template: z.enum([
    'c-library',
    'c-cli',
    'c-embedded',
    'c-safe-buffer-demo',
    'cpp-library',
    'cpp-cli',
    'cpp-service-core',
    'cpp-cmake-vcpkg',
    'cpp-cmake-conan',
    'cpp-header-only',
    'cpp-modules-experimental',
    'cpp-game-core'
  ]).describe('Template name'),
  targetPath: z.string().describe('Target directory path'),
  dryRun: z.boolean().default(true),
});

export const GenerateCMakeInputSchema = z.object({
  projectName: z.string().describe('Name of the project'),
  language: LanguageSchema,
  targets: z.array(z.object({
    name: z.string(),
    type: z.enum(['executable', 'library', 'interface']),
    sources: z.array(z.string()).optional(),
    linkLibraries: z.array(z.string()).optional(),
  })).describe('Build targets'),
  options: z.object({
    enableTesting: z.boolean().default(true),
    enableSanitizers: z.boolean().default(false),
    enableLTO: z.boolean().default(false),
    cStandard: z.enum(['c11', 'c17', 'c23']).default('c17'),
    cppStandard: z.enum(['c++14', 'c++17', 'c++20', 'c++23']).default('c++17'),
  }).optional(),
  dryRun: z.boolean().default(true),
});

export const StaticAnalysisPlanInputSchema = z.object({
  projectPath: z.string().describe('Path to project root'),
  tools: z.array(z.enum(['clang-tidy', 'cppcheck', 'iwyu', 'sanitizers'])).optional(),
  dryRun: z.boolean().default(true),
});

export const SecurityReviewPlanInputSchema = z.object({
  language: LanguageSchema,
  projectPath: z.string().optional(),
});

export const ExplainDiagnosticInputSchema = z.object({
  diagnostic: z.string().describe('Compiler/linker error or warning message'),
  compiler: z.enum(['gcc', 'clang', 'msvc']).optional(),
  language: LanguageSchema.optional(),
});

export const PortabilityMatrixInputSchema = z.object({
  language: LanguageSchema,
  features: z.array(z.string()).optional(),
});

export const DependencyPlanInputSchema = z.object({
  dependencies: z.array(z.object({
    name: z.string(),
    version: z.string().optional(),
  })).describe('List of dependencies'),
  manager: z.enum(['conan', 'vcpkg', 'pkg-config', 'fetch-content', 'vendor']).optional(),
  language: LanguageSchema,
  platform: z.enum(['linux', 'macos', 'windows', 'cross-compile']).default('linux'),
});

// ============================================================================
// Resource Schemas
// ============================================================================

export const ResourceUriSchema = z.enum([
  'cfk://skills/c/system',
  'cfk://skills/cpp/system',
  'cfk://skills/c/safety-checklist',
  'cfk://skills/cpp/safety-checklist',
  'cfk://templates/index',
  'cfk://rules/clang-format',
  'cfk://rules/clang-tidy',
  'cfk://rules/cppcheck',
  'cfk://rules/include-what-you-use',
  'cfk://rules/sanitizers',
  'cfk://rules/compiler-warnings',
  'cfk://rules/secure-c',
  'cfk://rules/secure-cpp',
  'cfk://architecture/decision-tree',
  'cfk://architecture/07_RULE_PACKS_AND_QUALITY_GATES',
]);

// ============================================================================
// Prompt Schemas
// ============================================================================

export const PromptNameSchema = z.enum([
  'create_c_project',
  'create_cpp_project',
  'review_c_project',
  'review_cpp_project',
  'modernize_cpp_project',
  'harden_c_project',
  'design_c_api',
  'design_cpp_library',
  'explain_compiler_error',
  'create_cmake_project',
]);

export const CreateProjectPromptArgsSchema = z.object({
  projectName: z.string(),
  projectType: z.enum(['library', 'cli', 'service', 'embedded']),
  language: LanguageSchema,
});

export const ReviewProjectPromptArgsSchema = z.object({
  projectPath: z.string(),
});

export const ModernizeCppPromptArgsSchema = z.object({
  projectPath: z.string(),
  targetStandard: z.enum(['c++17', 'c++20', 'c++23']).default('c++17'),
});

export const HardenCProjectPromptArgsSchema = z.object({
  projectPath: z.string(),
});

export const DesignApiPromptArgsSchema = z.object({
  projectName: z.string(),
  apiStyle: z.enum(['opaque', 'transparent', 'handle']),
});

export const DesignCppLibraryPromptArgsSchema = z.object({
  projectName: z.string(),
  libraryType: z.enum(['header-only', 'compiled', 'framework']),
});

export const ExplainCompilerErrorPromptArgsSchema = z.object({
  errorMessage: z.string(),
  compiler: z.enum(['gcc', 'clang', 'msvc']).optional(),
});

export const CreateCMakeProjectPromptArgsSchema = z.object({
  projectName: z.string(),
  projectType: ProjectTypeSchema,
  language: LanguageSchema,
});