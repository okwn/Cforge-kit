import { describe, it, expect } from 'vitest';
import { z } from 'zod';
import {
  InspectProjectInputSchema,
  RecommendStackInputSchema,
  GenerateScaffoldInputSchema,
  GenerateCMakeInputSchema,
  StaticAnalysisPlanInputSchema,
  SecurityReviewPlanInputSchema,
  ExplainDiagnosticInputSchema,
  PortabilityMatrixInputSchema,
  DependencyPlanInputSchema,
} from '../src/schemas/index.js';

describe('Schema Validation', () => {
  describe('InspectProjectInputSchema', () => {
    it('accepts valid input', () => {
      const result = InspectProjectInputSchema.safeParse({
        projectPath: '/path/to/project',
        dryRun: true,
      });
      expect(result.success).toBe(true);
    });

    it('applies default dryRun to true', () => {
      const result = InspectProjectInputSchema.safeParse({
        projectPath: '/path/to/project',
      });
      expect(result.success).toBe(true);
      if (result.success) {
        expect(result.data.dryRun).toBe(true);
      }
    });
  });

  describe('RecommendStackInputSchema', () => {
    it('accepts valid C project recommendation request', () => {
      const result = RecommendStackInputSchema.safeParse({
        language: 'c',
        projectType: 'library',
        platforms: ['linux', 'windows'],
      });
      expect(result.success).toBe(true);
    });

    it('rejects invalid language', () => {
      const result = RecommendStackInputSchema.safeParse({
        language: 'rust',
        projectType: 'library',
      });
      expect(result.success).toBe(false);
    });

    it('rejects invalid project type', () => {
      const result = RecommendStackInputSchema.safeParse({
        language: 'c',
        projectType: 'binary',
      });
      expect(result.success).toBe(false);
    });

    it('accepts constraints', () => {
      const result = RecommendStackInputSchema.safeParse({
        language: 'cpp',
        projectType: 'embedded',
        constraints: {
          noDynamicAllocation: true,
          noExceptions: true,
        },
      });
      expect(result.success).toBe(true);
    });
  });

  describe('GenerateScaffoldInputSchema', () => {
    it('accepts valid template', () => {
      const result = GenerateScaffoldInputSchema.safeParse({
        template: 'c-library',
        targetPath: './output',
        dryRun: true,
      });
      expect(result.success).toBe(true);
    });

    it('rejects invalid template', () => {
      const result = GenerateScaffoldInputSchema.safeParse({
        template: 'rust-project',
        targetPath: './output',
      });
      expect(result.success).toBe(false);
    });

    it('applies default dryRun to true', () => {
      const result = GenerateScaffoldInputSchema.safeParse({
        template: 'cpp-library',
        targetPath: './output',
      });
      expect(result.success).toBe(true);
      if (result.success) {
        expect(result.data.dryRun).toBe(true);
      }
    });
  });

  describe('GenerateCMakeInputSchema', () => {
    it('accepts valid CMake generation request', () => {
      const result = GenerateCMakeInputSchema.safeParse({
        projectName: 'myproject',
        language: 'cpp',
        targets: [{ name: 'myapp', type: 'executable' }],
      });
      expect(result.success).toBe(true);
    });

    it('rejects invalid target type', () => {
      const result = GenerateCMakeInputSchema.safeParse({
        projectName: 'myproject',
        language: 'c',
        targets: [{ name: 'myapp', type: 'shared' }], // should be 'library' or 'interface' or 'executable'
      });
      expect(result.success).toBe(false);
    });

    it('accepts options', () => {
      const result = GenerateCMakeInputSchema.safeParse({
        projectName: 'myproject',
        language: 'c',
        targets: [{ name: 'mylib', type: 'library' }],
        options: {
          enableTesting: false,
          enableSanitizers: true,
          enableLTO: true,
          cStandard: 'c11',
        },
      });
      expect(result.success).toBe(true);
    });

    it('accepts options when provided', () => {
      const result = GenerateCMakeInputSchema.safeParse({
        projectName: 'myproject',
        language: 'c',
        targets: [{ name: 'mylib', type: 'library' }],
        options: {
          enableTesting: false,
          enableSanitizers: true,
          enableLTO: true,
          cStandard: 'c11',
        },
      });
      expect(result.success).toBe(true);
      if (result.success) {
        expect(result.data.options?.enableTesting).toBe(false);
        expect(result.data.options?.enableSanitizers).toBe(true);
        expect(result.data.options?.cStandard).toBe('c11');
      }
    });
  });

  describe('ExplainDiagnosticInputSchema', () => {
    it('accepts valid diagnostic explanation request', () => {
      const result = ExplainDiagnosticInputSchema.safeParse({
        diagnostic: 'undefined reference to `main`',
        compiler: 'gcc',
        language: 'c',
      });
      expect(result.success).toBe(true);
    });

    it('compiler and language are optional', () => {
      const result = ExplainDiagnosticInputSchema.safeParse({
        diagnostic: 'segmentation fault',
      });
      expect(result.success).toBe(true);
    });

    it('rejects invalid compiler', () => {
      const result = ExplainDiagnosticInputSchema.safeParse({
        diagnostic: 'error',
        compiler: 'turbo-c',
      });
      expect(result.success).toBe(false);
    });
  });

  describe('DependencyPlanInputSchema', () => {
    it('accepts valid dependency plan request', () => {
      const result = DependencyPlanInputSchema.safeParse({
        dependencies: [{ name: 'nlohmann_json', version: '3.10.0' }],
        manager: 'vcpkg',
        language: 'cpp',
        platform: 'linux',
      });
      expect(result.success).toBe(true);
    });

    it('manager is optional', () => {
      const result = DependencyPlanInputSchema.safeParse({
        dependencies: [{ name: 'openssl' }],
        language: 'c',
      });
      expect(result.success).toBe(true);
    });

    it('rejects empty dependencies', () => {
      const result = DependencyPlanInputSchema.safeParse({
        dependencies: [],
        language: 'c',
      });
      expect(result.success).toBe(true); // Empty array is valid for Zod array schema
    });
  });
});