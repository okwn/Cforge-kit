// Safe path validation utilities

import { readFileSync, readdirSync, statSync, existsSync } from 'fs';
import { join, resolve, normalize, sep } from 'path';

export const PROJECT_ROOT = process.cwd();

// Path traversal prevention - ensures paths stay within allowed directories
export function validatePath(targetPath: string, allowedRoots: string[] = [PROJECT_ROOT]): string {
  const normalized = normalize(targetPath);

  // Check for path traversal attempts
  if (normalized.includes('..')) {
    throw new Error(`Path traversal not allowed: ${targetPath}`);
  }

  // Resolve to absolute path
  const absolute = resolve(allowedRoots[0], normalized);

  // Ensure it's within allowed roots
  const isAllowed = allowedRoots.some(root => {
    const resolvedRoot = resolve(root);
    return absolute.startsWith(resolvedRoot + sep) || absolute === resolvedRoot;
  });

  if (!isAllowed) {
    throw new Error(`Path outside allowed directory: ${targetPath}`);
  }

  return absolute;
}

// Safe file read - only reads within project structure
export function safeReadFile(filePath: string): { content: string; success: true } | { success: false; error: string } {
  try {
    const validated = validatePath(filePath);
    if (!existsSync(validated)) {
      return { success: false, error: 'File not found' };
    }
    const stat = statSync(validated);
    if (!stat.isFile()) {
      return { success: false, error: 'Not a file' };
    }
    const content = readFileSync(validated, 'utf-8');
    return { content, success: true };
  } catch (err) {
    return { success: false, error: err instanceof Error ? err.message : 'Unknown error' };
  }
}

// Safe directory listing
export function safeReadDir(dirPath: string, recursive = false): { entries: string[]; success: true } | { success: false; error: string } {
  try {
    const validated = validatePath(dirPath);
    if (!existsSync(validated)) {
      return { success: false, error: 'Directory not found' };
    }
    const stat = statSync(validated);
    if (!stat.isDirectory()) {
      return { success: false, error: 'Not a directory' };
    }

    const entries: string[] = [];

    function walk(dir: string, depth: number): void {
      if (recursive && depth > 5) return; // Limit recursion depth

      const items = readdirSync(dir);
      for (const item of items) {
        const fullPath = join(dir, item);
        const relPath = fullPath.replace(validated, '').replace(/^[\\/]/, '');
        entries.push(relPath);

        if (recursive) {
          const itemStat = statSync(fullPath);
          if (itemStat.isDirectory() && !item.startsWith('.') && item !== 'node_modules') {
            walk(fullPath, depth + 1);
          }
        }
      }
    }

    walk(validated, 0);
    return { entries, success: true };
  } catch (err) {
    return { success: false, error: err instanceof Error ? err.message : 'Unknown error' };
  }
}

// Dry-run logging - logs what would be changed without making changes
export function logDryRun(action: string, details: Record<string, unknown>): void {
  console.log(`[DRY-RUN] ${action}:`, JSON.stringify(details, null, 2));
}