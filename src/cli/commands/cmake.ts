// cfk cmake command - Generate CMakeLists/CMakePresets suggestions

import { Command } from 'commander';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface CMakeOptions {
  projectName?: string;
  language?: 'c' | 'cpp';
  targets?: string;
  json?: boolean;
}

function generateCMakeLists(projectName: string, language: 'c' | 'cpp'): string {
  const standard = language === 'c' ? '17' : '17';
  const file = `cmake_minimum_required(VERSION 3.21)
project(${projectName} VERSION 0.1.0 LANGUAGES ${language === 'c' ? 'C' : 'CXX'})

set(CMAKE_C_STANDARD ${standard})
set(CMAKE_CXX_STANDARD ${standard})

# Options
option(BUILD_TESTING "Enable testing" ON)

# Find packages
find_package(OpenCV QUIET)

# Library target
add_library(${projectName} src/${projectName}.c)
target_include_directories(${projectName} PUBLIC \${PROJECT_SOURCE_DIR}/include)

# Executable (if needed)
# add_executable(${projectName}_cli src/main.c)

# Testing
if(BUILD_TESTING)
  enable_testing()
  add_test(NAME ${projectName}_test COMMAND ${projectName}_test)
endif()
`;
  return file;
}

function generateCMakePresets(): string {
  return JSON.stringify({
    version: 3,
    configurePresets: [
      {
        name: 'debug',
        description: 'Debug build',
        binaryDir: '${sourceDir}/build/debug',
        cacheVariables: {
          CMAKE_BUILD_TYPE: 'Debug',
          CMAKE_EXPORT_COMPILE_COMMANDS: 'ON',
        },
      },
      {
        name: 'release',
        description: 'Release build',
        binaryDir: '${sourceDir}/build/release',
        cacheVariables: {
          CMAKE_BUILD_TYPE: 'Release',
          CMAKE_INTERPROCEDURAL_OPTIMIZATION: 'ON',
        },
      },
      {
        name: 'asan',
        description: 'Address sanitizer build',
        binaryDir: '${sourceDir}/build/asan',
        cacheVariables: {
          CMAKE_BUILD_TYPE: 'Debug',
          CMAKE_BUILD_TYPE_DEBUG: 'ON',
          ASAN: 'ON',
        },
      },
    ],
  }, null, 2);
}

export const command = new Command('cmake')
  .description('Generate CMakeLists/CMakePresets suggestions')
  .option('--project-name <name>', 'Project name')
  .option('--language <c|cpp>', 'Programming language')
  .option('--json', 'Output as JSON')
  .action(async (opts: CMakeOptions) => {
    const projectName = opts.projectName || 'myproject';
    const language = (opts.language as 'c' | 'cpp') || 'cpp';

    const cmakeLists = generateCMakeLists(projectName, language);
    const cmakePresets = generateCMakePresets();

    const output = {
      success: true,
      projectName,
      language,
      files: {
        'CMakeLists.txt': cmakeLists,
        'CMakePresets.json': cmakePresets,
      },
      summary: `Generated CMake configuration for ${projectName}`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== CMake Configuration ===\n');
      console.log(`Project: ${projectName}`);
      console.log(`Language: ${language}`);
      console.log('\n--- CMakeLists.txt ---\n');
      console.log(cmakeLists);
      console.log('\n--- CMakePresets.json ---\n');
      console.log(cmakePresets);
      console.log('\nNote: These are suggestions. Review and customize for your project.');
      console.log('');
    }

    process.exit(ExitCode.Success);
  });