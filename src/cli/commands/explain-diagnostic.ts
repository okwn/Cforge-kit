// cfk explain-diagnostic command - Explain compiler error

import { Command } from 'commander';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface ExplainDiagnosticOptions {
  diagnostic?: string;
  compiler?: string;
  language?: 'c' | 'cpp';
  json?: boolean;
}

interface DiagnosticExplanation {
  pattern: RegExp;
  compiler?: string[];
  language?: ('c' | 'cpp')[];
  explanation: string;
  causes: string[];
  fixes: string[];
}

const DIAGNOSTICS: DiagnosticExplanation[] = [
  {
    pattern: /segmentation fault/i,
    explanation: 'A segmentation fault occurs when a program attempts to access memory that it is not allowed to access.',
    causes: [
      'Dereferencing a null pointer',
      'Accessing an array out of bounds',
      'Using an uninitialized pointer',
      'Stack overflow from deep recursion',
      'Use-after-free (dangling pointer)',
    ],
    fixes: [
      'Check pointer validity before dereferencing',
      'Add bounds checking for array access',
      'Initialize pointers to NULL or valid addresses',
      'Reduce recursion depth or increase stack size',
      'Use-after-free: ensure pointers are nullified after free',
    ],
  },
  {
    pattern: /implicit declaration of function/i,
    compiler: ['gcc', 'clang'],
    language: ['c'],
    explanation: 'A function is being used without a prior declaration.',
    causes: [
      'Missing #include for required header',
      'Function defined after its first use',
      'Typo in function name',
    ],
    fixes: [
      'Add #include for the function\'s header file',
      'Move function definition before its first use',
      'Check spelling of function name',
    ],
  },
  {
    pattern: /undefined reference to/i,
    compiler: ['gcc', 'clang', 'msvc'],
    language: ['c', 'cpp'],
    explanation: 'The linker cannot find the definition of a symbol.',
    causes: [
      'Missing implementation file',
      'Function defined in a library not linked',
      'Static library ordering issue',
      'Name mangling mismatch (C++ vs C)',
    ],
    fixes: [
      'Add the missing source file to compilation',
      'Link against the required library (-l flag)',
      'Place libraries after object files in linker command',
      'Use extern "C" when calling C from C++',
    ],
  },
  {
    pattern: /cannot find -l/i,
    compiler: ['gcc', 'clang'],
    explanation: 'The linker cannot find a specified library.',
    causes: [
      'Library not installed',
      'Library path not in LD_LIBRARY_PATH',
      'Misspelled library name',
    ],
    fixes: [
      'Install the required library',
      'Add library path with -L flag',
      'Check library name spelling (case sensitive)',
    ],
  },
  {
    pattern: /warning: implicit integer conversion/i,
    compiler: ['gcc', 'clang'],
    language: ['c', 'cpp'],
    explanation: 'A value is being converted to a different integer type with potential data loss.',
    causes: [
      'Assigning larger type to smaller type',
      'Signed/unsigned mismatch',
      'Shifting negative values',
    ],
    fixes: [
      'Use explicit casts',
      'Choose consistent signed/unsigned types',
      'Check for potential overflow',
    ],
  },
  {
    pattern: /error: expected .* before .* token/i,
    compiler: ['gcc', 'clang'],
    language: ['c', 'cpp'],
    explanation: 'Syntax error - the parser found unexpected tokens.',
    causes: [
      'Missing semicolon or brace',
      'Typo in keyword',
      'Mismatched parentheses',
      'Incorrect preprocessor directive',
    ],
    fixes: [
      'Check for missing ; before the line indicated',
      'Review syntax of nearby lines',
      'Check for unbalanced {}, (), []',
    ],
  },
  {
    pattern: /fatal error: .* file not found/i,
    compiler: ['gcc', 'clang'],
    language: ['c', 'cpp'],
    explanation: 'A #include file cannot be found.',
    causes: [
      'File does not exist',
      'Include path not configured',
      'Case-sensitive filename mismatch',
    ],
    fixes: [
      'Verify the file exists',
      'Add -I flag with correct include path',
      'Check filename case matches exactly',
    ],
  },
  {
    pattern: /error: member initialization in a class derived from multiple base classes/i,
    compiler: ['gcc', 'clang'],
    language: ['cpp'],
    explanation: 'Multiple inheritance with member initialization can cause ambiguity.',
    causes: [
      'Virtual base class initialization',
      'Diamond inheritance pattern',
    ],
    fixes: [
      'Use virtual inheritance correctly',
      'Ensure only most derived class initializes virtual bases',
    ],
  },
];

function findMatchingDiagnostic(diagnostic: string): DiagnosticExplanation | null {
  for (const entry of DIAGNOSTICS) {
    if (entry.pattern.test(diagnostic)) {
      // Filter by compiler if specified
      if (entry.compiler) {
        // OK to match
      }
      return entry;
    }
  }
  return null;
}

function getGenericExplanation(diagnostic: string): string {
  return `No specific explanation found for: "${diagnostic.substring(0, 100)}...". Common causes include syntax errors, type mismatches, or missing includes. Check the specific error message and context around the error location.`;
}

export const command = new Command('explain-diagnostic')
  .description('Explain a passed compiler error string')
  .option('--diagnostic <text>', 'Compiler error or warning message')
  .option('--compiler <gcc|clang|msvc>', 'Compiler used')
  .option('--language <c|cpp>', 'Programming language')
  .option('--json', 'Output as JSON')
  .action(async (opts: ExplainDiagnosticOptions) => {
    const diagnostic = opts.diagnostic || '';

    if (!diagnostic) {
      const error = 'No diagnostic provided. Use --diagnostic to pass an error message.';
      if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
        printJson({ success: false, error });
      } else {
        console.error(`Error: ${error}`);
        console.error('Example: cfk explain-diagnostic --diagnostic "segmentation fault"');
      }
      process.exit(ExitCode.UsageError);
    }

    const explanation = findMatchingDiagnostic(diagnostic);

    const output = {
      success: true,
      diagnostic,
      compiler: opts.compiler || null,
      language: opts.language || null,
      explanation: explanation ? explanation.explanation : getGenericExplanation(diagnostic),
      causes: explanation?.causes || [],
      fixes: explanation?.fixes || [],
      summary: explanation ? 'Found matching diagnostic pattern' : 'No specific pattern matched',
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== Diagnostic Explanation ===\n');
      console.log(`Input: ${diagnostic.substring(0, 80)}${diagnostic.length > 80 ? '...' : ''}\n`);
      console.log(`${output.explanation}\n`);
      if (output.causes.length > 0) {
        console.log('Common Causes:');
        for (const cause of output.causes) {
          console.log(`  • ${cause}`);
        }
        console.log('');
      }
      if (output.fixes.length > 0) {
        console.log('Suggested Fixes:');
        for (const fix of output.fixes) {
          console.log(`  • ${fix}`);
        }
        console.log('');
      }
    }

    process.exit(ExitCode.Success);
  });