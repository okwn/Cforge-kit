// cfk scaffold command - Copy template into target directory

import { Command } from 'commander';
import { readdirSync, existsSync, statSync, mkdirSync, copyFileSync, readFileSync, writeFileSync } from 'fs';
import { join } from 'path';
import { validatePath, printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface ScaffoldOptions {
  template?: string;
  target?: string;
  json?: boolean;
  write?: boolean;
}

const TEMPLATES = [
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
  'cpp-game-core',
];

function getTemplateDir(template: string): string | null {
  const templateDir = join(process.cwd(), 'templates', template);
  return existsSync(templateDir) ? templateDir : null;
}

function copyTemplateRecursive(src: string, dest: string, dryRun: boolean): string[] {
  const files: string[] = [];

  if (!existsSync(src)) {
    return files;
  }

  const stat = statSync(src);
  if (stat.isDirectory()) {
    if (!dryRun) {
      mkdirSync(dest, { recursive: true });
    }
    const entries = readdirSync(src);
    for (const entry of entries) {
      files.push(...copyTemplateRecursive(join(src, entry), join(dest, entry), dryRun));
    }
  } else {
    files.push(dest);
    if (!dryRun) {
      const content = readFileSync(src, 'utf-8');
      writeFileSync(dest, content);
    }
  }

  return files;
}

export const command = new Command('scaffold')
  .description('Copy a template into target directory')
  .option('--template <name>', `Template name: ${TEMPLATES.join(', ')}`)
  .option('--target <path>', 'Target directory path (required)')
  .option('--json', 'Output as JSON')
  .option('--write', 'Actually write files (dry-run by default)')
  .action(async (opts: ScaffoldOptions) => {
    const template = opts.template;
    const target = opts.target;

    if (!template || !target) {
      const error = 'Both --template and --target are required';
      if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
        printJson({ success: false, error });
      } else {
        console.error(`Error: ${error}`);
        console.error(`Use --template to specify template and --target to specify destination`);
        console.error(`Available templates: ${TEMPLATES.join(', ')}`);
      }
      process.exit(ExitCode.UsageError);
    }

    // Validate template exists
    const templateDir = getTemplateDir(template);
    if (!templateDir) {
      const error = `Template not found: ${template}`;
      const error2 = `Available templates: ${TEMPLATES.join(', ')}`;
      if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
        printJson({ success: false, error, availableTemplates: TEMPLATES });
      } else {
        console.error(`Error: ${error}`);
        console.error(error2);
      }
      process.exit(ExitCode.NotFound);
    }

    // Validate target path (prevent path traversal)
    const validatedTarget = validatePath(target);
    const dryRun = !opts.write;

    // Copy template
    const files = copyTemplateRecursive(templateDir, validatedTarget, dryRun);

    const output = {
      success: true,
      template,
      target: validatedTarget,
      filesCreated: files.length,
      files: dryRun ? files : undefined,
      dryRun,
      summary: dryRun
        ? `Would copy ${files.length} files from template '${template}' to ${validatedTarget}`
        : `Copied ${files.length} files from template '${template}' to ${validatedTarget}`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== Scaffolding ===\n');
      console.log(`Template: ${template}`);
      console.log(`Target: ${validatedTarget}`);
      console.log(`Files: ${files.length}`);
      if (dryRun) {
        console.log('\nDry-run: no files written. Use --write to create files.');
      } else {
        console.log('\nFiles created:');
        for (const file of files) {
          console.log(`  + ${file}`);
        }
      }
      console.log('');
    }

    process.exit(ExitCode.Success);
  });