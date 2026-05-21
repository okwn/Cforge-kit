import { describe, it, expect } from 'vitest';
import { makeDecision, DecisionInput, DecisionOutput } from '../src/shared/decisionEngine.js';

describe('Decision Engine', () => {
  // =============================================================================
  // Scenario 1: Basic C CLI project
  // =============================================================================
  describe('Scenario 1: Basic C CLI', () => {
    it('recommends C17 for basic C CLI', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'cli',
        targetPlatforms: ['linux', 'macos', 'windows'],
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C17');
      expect(result.buildSystem).toBe('CMake');
      expect(result.testingFramework).toBe('CMocka');
      expect(result.dependencyManager).toBe('pkg-config');
    });
  });

  // =============================================================================
  // Scenario 2: Basic C++ CLI project
  // =============================================================================
  describe('Scenario 2: Basic C++ CLI', () => {
    it('recommends C++20 for basic C++ CLI', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'cli',
        targetPlatforms: ['linux', 'macos', 'windows'],
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C++20');
      expect(result.buildSystem).toBe('CMake');
      expect(result.testingFramework).toBe('Catch2');
      expect(result.dependencyManager).toBe('vcpkg');
    });
  });

  // =============================================================================
  // Scenario 3: C library with no dynamic allocation
  // =============================================================================
  describe('Scenario 3: C embedded library with no dynamic allocation', () => {
    it('recommends C11 for no-heap constraint', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'library',
        targetPlatforms: ['linux'],
        constraints: { noDynamicAllocation: true },
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C11');
      expect(result.testingFramework).toBe('Unity');
      expect(result.dependencyManager).toBe('pkg-config');
    });
  });

  // =============================================================================
  // Scenario 4: C++ service with performance critical
  // =============================================================================
  describe('Scenario 4: C++ service with performance-critical', () => {
    it('recommends C++20 with performance notes', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'service',
        targetPlatforms: ['linux', 'macos', 'windows'],
        performanceCritical: true,
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C++20');
      expect(result.notes.some(n => n.includes('Performance critical'))).toBe(true);
      expect(result.notes.some(n => n.includes('LTO'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 5: C library with ABI stability
  // =============================================================================
  describe('Scenario 5: C++ library with ABI stability', () => {
    it('uses pkg-config and adds ABI notes', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'library',
        targetPlatforms: ['linux', 'macos', 'windows'],
        libraryAbiStable: true,
      };
      const result = makeDecision(input);
      expect(result.dependencyManager).toBe('pkg-config');
      expect(result.notes.some(n => n.includes('ABI stability'))).toBe(true);
      expect(result.notes.some(n => n.includes('opaque handles'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 6: C embedded project
  // =============================================================================
  describe('Scenario 6: C embedded project', () => {
    it('recommends minimal deps and adds embedded notes', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'embedded',
        targetPlatforms: ['linux'],
        embedded: true,
        constraints: { noDynamicAllocation: true, noExceptions: true },
      };
      const result = makeDecision(input);
      expect(result.dependencyManager).toBe('vendor');
      expect(result.testingFramework).toBe('Unity');
      expect(result.notes.some(n => n.includes('Embedded'))).toBe(true);
      expect(result.notes.some(n => n.includes('No dynamic allocation'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 7: C++ game project
  // =============================================================================
  describe('Scenario 7: C++ game project', () => {
    it('recommends game template and catches exceptions', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'game',
        targetPlatforms: ['linux', 'windows'],
      };
      const result = makeDecision(input);
      expect(result.template).toBe('cpp-game-core');
      expect(result.testingFramework).toBe('GameTest');
    });
  });

  // =============================================================================
  // Scenario 8: C++ header-only library
  // =============================================================================
  describe('Scenario 8: C++ header-only library', () => {
    it('recommends header-only template', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'header-only',
        targetPlatforms: ['linux', 'macos', 'windows'],
      };
      const result = makeDecision(input);
      expect(result.template).toBe('cpp-header-only');
      expect(result.dependencyManager).toBe('vcpkg');
    });
  });

  // =============================================================================
  // Scenario 9: C project with minimal deps constraint
  // =============================================================================
  describe('Scenario 9: C project with minimal deps', () => {
    it('uses vendor and Unity testing', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'cli',
        targetPlatforms: ['linux'],
        constraints: { minimalDeps: true },
      };
      const result = makeDecision(input);
      expect(result.dependencyManager).toBe('vendor');
      expect(result.testingFramework).toBe('Unity');
    });
  });

  // =============================================================================
  // Scenario 10: C++ project with no exceptions
  // =============================================================================
  describe('Scenario 10: C++ project with no exceptions', () => {
    it('uses GoogleTest', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'service',
        targetPlatforms: ['linux'],
        constraints: { noExceptions: true },
      };
      const result = makeDecision(input);
      expect(result.testingFramework).toBe('GoogleTest');
      // Note: exception-related notes are only added for embedded projects
    });
  });

  // =============================================================================
  // Scenario 11: C++ project with no RTTI
  // =============================================================================
  describe('Scenario 11: C++ project with no RTTI', () => {
    it('adds RTTI-related notes when embedded', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'embedded',
        targetPlatforms: ['linux'],
        embedded: true,
        constraints: { noRtti: true },
      };
      const result = makeDecision(input);
      expect(result.notes.some(n => n.includes('RTTI disabled'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 12: C project with standard preference C11
  // =============================================================================
  describe('Scenario 12: C project with explicit C11 preference', () => {
    it('respects standard preference', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'cli',
        targetPlatforms: ['linux'],
        standardPreference: 'c11',
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C11');
    });
  });

  // =============================================================================
  // Scenario 13: C++ project with explicit C++23 preference
  // =============================================================================
  describe('Scenario 13: C++ project with explicit C++23 preference', () => {
    it('respects C++23 preference with notes', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'cli',
        targetPlatforms: ['linux'],
        standardPreference: 'c++23',
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C++23');
      expect(result.notes.some(n => n.includes('C++23'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 14: C++ project targeting wasm
  // =============================================================================
  describe('Scenario 14: C++ project targeting WebAssembly', () => {
    it('includes emscripten in CI matrix', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'cli',
        targetPlatforms: ['linux', 'wasm'],
      };
      const result = makeDecision(input);
      expect(result.ciMatrix.some(c => c.includes('Emscripten'))).toBe(true);
      expect(result.ciMatrix.some(c => c.includes('WebAssembly'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 15: Production safety level
  // =============================================================================
  describe('Scenario 15: Production safety level', () => {
    it('includes TSan in sanitizer profile for production', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'service',
        targetPlatforms: ['linux', 'macos'],  // Not Windows to avoid MSVC flags
        safetyLevel: 'production',
      };
      const result = makeDecision(input);
      expect(result.sanitizerProfile).toBe('asan+ubsan+tsan');
      expect(result.staticAnalysisProfile).toBe('production');
      expect(result.warningProfile).toContain('Wconversion');
      expect(result.warningProfile).toContain('Werror');
    });
  });

  // =============================================================================
  // Scenario 16: Minimal safety level
  // =============================================================================
  describe('Scenario 16: Minimal safety level', () => {
    it('disables sanitizers for minimal safety', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'cli',
        targetPlatforms: ['linux'],
        safetyLevel: 'minimal',
      };
      const result = makeDecision(input);
      expect(result.sanitizerProfile).toBe('none');
      expect(result.staticAnalysisProfile).toBe('basic');
    });
  });

  // =============================================================================
  // Scenario 17: MSVC on Windows
  // =============================================================================
  describe('Scenario 17: Windows targeting MSVC', () => {
    it('uses MSVC-compatible warning flags', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'cli',
        targetPlatforms: ['windows'],
        compilerPreference: 'msvc',
      };
      const result = makeDecision(input);
      expect(result.warningProfile).toContain('/W4');
      expect(result.warningProfile).toContain('/permissive-');
      expect(result.notes.some(n => n.includes('MSVC'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 18: C project with single threaded constraint
  // =============================================================================
  describe('Scenario 18: C project with single threaded constraint', () => {
    it('works with single threaded constraint', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'embedded',
        targetPlatforms: ['linux'],
        constraints: { singleThreaded: true },
      };
      const result = makeDecision(input);
      expect(result.buildSystem).toBe('CMake');
      expect(result.notes.some(n => n.includes('Ninja recommended'))).toBe(false); // single threaded disables Ninja note
    });
  });

  // =============================================================================
  // Scenario 19: Multi-platform with many targets
  // =============================================================================
  describe('Scenario 19: Multi-platform with cross-compilation', () => {
    it('warns about cross-compilation complexity', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'library',
        targetPlatforms: ['linux', 'macos', 'windows', 'freebsd'],
      };
      const result = makeDecision(input);
      expect(result.risks.some(r => r.includes('cross-compilation'))).toBe(true);
      expect(result.ciMatrix.length).toBeGreaterThanOrEqual(4);
    });
  });

  // =============================================================================
  // Scenario 20: C library with preferred Conan
  // =============================================================================
  describe('Scenario 20: C++ library with Conan preference', () => {
    it('respects dependency preference', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'service',
        targetPlatforms: ['linux', 'windows'],
        dependencyPreference: 'conan',
      };
      const result = makeDecision(input);
      expect(result.dependencyManager).toBe('conan');
    });
  });

  // =============================================================================
  // Scenario 21: C++ with safetyLevel production and ABI stable
  // =============================================================================
  describe('Scenario 21: C++ library ABI stable + production safety', () => {
    it('combines ABI and production concerns', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'library',
        targetPlatforms: ['linux', 'macos', 'windows'],
        libraryAbiStable: true,
        safetyLevel: 'production',
      };
      const result = makeDecision(input);
      expect(result.staticAnalysisProfile).toBe('strict');
      expect(result.sanitizerProfile).toBe('asan+ubsan+tsan');
      expect(result.notes.some(n => n.includes('ABI stability'))).toBe(true);
      expect(result.notes.some(n => n.includes('opaque handles'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 22: Default safety level is mvp
  // =============================================================================
  describe('Scenario 22: Default safety level is mvp', () => {
    it('defaults to mvp safety level', () => {
      const input: DecisionInput = {
        language: 'c',
        projectType: 'cli',
        targetPlatforms: ['linux'],
        // No safetyLevel specified
      };
      const result = makeDecision(input);
      expect(result.sanitizerProfile).toBe('asan+ubsan');
      expect(result.staticAnalysisProfile).toBe('c-safe');
    });
  });

  // =============================================================================
  // Scenario 23: Embedded with performance critical
  // =============================================================================
  describe('Scenario 23: C++ embedded with performance critical', () => {
    it('bumps to C++20 and adds performance notes', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'embedded',
        targetPlatforms: ['linux'],
        embedded: true,
        performanceCritical: true,
        constraints: { noExceptions: true },
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C++20');
      expect(result.notes.some(n => n.includes('Performance critical'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 24: C++ project with C++26 preference (should fall back to C++23)
  // =============================================================================
  describe('Scenario 24: C++ project with C++26 preference (experimental)', () => {
    it('falls back to C++23 for C++26', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'cli',
        targetPlatforms: ['linux'],
        standardPreference: 'c++26',
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C++23');
      expect(result.risks.some(r => r.includes('C++26'))).toBe(true);
      expect(result.risks.some(r => r.includes('toolchain support'))).toBe(true);
    });
  });

  // =============================================================================
  // Scenario 25: Full input with all parameters
  // =============================================================================
  describe('Scenario 25: Full input with all parameters', () => {
    it('handles complete decision input', () => {
      const input: DecisionInput = {
        language: 'cpp',
        projectType: 'service',
        targetPlatforms: ['linux', 'macos', 'windows'],
        constraints: {
          noDynamicAllocation: false,
          noExceptions: true,
          noRtti: false,
          singleThreaded: false,
          minimalDeps: false,
        },
        performanceCritical: true,
        embedded: false,
        libraryAbiStable: true,
        dependencyPreference: 'vcpkg',
        compilerPreference: 'clang',
        standardPreference: 'c++20',
        safetyLevel: 'production',
      };
      const result = makeDecision(input);
      expect(result.recommendedStandard).toBe('C++20');
      expect(result.buildSystem).toBe('CMake');
      expect(result.dependencyManager).toBe('vcpkg');
      expect(result.sanitizerProfile).toBe('asan+ubsan+tsan');
      expect(result.staticAnalysisProfile).toBe('strict');
      expect(result.warningProfile).toContain('Wconversion');
      expect(result.warningProfile).toContain('Werror');
    });
  });
});