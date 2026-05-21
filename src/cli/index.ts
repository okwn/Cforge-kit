#!/usr/bin/env node

// CForge Kit CLI - Main Entry Point

import { program } from 'commander';
import { CommanderError } from 'commander';
import { readFileSync } from 'fs';
import { join } from 'path';

import * as doctor from './commands/doctor.js';
import * as init from './commands/init.js';
import * as inspect from './commands/inspect.js';
import * as recommend from './commands/recommend.js';
import * as scaffold from './commands/scaffold.js';
import * as cmake from './commands/cmake.js';
import * as analysisPlan from './commands/analysis-plan.js';
import * as securityPlan from './commands/security-plan.js';
import * as explainDiagnostic from './commands/explain-diagnostic.js';
import * as templates from './commands/templates.js';
import * as rules from './commands/rules.js';

const packageJson = JSON.parse(readFileSync(join(process.cwd(), 'package.json'), 'utf-8'));

program
  .name('cfk')
  .description('CForge Kit CLI - C/C++ development toolkit')
  .version(packageJson.version);

// Global --json flag - stored on globalThis so commands can access it
program.option('--json', 'Output as JSON');

// Store global opts before running commands
program.on('option:json', () => {
  (globalThis as { CFK_JSON?: boolean }).CFK_JSON = true;
});

// Add commands
program.addCommand(doctor.command);
program.addCommand(init.command);
program.addCommand(inspect.command);
program.addCommand(recommend.command);
program.addCommand(scaffold.command);
program.addCommand(cmake.command);
program.addCommand(analysisPlan.command);
program.addCommand(securityPlan.command);
program.addCommand(explainDiagnostic.command);
program.addCommand(templates.command);
program.addCommand(rules.command);

// Handle errors gracefully
try {
  program.parse();
} catch (err) {
  if (err instanceof CommanderError) {
    process.exit(err.exitCode);
  }
  console.error('Error:', err instanceof Error ? err.message : err);
  process.exit(1);
}
