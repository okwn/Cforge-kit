# Decision Engine Architecture

## Context

The Decision Engine is a core component of CForge Kit that provides intelligent stack recommendations for C/C++ projects. It takes project characteristics and constraints as input and produces a comprehensive recommendation covering language standard, build system, dependency management, testing framework, static analysis, sanitizers, compiler warnings, and CI matrix.

## Design Goals

1. **Sensible Defaults**: C17 for C, C++20 for C++ unless user specifies otherwise
2. **Constraint-Aware**: Respect no-dynamic-allocation, no-exceptions, embedded, etc.
3. **Safety-Parameterized**: Three levels (minimal/mvp/production) scale tooling appropriately
4. **Platform-Informed**: Recommend toolchains based on target platforms
5. **Risk-Aware**: Flag potential issues like ABI stability concerns or experimental standards

## Decision Inputs

```typescript
interface DecisionInput {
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
```

## Decision Outputs

```typescript
interface DecisionOutput {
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
```

## Decision Logic

### Standard Selection

| Condition | C Standard | C++ Standard |
|-----------|-----------|-------------|
| User specified preference | As specified | As specified (with uppercasing) |
| No dynamic allocation (C) | C11 | — |
| Performance critical (C++) | — | C++20 |
| Embedded + no exceptions (C++) | — | C++17 |
| Default | C17 | C++20 |
| C++26 specified | — | C++23 (fallback, C++26 is experimental) |

### Dependency Manager

| Condition | Manager |
|-----------|---------|
| User specified | As specified |
| Embedded or minimal deps | vendor |
| ABI-stable library | pkg-config |
| C++ (not header-only) | vcpkg |
| C (default) | pkg-config |

### Testing Framework

| Condition | Framework |
|-----------|-----------|
| C + minimal deps/embedded/no-heap | Unity |
| C (default) | CMocka |
| C++ + no exceptions (non-embedded) | GoogleTest |
| C++ + embedded + no exceptions | GoogleTest |
| C++ + game | GameTest |
| C++ (default) | Catch2 |

### Static Analysis Profile

| Safety Level | C Profile | C++ Profile |
|-------------|-----------|-------------|
| minimal | basic | basic |
| mvp | c-safe | cpp-modern |
| mvp + ABI-stable | strict | strict |
| production | strict | production (or strict if ABI-stable) |

### Sanitizer Profile

| Safety Level | Sanitizers |
|-------------|------------|
| minimal | none |
| mvp | asan+ubsan |
| mvp + embedded | asan+ubsan |
| production | asan+ubsan+tsan |

### Warning Profile

| Language | Safety Level | Flags |
|----------|-------------|-------|
| C/C++ | minimal/mvp | `-Wall -Wextra -Wpedantic -Werror` |
| C/C++ | production | `-Wall -Wextra -Wpedantic -Wconversion -Werror` |
| C/C++ | production + ABI-stable | + `-Wsuggest-destructor-override` |
| MSVC (Windows) | minimal/mvp | `/W4` |
| MSVC (Windows) | production | `/W4 /WX` |

## CI Matrix Generation

The CI matrix is built from target platforms:
- `compile_commands.json generation` (always included for tooling)
- Linux: `Linux (GCC/Clang) — GCC latest, Clang latest`
- macOS: `macOS (Clang) — Apple Clang, x86_64 + arm64`
- Windows: `Windows (MSVC, MinGW) — MSVC 2022, MinGW-w64`
- WASM: `Emscripten (WebAssembly) — wasm32 target`
- FreeBSD: `FreeBSD (Clang) — FreeBSD latest`
- Sanitizers: `Sanitizers ({profile}) in CI debug builds`

## Notes and Risks

Notes are informational (e.g., "Ninja recommended for parallel builds"). Risks flag potential issues (e.g., "TSan has significant performance overhead").

Key notes generated:
- Ninja recommendation when not single-threaded
- ABI stability requirements when `libraryAbiStable=true`
- Embedded constraints when `embedded=true`
- Performance-critical considerations

Key risks generated:
- C23/C++23/C++26 toolchain support limitations
- Cross-compilation complexity with 3+ platforms
- Embedded dependency concerns
- ABI-stable inline function warnings

## Integration Points

### MCP Tool: `cfk_recommend_stack`
The decision engine powers `cfk_recommend_stack`, providing structured recommendations with notes and risks.

### CLI: `cfk recommend`
The CLI command wraps the decision engine and formats output for human readability, with new flags:
- `--performance-critical`
- `--embedded`
- `--library-abi-stable`
- `--safety-level <minimal|mvp|production>`

## Usage Example

```typescript
import { makeDecision } from './shared/decisionEngine.js';

const result = makeDecision({
  language: 'cpp',
  projectType: 'library',
  targetPlatforms: ['linux', 'macos', 'windows'],
  libraryAbiStable: true,
  safetyLevel: 'production',
});

console.log(result);
// {
//   recommendedStandard: 'C++20',
//   buildSystem: 'CMake',
//   dependencyManager: 'pkg-config',
//   template: 'cpp-library',
//   testingFramework: 'Catch2',
//   staticAnalysisProfile: 'strict',
//   sanitizerProfile: 'asan+ubsan+tsan',
//   warningProfile: '-Wall -Wextra -Wpedantic -Wconversion -Werror -Wsuggest-destructor-override',
//   ciMatrix: ['compile_commands.json generation', ...],
//   notes: ['ABI-stable library — using pkg-config...', ...],
//   risks: ['ABI-stable libraries should avoid inline functions...']
// }
```

## Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                        Decision Engine                          │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│  ┌───────────────┐    ┌──────────────────┐    ┌──────────────┐ │
│  │  Input         │───▶│  Standard        │───▶│              │ │
│  │  Validation   │    │  Selection       │    │              │ │
│  └───────────────┘    └──────────────────┘    │              │ │
│                                               │              │ │
│  ┌───────────────┐    ┌──────────────────┐    │   Output     │ │
│  │  Constraint   │───▶│  Dependency      │───▶│   Builder    │ │
│  │  Processing   │    │  Manager          │    │              │ │
│  └───────────────┘    └──────────────────┘    │              │ │
│                                               │              │ │
│  ┌───────────────┐    ┌──────────────────┐    │              │ │
│  │  Platform     │───▶│  CI Matrix        │───▶│              │ │
│  │  Analysis     │    │  Generation       │    │              │ │
│  └───────────────┘    └──────────────────┘    └──────────────┘ │
│                                                                 │
│  ┌───────────────┐    ┌──────────────────┐                     │
│  │  Safety       │───▶│  Sanitizer        │                     │
│  │  Level        │    │  Profile          │                     │
│  └───────────────┘    └──────────────────┘                     │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

## Future Enhancements

1. **Compiler Support Detection**: Query system for actual compiler versions to validate C++23/C++26 support
2. **Custom Rule Packs**: Allow users to specify custom rule pack paths
3. **Template Variables**: Inject project name and author into recommendations
4. **Architecture Decision Records**: Generate ADRs based on decision outcomes
5. **Toolchain Files**: Optionally generate CMake toolchain files for cross-compilation