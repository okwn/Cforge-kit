import { describe, it, expect, vi, beforeEach } from 'vitest';
import { validatePath, safeReadFile, safeReadDir, logDryRun } from '../src/utils/path-utils.js';

describe('Path Traversal Protection', () => {
  const originalCwd = process.cwd;

  beforeEach(() => {
    vi.spyOn(process, 'cwd').mockReturnValue('/home/oguz/Masaüstü/cforge-kit');
  });

  afterEach(() => {
    vi.restoreAllMocks();
  });

  describe('validatePath', () => {
    it('allows normal relative paths', () => {
      const result = validatePath('src/main.c');
      expect(result).toContain('src/main.c');
    });

    it('blocks path traversal with ..', () => {
      expect(() => validatePath('../etc/passwd')).toThrow('Path traversal not allowed');
    });

    it('blocks deeply nested traversal', () => {
      expect(() => validatePath('src/../../../etc/shadow')).toThrow('Path traversal not allowed');
    });

    it('blocks simple traversal attempt', () => {
      expect(() => validatePath('../etc')).toThrow();
    });

    it('blocks absolute path traversal attempts outside project', () => {
      expect(() => validatePath('/etc/passwd')).toThrow('Path outside allowed directory');
    });

    it('allows subdirectory access', () => {
      const result = validatePath('src');
      expect(result).toContain('src');
    });

    it('handles paths with multiple slashes', () => {
      const result = validatePath('src//lib///utils.c');
      expect(result).toContain('src/lib/utils.c');
    });
  });

  describe('safeReadFile', () => {
    it('returns error for non-existent file', () => {
      const result = safeReadFile('nonexistent/file.txt');
      expect(result.success).toBe(false);
      if (!result.success) {
        expect(result.error).toContain('not found') || result.error.includes('outside');
      }
    });

    it('blocks path traversal attempts', () => {
      const result = safeReadFile('../etc/passwd');
      expect(result.success).toBe(false);
      if (!result.success) {
        expect(result.error).toContain('Path traversal');
      }
    });

    it('blocks absolute path traversal', () => {
      const result = safeReadFile('/etc/hostname');
      expect(result.success).toBe(false);
      if (!result.success) {
        expect(result.error).toContain('outside');
      }
    });
  });

  describe('safeReadDir', () => {
    it('returns error for non-existent directory', () => {
      const result = safeReadDir('nonexistent/dir');
      expect(result.success).toBe(false);
      if (!result.success) {
        expect(result.error).toContain('not found') || result.error.includes('outside');
      }
    });

    it('blocks path traversal attempts', () => {
      const result = safeReadDir('../sibling');
      expect(result.success).toBe(false);
      if (!result.success) {
        expect(result.error).toContain('Path traversal');
      }
    });
  });
});

describe('Dry-Run Behavior', () => {
  let consoleLogSpy: ReturnType<typeof vi.spyOn>;

  beforeEach(() => {
    consoleLogSpy = vi.spyOn(console, 'log').mockImplementation(() => {});
  });

  afterEach(() => {
    consoleLogSpy.mockRestore();
  });

  describe('logDryRun', () => {
    it('logs action with details', () => {
      logDryRun('cfk_generate_scaffold', { template: 'cpp-library', targetPath: './output' });

      expect(consoleLogSpy).toHaveBeenCalledWith(
        '[DRY-RUN] cfk_generate_scaffold:',
        expect.any(String)
      );
    });

    it('includes action name in log', () => {
      logDryRun('test_action', { key: 'value' });

      expect(consoleLogSpy).toHaveBeenCalledWith(
        '[DRY-RUN] test_action:',
        expect.any(String)
      );
    });
  });
});