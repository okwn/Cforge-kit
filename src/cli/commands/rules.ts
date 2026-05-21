// cfk rules command - List rule packs

import { Command } from 'commander';
import { existsSync, readdirSync, readFileSync } from 'fs';
import { join } from 'path';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface RulesOptions {
  category?: string;
  json?: boolean;
}

const RULE_CATEGORIES = [
  {
    name: 'clang-format',
    description: 'Code formatting rules for clang-format',
    rules: ['llvm-ish', 'google', 'webkit', 'mozilla', 'none'],
  },
  {
    name: 'clang-tidy',
    description: 'Static analysis checks for clang-tidy',
    rules: ['c-safe', 'cpp-modern', 'cpp-core', 'cpp-strict'],
  },
  {
    name: 'cppcheck',
    description: 'Static analysis rules for cppcheck',
    rules: ['cppcheck-simple', 'cppcheck-strict'],
  },
  {
    name: 'include-what-you-use',
    description: 'Header include analysis rules',
    rules: ['iwyu-default', 'iwyu-modern'],
  },
  {
    name: 'sanitizers',
    description: 'AddressSanitizer and UBSan configurations',
    rules: ['asan', 'ubsan', 'tsan', 'msan', 'lsan'],
  },
  {
    name: 'compiler-warnings',
    description: 'Compiler warning level configurations',
    rules: ['strict', 'pedantic', 'minimal', 'cross-platform'],
  },
  {
    name: 'secure-c',
    description: 'C secure coding standards (CERT C)',
    rules: ['secure-c-basic', 'secure-c-comprehensive'],
  },
  {
    name: 'secure-cpp',
    description: 'C++ secure coding standards',
    rules: ['secure-cpp-basic', 'secure-cpp-modern'],
  },
];

export const command = new Command('rules')
  .description('List rule packs')
  .option('--category <name>', 'Filter by category (clang-format, clang-tidy, etc.)')
  .option('--json', 'Output as JSON')
  .action(async (opts: RulesOptions) => {
    // Check if rules directory exists locally
    const rulesDir = join(process.cwd(), 'rules');
    let localRules: string[] = [];

    if (existsSync(rulesDir)) {
      try {
        localRules = readdirSync(rulesDir).filter(name => {
          const stat = require('fs').statSync(join(rulesDir, name));
          return stat.isDirectory();
        });
      } catch {
        // Ignore read errors
      }
    }

    const filtered = opts.category
      ? RULE_CATEGORIES.filter(c => c.name === opts.category)
      : RULE_CATEGORIES;

    const output = {
      success: true,
      categories: filtered,
      localAvailable: localRules.length > 0,
      localRules,
      summary: `${RULE_CATEGORIES.length} rule categories available`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== CForge Kit Rule Packs ===\n');
      for (const cat of filtered) {
        console.log(`${cat.name}:`);
        console.log(`  ${cat.description}`);
        console.log(`  Rules: ${cat.rules.join(', ')}`);
        console.log('');
      }
      console.log(`Total: ${RULE_CATEGORIES.length} categories\n`);
      console.log('Use: cfk recommend --language cpp --project-type library');
      console.log('to get recommended rule packs for your project.');
      console.log('');
    }

    process.exit(ExitCode.Success);
  });