// CLI utilities for CForge Kit

import { execSync } from 'child_process';
import { readFileSync, existsSync, readdirSync, statSync } from 'fs';
import { resolve, normalize, sep } from 'path';

export const PROJECT_ROOT = process.cwd();

// Exit codes
export const ExitCode = {
  Success: 0,
  UsageError: 1,
  NotFound: 2,
  ExecutionError: 3,
  ValidationError: 4,
} as const;

// Path traversal prevention
export function validatePath(targetPath: string, allowedRoots: string[] = [PROJECT_ROOT]): string {
  const normalized = normalize(targetPath);

  if (normalized.includes('..')) {
    throw new Error(`Path traversal not allowed: ${targetPath}`);
  }

  const absolute = resolve(allowedRoots[0], normalized);

  const isAllowed = allowedRoots.some(root => {
    const resolvedRoot = resolve(root);
    return absolute.startsWith(resolvedRoot + sep) || absolute === resolvedRoot;
  });

  if (!isAllowed) {
    throw new Error(`Path outside allowed directory: ${targetPath}`);
  }

  return absolute;
}

// Check if command exists
export function commandExists(cmd: string): boolean {
  try {
    execSync(`which ${cmd} 2>/dev/null`, { stdio: 'ignore' });
    return true;
  } catch {
    return false;
  }
}

// Get command version
export function getCommandVersion(cmd: string): string | null {
  try {
    const version = execSync(`${cmd} --version 2>/dev/null | head -1`, { stdio: 'pipe' }).toString().trim();
    return version || null;
  } catch {
    return null;
  }
}

// Output formatting
export function printJson(data: unknown): void {
  console.log(JSON.stringify(data, null, 2));
}

export function printError(message: string, exitCode = ExitCode.ExecutionError): never {
  console.error(`Error: ${message}`);
  process.exit(exitCode);
}

// Read JSON file safely
export function readJsonFile(filePath: string): unknown | null {
  try {
    if (!existsSync(filePath)) return null;
    const content = readFileSync(filePath, 'utf-8');
    return JSON.parse(content);
  } catch {
    return null;
  }
}

// List directory contents
export function listDir(dirPath: string, recursive = false): string[] {
  const entries: string[] = [];

  function walk(dir: string, depth: number): void {
    if (depth > 5) return;
    try {
      const items = readdirSync(dir);
      for (const item of items) {
        if (item.startsWith('.')) continue;
        const fullPath = join(dir, item);
        entries.push(fullPath);
        if (recursive) {
          const stat = statSync(fullPath);
          if (stat.isDirectory()) {
            walk(fullPath, depth + 1);
          }
        }
      }
    } catch {
      // Skip unreadable directories
    }
  }

  walk(dirPath, 0);
  return entries;
}

function join(...parts: string[]): string {
  return parts.filter(Boolean).join('/');
}