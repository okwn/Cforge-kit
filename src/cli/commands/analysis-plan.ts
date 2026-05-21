// cfk analysis-plan command - Print static analysis plan

import { Command } from 'commander';
import { readdirSync, existsSync } from 'fs';
import { join, extname } from 'path';
import { validatePath, printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface AnalysisPlanOptions {
  path?: string;
  tools?: string;
  json?: boolean;
}

function getProjectFiles(projectPath: string): string[] {
  const files: string[] = [];

  function walk(dir: string, depth: number): void {
    if (depth > 8) return;
    try {
      const entries = readdirSync(dir, { withFileTypes: true });
      for (const entry of entries) {
        const fullPath = join(dir, entry.name);

        if (entry.name === '.git' || entry.name === 'node_modules' || entry.name === 'build') continue;

        if (entry.isDirectory()) {
          walk(fullPath, depth + 1);
        } else {
          const ext = extname(entry.name).toLowerCase();
          if (ext === '.c' || ext === '.cpp' || ext === '.cc' || ext === '.cxx' || ext === '.h' || ext === '.hpp') {
            files.push(fullPath);
          }
        }
      }
    } catch {
      // Skip directories we can't read
    }
  }

  walk(projectPath, 0);
  return files;
}

function generateAnalysisPlan(projectPath: string, tools: string[]): {
  clangTidy?: { command: string; config: string };
  cppcheck?: { command: string; config: string };
  iwyu?: { command: string };
  sanitizers?: { flags: string; ldflags: string };
} {
  const plan: ReturnType<typeof generateAnalysisPlan> = {};
  const srcFiles = getProjectFiles(projectPath).filter(f => !f.endsWith('.h') && !f.endsWith('.hpp'));
  const fileArg = srcFiles.length > 0 ? srcFiles.join(' ') : 'src/**/*.c*';

  if (tools.includes('clang-tidy') || tools.length === 0) {
    plan.clangTidy = {
      command: `clang-tidy ${fileArg} --`,
      config: '.clang-tidy',
    };
  }

  if (tools.includes('cppcheck') || tools.length === 0) {
    plan.cppcheck = {
      command: `cppcheck --enable=all --std=c17 --project=${projectPath}`,
      config: 'cppcheck.cfg',
    };
  }

  if (tools.includes('iwyu') || tools.length === 0) {
    plan.iwyu = {
      command: `include-what-you-use ${fileArg} --`,
    };
  }

  if (tools.includes('sanitizers') || tools.length === 0) {
    plan.sanitizers = {
      flags: '-fsanitize=address,undefined -fno-omit-frame-pointer',
      ldflags: '-fsanitize=address,undefined',
    };
  }

  return plan;
}

export const command = new Command('analysis-plan')
  .description('Print static analysis plan')
  .option('--path <path>', 'Project path (default: current directory)')
  .option('--tools <list>', 'Comma-separated tools: clang-tidy,cppcheck,iwyu,sanitizers')
  .option('--json', 'Output as JSON')
  .action(async (opts: AnalysisPlanOptions) => {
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

    const toolsStr = opts.tools || 'clang-tidy,cppcheck,iwyu,sanitizers';
    const tools = toolsStr.split(',').map(t => t.trim());

    const plan = generateAnalysisPlan(projectPath, tools);

    const output = {
      success: true,
      projectPath,
      tools,
      plan,
      summary: `Generated static analysis plan for ${projectPath}`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== Static Analysis Plan ===\n');
      console.log(`Project: ${projectPath}`);
      console.log(`Tools: ${tools.join(', ')}\n`);

      if (plan.clangTidy) {
        console.log('clang-tidy:');
        console.log(`  Command: ${plan.clangTidy.command}`);
        console.log(`  Config: ${plan.clangTidy.config}`);
        console.log('');
      }

      if (plan.cppcheck) {
        console.log('cppcheck:');
        console.log(`  Command: ${plan.cppcheck.command}`);
        console.log('');
      }

      if (plan.iwyu) {
        console.log('include-what-you-use:');
        console.log(`  Command: ${plan.iwyu.command}`);
        console.log('');
      }

      if (plan.sanitizers) {
        console.log('Sanitizers:');
        console.log(`  CFLAGS: ${plan.sanitizers.flags}`);
        console.log(`  LDFLAGS: ${plan.sanitizers.ldflags}`);
        console.log('');
      }
    }

    process.exit(ExitCode.Success);
  });