// CForge Kit Decision Engine
// Provides stack recommendations based on project characteristics and constraints

export interface DecisionInput {
  language: 'c' | 'cpp';
  projectType: 'library' | 'cli' | 'service' | 'embedded' | 'game' | 'header-only';
  targetPlatforms: Array<'linux' | 'macos' | 'windows' | 'freebsd' | 'wasm'>;
  constraints?: {
    noDynamicAllocation?: boolean;
    noExceptions?: boolean;
    noRtti?: boolean;
    singleThreaded?: boolean;
    minimalDeps?: boolean;
  };
  performanceCritical?: boolean;
  embedded?: boolean;
  libraryAbiStable?: boolean;
  dependencyPreference?: 'conan' | 'vcpkg' | 'pkg-config' | 'fetch-content' | 'vendor';
  compilerPreference?: 'gcc' | 'clang' | 'msvc' | 'any';
  standardPreference?: 'c11' | 'c17' | 'c23' | 'c++14' | 'c++17' | 'c++20' | 'c++23' | 'c++26';
  safetyLevel?: 'minimal' | 'mvp' | 'production';
}

export interface DecisionOutput {
  recommendedStandard: string;
  buildSystem: string;
  dependencyManager: string;
  template: string;
  testingFramework: string;
  staticAnalysisProfile: string;
  sanitizerProfile: string;
  warningProfile: string;
  ciMatrix: string[];
  notes: string[];
  risks: string[];
}

export function makeDecision(input: DecisionInput): DecisionOutput {
  const {
    language,
    projectType,
    targetPlatforms,
    constraints = {},
    performanceCritical = false,
    embedded = false,
    libraryAbiStable = false,
    dependencyPreference,
    compilerPreference = 'any',
    standardPreference,
    safetyLevel = 'mvp',
  } = input;

  const notes: string[] = [];
  const risks: string[] = [];

  // =========================================================================
  // Standard Selection
  // =========================================================================
  let recommendedStandard: string;

  if (language === 'c') {
    if (standardPreference) {
      recommendedStandard = 'C' + standardPreference.replace('c', '').toUpperCase();
    } else if (constraints.noDynamicAllocation) {
      recommendedStandard = 'C11'; // Static memory only
    } else {
      recommendedStandard = 'C17'; // Default unless user requests C23
    }

    if (recommendedStandard === 'C23') {
      notes.push('C23 support requires GCC 13+, Clang 16+, or MSVC 2022 17.8+');
      risks.push('C23 is relatively new — some embedded toolchains may not support it');
    }
  } else {
    // C++
    if (standardPreference) {
      const std = standardPreference.startsWith('c++') ? standardPreference : 'c++' + standardPreference.replace('c++', '');
      recommendedStandard = std.charAt(0).toUpperCase() + std.slice(1); // c++23 -> C++23
    } else if (performanceCritical) {
      recommendedStandard = 'C++20'; // Ranges, concepts, coroutines for perf
    } else if (embedded && constraints.noExceptions) {
      recommendedStandard = 'C++17'; // Solid embedded choice without exceptions
    } else {
      recommendedStandard = 'C++20'; // Modern default for general C++ projects
    }

    if (recommendedStandard === 'C++23') {
      notes.push('C++23 is supported by GCC 13+, Clang 16+, MSVC 2022 17.8+');
      risks.push('C++23 std::print, std::expected, constexpr operations — verify toolchain support');
    } else if (recommendedStandard === 'C++26') {
      notes.push('C++26 is experimental — use only if explicitly required');
      risks.push('C++26 std::executors, reflection — toolchain support is very limited');
      recommendedStandard = 'C++23'; // Fall back to C++23
    }
  }

  // =========================================================================
  // Build System
  // =========================================================================
  const buildSystem = 'CMake';
  const ninjaRecommended = !constraints.singleThreaded; // Ninja speeds up parallel builds

  if (ninjaRecommended) {
    notes.push('Ninja recommended for parallel builds — CMake will use Ninja if available');
  }

  // =========================================================================
  // Dependency Manager
  // =========================================================================
  let dependencyManager: string;

  if (dependencyPreference) {
    dependencyManager = dependencyPreference;
  } else if (embedded || constraints.minimalDeps) {
    dependencyManager = 'vendor'; // Vendor or pkg-config for embedded
    notes.push('Minimal dependencies — vendor third-party code or use pkg-config');
  } else if (libraryAbiStable) {
    dependencyManager = 'pkg-config'; // Stable ABI libraries prefer pkg-config to minimize ABI risk
    notes.push('ABI-stable library — using pkg-config to avoid heavy dependencies and ABI risk');
  } else if (language === 'cpp' && projectType !== 'header-only') {
    dependencyManager = 'vcpkg'; // Default for C++ dependency-heavy projects (not header-only)
    notes.push('vcpkg recommended for C++ — integrates with CMake, large package catalog');
  } else if (projectType === 'header-only') {
    dependencyManager = 'vcpkg'; // Header-only libs benefit from package manager
    notes.push('vcpkg recommended for header-only C++ libraries');
  } else {
    dependencyManager = 'pkg-config'; // Simple C projects use pkg-config
    notes.push('pkg-config recommended for C projects — lightweight, system-integrated');
  }

  // Embedded should avoid heavy package managers
  if (embedded) {
    risks.push('Embedded projects should limit external dependencies — prefer vendor/FetchContent');
  }

  // =========================================================================
  // Template Selection
  // =========================================================================
  let template: string;
  if (language === 'c') {
    switch (projectType) {
      case 'library': template = 'c-library'; break;
      case 'cli': template = 'c-cli'; break;
      case 'embedded': template = 'c-embedded'; break;
      default: template = 'c-cli';
    }
  } else {
    // cpp
    switch (projectType) {
      case 'library': template = libraryAbiStable ? 'cpp-library' : 'cpp-cmake-vcpkg'; break;
      case 'cli': template = 'cpp-cli'; break;
      case 'service': template = 'cpp-service-core'; break;
      case 'embedded': template = 'cpp-cli'; break; // Use cpp-cli for embedded C++
      case 'header-only': template = 'cpp-header-only'; break;
      case 'game': template = 'cpp-game-core'; break;
      default: template = 'cpp-cli';
    }
  }

  // =========================================================================
  // Testing Framework
  // =========================================================================
  let testingFramework: string;
  if (language === 'c') {
    if (constraints.minimalDeps || embedded) {
      testingFramework = 'Unity'; // Lightweight, no external deps
    } else if (constraints.noDynamicAllocation) {
      testingFramework = 'Unity'; // Static allocation only
    } else {
      testingFramework = 'CMocka'; // Standard C testing
    }
  } else {
    // C++
    if (embedded && constraints.noExceptions) {
      testingFramework = 'GoogleTest'; // Embedded C++ testing (no exceptions, no dynamic alloc)
    } else if (constraints.noExceptions) {
      testingFramework = 'GoogleTest'; // No exceptions in non-embedded C++
    } else if (projectType === 'game') {
      testingFramework = 'GameTest'; // Game-specific testing
    } else {
      testingFramework = 'Catch2'; // Modern, header-only C++
    }
  }

  // =========================================================================
  // Static Analysis Profile
  // =========================================================================
  let staticAnalysisProfile: string;
  if (safetyLevel === 'minimal') {
    staticAnalysisProfile = 'basic';
  } else if (safetyLevel === 'production') {
    staticAnalysisProfile = libraryAbiStable ? 'strict' : 'production';
  } else if (libraryAbiStable) {
    staticAnalysisProfile = 'strict'; // ABI-stable libraries need strict analysis even at mvp
  } else {
    staticAnalysisProfile = language === 'c' ? 'c-safe' : 'cpp-modern';
  }

  // clang-tidy configuration note
  const tidyProfile = language === 'c' ? 'c-safe' : (safetyLevel === 'production' ? 'cpp-strict' : 'cpp-modern');
  notes.push(`clang-tidy profile: ${tidyProfile}`);

  // =========================================================================
  // Sanitizer Profile
  // =========================================================================
  let sanitizerProfile: string;
  if (safetyLevel === 'minimal') {
    sanitizerProfile = 'none';
  } else if (safetyLevel === 'production') {
    sanitizerProfile = 'asan+ubsan+tsan'; // Full sanitizer suite
    risks.push('TSan has significant performance overhead — use only for debugging');
  } else if (embedded) {
    sanitizerProfile = 'asan+ubsan'; // Address and UB sanitizers for embedded
  } else {
    sanitizerProfile = 'asan+ubsan'; // Standard debug sanitizers
  }

  if (performanceCritical && sanitizerProfile !== 'none') {
    notes.push('Sanitizers add overhead — disable in release/production builds');
  }

  // =========================================================================
  // Warning Profile
  // =========================================================================
  let warningProfile: string;
  if (language === 'c') {
    // C: -Wconversion recommended for safety-critical code
    warningProfile = safetyLevel === 'production'
      ? '-Wall -Wextra -Wpedantic -Wconversion -Werror'
      : '-Wall -Wextra -Wpedantic -Werror';
  } else {
    // C++: -Wconversion only at production (too noisy for STL at mvp level)
    warningProfile = safetyLevel === 'production'
      ? '-Wall -Wextra -Wpedantic -Wconversion -Werror'
      : '-Wall -Wextra -Wpedantic -Werror';
  }

  // MSVC compatibility - only apply when explicitly targeting MSVC compiler
  if (targetPlatforms.includes('windows') && compilerPreference === 'msvc') {
    // MSVC uses different warning flags
    // /W4 is recommended, /permissive- enforces strict conformance
    warningProfile = safetyLevel === 'production'
      ? '/W4 /WX'
      : '/W4 /permissive-';
    notes.push('MSVC target — using MSVC-compatible warning flags');
  }

  // =========================================================================
  // CI Matrix
  // =========================================================================
  const ciMatrix: string[] = [];
  const hasWindows = targetPlatforms.includes('windows');
  const hasMacos = targetPlatforms.includes('macos');
  const hasLinux = targetPlatforms.includes('linux');

  // Always recommend compile_commands.json for clangd/clang-tidy
  ciMatrix.push('compile_commands.json generation');

  if (hasLinux) {
    ciMatrix.push('Linux (GCC/Clang) — GCC latest, Clang latest');
  }
  if (hasMacos) {
    ciMatrix.push('macOS (Clang) — Apple Clang, x86_64 + arm64');
  }
  if (hasWindows) {
    ciMatrix.push('Windows (MSVC, MinGW) — MSVC 2022, MinGW-w64');
  }
  if (targetPlatforms.includes('wasm')) {
    ciMatrix.push('Emscripten (WebAssembly) — wasm32 target');
  }
  if (targetPlatforms.includes('freebsd')) {
    ciMatrix.push('FreeBSD (Clang) — FreeBSD latest');
  }

  // Sanitizer CI
  if (sanitizerProfile !== 'none') {
    ciMatrix.push(`Sanitizers (${sanitizerProfile}) in CI debug builds`);
  }

  // Cross-compilation
  if (targetPlatforms.length > 2) {
    risks.push('Multi-platform cross-compilation requires careful CMake toolchain files');
  }

  // =========================================================================
  // ABI Considerations
  // =========================================================================
  if (libraryAbiStable) {
    notes.push('ABI stability required — avoid exposing STL types across library boundary');
    notes.push('Use opaque handles or Pimpl idiom — do not return std::string, std::vector');
    risks.push('ABI-stable libraries should avoid inline functions in public headers');
    // Only add destructor override warning for C++ (C doesn't have classes with virtual destructors)
    if (language === 'cpp') {
      warningProfile += ' -Wsuggest-destructor-override';
    }
  }

  // =========================================================================
  // Embedded Considerations
  // =========================================================================
  if (embedded) {
    notes.push('Embedded target — avoid exceptions, RTTI, and heavy STL by default');
    if (constraints.noExceptions) {
      notes.push('Exceptions disabled — no-throw guarantees required');
    }
    if (constraints.noRtti) {
      notes.push('RTTI disabled — use compile-time polymorphism (templates) instead');
    }
    if (constraints.noDynamicAllocation) {
      notes.push('No dynamic allocation — all memory must be statically allocated');
      testingFramework = 'Unity'; // Force Unity for no-heap constraint
    }
  }

  // =========================================================================
  // Performance Critical
  // =========================================================================
  if (performanceCritical) {
    notes.push('Performance critical — consider LTO, profile-guided optimization');
    notes.push('C++20 std::expected, constexpr algorithms, ranges for zero-overhead abstractions');
    if (language === 'cpp' && recommendedStandard === 'C++17') {
      recommendedStandard = 'C++20'; // Bump to C++20 for performance features
      notes.push('Bumped to C++20 for performance-critical code (ranges, constexpr algorithms)');
    }
  }

  return {
    recommendedStandard,
    buildSystem,
    dependencyManager,
    template,
    testingFramework,
    staticAnalysisProfile,
    sanitizerProfile,
    warningProfile,
    ciMatrix,
    notes,
    risks,
  };
}