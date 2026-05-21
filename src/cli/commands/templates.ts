// cfk templates command - List available templates

import { Command } from 'commander';
import { existsSync, readdirSync } from 'fs';
import { join } from 'path';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface TemplatesOptions {
  json?: boolean;
}

const BUILT_IN_TEMPLATES = [
  { name: 'c-library', description: 'C library with CMake, tests, and CI' },
  { name: 'c-cli', description: 'C command-line application' },
  { name: 'c-embedded', description: 'C project for embedded systems (no dynamic allocation)' },
  { name: 'c-safe-buffer-demo', description: 'C safe buffer handling demonstration' },
  { name: 'cpp-library', description: 'C++ library with CMake, tests, and CI' },
  { name: 'cpp-cli', description: 'C++ command-line application' },
  { name: 'cpp-service-core', description: 'C++ service/core project with dependency management' },
  { name: 'cpp-cmake-vcpkg', description: 'C++ project using CMake with vcpkg' },
  { name: 'cpp-cmake-conan', description: 'C++ project using CMake with Conan' },
  { name: 'cpp-header-only', description: 'Header-only C++ library template' },
  { name: 'cpp-modules-experimental', description: 'C++ project with experimental module support' },
  { name: 'cpp-game-core', description: 'C++ game core engine template' },
];

export const command = new Command('templates')
  .description('List available templates')
  .option('--json', 'Output as JSON')
  .action(async (opts: TemplatesOptions) => {
    // Check if templates directory exists locally
    const templatesDir = join(process.cwd(), 'templates');
    let localTemplates: string[] = [];

    if (existsSync(templatesDir)) {
      try {
        localTemplates = readdirSync(templatesDir).filter(name => {
          const stat = require('fs').statSync(join(templatesDir, name));
          return stat.isDirectory();
        });
      } catch {
        // Ignore read errors
      }
    }

    const output = {
      success: true,
      templates: BUILT_IN_TEMPLATES,
      localAvailable: localTemplates.length > 0,
      localTemplates,
      summary: `${BUILT_IN_TEMPLATES.length} templates available`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== CForge Kit Templates ===\n');
      for (const tmpl of BUILT_IN_TEMPLATES) {
        console.log(`  ${tmpl.name.padEnd(25)} ${tmpl.description}`);
      }
      console.log('');
      console.log(`Total: ${BUILT_IN_TEMPLATES.length} templates\n`);
      console.log('Use: cfk scaffold --template <name> --target <path> --write');
      console.log('');
    }

    process.exit(ExitCode.Success);
  });