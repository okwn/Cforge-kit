// cfk init command - Initialize CForge Kit configuration

import { Command } from 'commander';
import { readFileSync, writeFileSync, existsSync } from 'fs';
import { join } from 'path';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface InitOptions {
  name?: string;
  language?: 'c' | 'cpp';
  projectType?: 'library' | 'cli' | 'service' | 'embedded' | 'game' | 'header-only';
  targetDir?: string;
  json?: boolean;
  write?: boolean;
}

function promptUser(question: string, defaultValue?: string): string {
  // For now, use default values since interactive prompts require readline
  return defaultValue || '';
}

export const command = new Command('init')
  .description('Initialize CForge Kit configuration')
  .option('--name <name>', 'Project name')
  .option('--language <c|cpp>', 'Programming language')
  .option('--project-type <type>', 'Project type: library, cli, service, embedded, game, header-only')
  .option('--target-dir <path>', 'Target directory (default: current directory)')
  .option('--json', 'Output as JSON')
  .option('--write', 'Actually write the config file (dry-run by default)')
  .action(async (opts: InitOptions) => {
    const targetDir = opts.targetDir || process.cwd();
    const configPath = join(targetDir, 'cforge.config.json');

    // Check if config already exists
    if (existsSync(configPath)) {
      const error = `Config file already exists at ${configPath}`;
      if (opts.json) {
        printJson({ success: false, error });
      } else {
        console.error(`Error: ${error}`);
      }
      process.exit(ExitCode.ValidationError);
    }

    // Build config
    const config = {
      $schema: 'https://cforge.dev/schema/v1',
      name: opts.name || 'my-project',
      language: opts.language || 'cpp',
      projectType: opts.projectType || 'cli',
      version: '0.1.0',
      build: {
        system: 'cmake',
        presets: ['debug', 'release']
      },
      quality: {
        clangFormat: 'llvm-ish',
        clangTidy: opts.language === 'c' ? 'c-safe' : 'cpp-modern'
      }
    };

    const output = {
      success: true,
      summary: `Config prepared for ${config.name}`,
      config,
      dryRun: !opts.write,
      configPath: opts.write ? configPath : undefined
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== CForge Kit Init ===\n');
      console.log(`Project: ${config.name}`);
      console.log(`Language: ${config.language}`);
      console.log(`Type: ${config.projectType}`);
      console.log(`\nConfig: ${JSON.stringify(config, null, 2)}\n`);
      if (opts.write) {
        writeFileSync(configPath, JSON.stringify(config, null, 2));
        console.log(`Written to: ${configPath}`);
      } else {
        console.log('Dry-run: no file written. Use --write to create config.');
      }
      console.log('');
    }

    if (opts.write) {
      writeFileSync(configPath, JSON.stringify(config, null, 2));
    }

    process.exit(ExitCode.Success);
  });