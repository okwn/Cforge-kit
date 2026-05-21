// cfk security-plan command - Print security review plan

import { Command } from 'commander';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface SecurityPlanOptions {
  language?: 'c' | 'cpp';
  path?: string;
  json?: boolean;
}

function generateSecurityPlan(language: 'c' | 'cpp', projectPath?: string): {
  categories: {
    name: string;
    checks: string[];
  }[];
  tools: {
    name: string;
    purpose: string;
  }[];
  references: {
    standard: string;
    url: string;
  }[];
} {
  const isCpp = language === 'cpp';

  return {
    categories: [
      {
        name: 'Memory Safety',
        checks: isCpp ? [
          'Use-after-free vulnerabilities',
          'Buffer overflows in vector/string operations',
          'Double-free scenarios',
          'Null pointer dereferences',
          'Smart pointer usage (no raw new/delete)',
        ] : [
          'Buffer overflows (strcpy, strcat, sprintf)',
          'Integer overflows in size calculations',
          'Use-after-free',
          'Double-free',
          'Stack buffer overflow',
        ],
      },
      {
        name: 'Input Validation',
        checks: [
          'All external input sanitized',
          'File path validation (no path traversal)',
          'Network input bounds checking',
          'Command injection prevention',
        ],
      },
      {
        name: 'Concurrency',
        checks: isCpp ? [
          'Race conditions in shared data',
          'Deadlocks from mutex ordering',
          'Thread-safe singleton initialization',
        ] : [
          'Race conditions',
          'Atomic operations for shared data',
          'Thread cancellation safety',
        ],
      },
      {
        name: 'Cryptography',
        checks: [
          'No custom crypto algorithms',
          'Secure random number generation',
          'Key management and storage',
          'No hardcoded secrets',
        ],
      },
    ],
    tools: [
      { name: 'clang-tidy', purpose: 'Static analysis for code quality' },
      { name: 'cppcheck', purpose: 'Memory safety and undefined behavior' },
      { name: ' AddressSanitizer', purpose: 'Runtime memory error detection' },
      { name: 'UndefinedBehaviorSanitizer', purpose: 'UB detection at runtime' },
      { name: 'Valgrind', purpose: 'Memory leak and race detection' },
    ],
    references: [
      { standard: 'CWE Top 25', url: 'https://cwe.mitre.org/top25/' },
      { standard: 'CERT C/C++ Secure Coding', url: 'https://wiki.sei.cmu.edu/confluence/display/c' },
      { standard: 'OWASP Top 10', url: 'https://owasp.org/www-project-top-ten/' },
    ],
  };
}

export const command = new Command('security-plan')
  .description('Print security review plan')
  .option('--language <c|cpp>', 'Programming language')
  .option('--path <path>', 'Optional project path')
  .option('--json', 'Output as JSON')
  .action(async (opts: SecurityPlanOptions) => {
    const language = opts.language || 'cpp';

    const plan = generateSecurityPlan(language, opts.path);

    const output = {
      success: true,
      language,
      projectPath: opts.path || null,
      plan,
      summary: `Generated security review plan for ${language} project`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== Security Review Plan ===\n');
      console.log(`Language: ${language}\n`);

      for (const category of plan.categories) {
        console.log(`${category.name}:`);
        for (const check of category.checks) {
          console.log(`  • ${check}`);
        }
        console.log('');
      }

      console.log('Tools:');
      for (const tool of plan.tools) {
        console.log(`  • ${tool.name}: ${tool.purpose}`);
      }
      console.log('');

      console.log('References:');
      for (const ref of plan.references) {
        console.log(`  • ${ref.standard}: ${ref.url}`);
      }
      console.log('');
    }

    process.exit(ExitCode.Success);
  });