# Phase 7: Agent Playbooks and Decision Engine Report

## Executive Summary

Phase 7 implemented agent playbooks and a decision engine to make CForge Kit genuinely useful for AI agents working on C/C++ projects. The decision engine provides intelligent stack recommendations based on project characteristics and constraints, while the playbooks provide step-by-step guidance for common development scenarios.

## Implementation Summary

### Files Created

#### Decision Engine
| File | Description |
|------|-------------|
| `src/shared/decisionEngine.ts` | Core decision engine with all recommendation logic |
| `docs/architecture/08_DECISION_ENGINE.md` | Architecture documentation |

#### Playbooks (12 documents)
| File | Description |
|------|-------------|
| `docs/agent-usage/playbooks/new-c-cli.md` | New C CLI project from scratch |
| `docs/agent-usage/playbooks/new-c-library.md` | New C library with ABI considerations |
| `docs/agent-usage/playbooks/new-cpp-cli.md` | New C++ CLI project |
| `docs/agent-usage/playbooks/new-cpp-library.md` | New C++ library design |
| `docs/agent-usage/playbooks/modernize-legacy-cpp.md` | Legacy C++ modernization |
| `docs/agent-usage/playbooks/harden-c-codebase.md` | C security hardening |
| `docs/agent-usage/playbooks/port-linux-to-windows.md` | Cross-platform porting |
| `docs/agent-usage/playbooks/add-tests-to-c-project.md` | Test infrastructure |
| `docs/agent-usage/playbooks/add-sanitizers.md` | ASan/UBSan/TSan integration |
| `docs/agent-usage/playbooks/debug-linker-error.md` | Linker troubleshooting |
| `docs/agent-usage/playbooks/debug-cmake-error.md` | CMake troubleshooting |
| `docs/agent-usage/playbooks/embedded-c-project.md` | Embedded C development |
| `docs/agent-usage/playbooks/performance-critical-cpp.md` | Performance optimization |

#### Tests
| File | Description |
|------|-------------|
| `tests/decision-engine.test.ts` | 25 test scenarios covering decision logic |

#### Updated Files
| File | Change |
|------|--------|
| `src/tools/index.ts` | Updated `cfk_recommend_stack` to use decision engine |
| `src/cli/commands/recommend.ts` | Enhanced CLI with new flags and decision engine integration |

## Decision Engine

### Inputs
- `language`: c | cpp
- `projectType`: library | cli | service | embedded | game | header-only
- `targetPlatforms`: linux | macos | windows | freebsd | wasm
- `constraints`: noDynamicAllocation, noExceptions, noRtti, singleThreaded, minimalDeps
- `performanceCritical`: boolean
- `embedded`: boolean
- `libraryAbiStable`: boolean
- `dependencyPreference`: conan | vcpkg | pkg-config | fetch-content | vendor
- `compilerPreference`: gcc | clang | msvc | any
- `standardPreference`: c11 | c17 | c23 | c++14 | c++17 | c++20 | c++23 | c++26
- `safetyLevel`: minimal | mvp | production

### Outputs
- `recommendedStandard`: C17/C11/C23 or C++20/C++17/etc.
- `buildSystem`: CMake (always)
- `dependencyManager`: vcpkg | pkg-config | vendor | conan | fetch-content
- `template`: Template name for scaffolding
- `testingFramework`: Catch2 | CMocka | Unity | GoogleTest | GameTest
- `staticAnalysisProfile`: c-safe | cpp-modern | cpp-strict | production | basic | strict
- `sanitizerProfile`: asan+ubsan | asan+ubsan+tsan | none
- `warningProfile`: Compiler flags
- `ciMatrix`: Platform and sanitizer CI entries
- `notes`: Informational messages
- `risks`: Warning messages

### Key Rules
1. **C Default**: C17 (C11 if noDynamicAllocation)
2. **C++ Default**: C++20 (C++17 for embedded without exceptions)
3. **C++23**: Supported but flagged; C++26 falls back to C++23
4. **Embedded**: vendor deps, Unity testing, minimal deps
5. **ABI-stable**: pkg-config, strict static analysis, opaque handles in notes
6. **Production**: Full sanitizer suite (asan+ubsan+tsan)
7. **MSVC**: Windows-compatible warning flags (/W4, /permissive-)

## Validation Results

| Test | Command | Result |
|------|---------|--------|
| TypeCheck | `tsc --noEmit` | ✅ PASS |
| Build | `npm run build` | ✅ PASS |
| Unit Tests | `npm run test` | ✅ PASS (58/58) |
| Decision Engine Tests | `vitest run` | ✅ PASS (25/25 scenarios) |

## Test Coverage (25 scenarios)

| # | Scenario | Key Assertions |
|---|----------|---------------|
| 1 | Basic C CLI | C17, CMake, CMocka, pkg-config |
| 2 | Basic C++ CLI | C++20, CMake, Catch2, vcpkg |
| 3 | C embedded with no-heap | C11, Unity, vendor |
| 4 | C++ performance-critical | C++20, LTO notes |
| 5 | C++ ABI-stable library | pkg-config, ABI notes |
| 6 | C embedded (full constraints) | vendor, Unity, embedded notes |
| 7 | C++ game project | cpp-game-core template |
| 8 | C++ header-only library | cpp-header-only template, vcpkg |
| 9 | C minimal deps | vendor, Unity |
| 10 | C++ no exceptions | GoogleTest |
| 11 | C++ no RTTI (embedded) | RTTI disabled note |
| 12 | C explicit C11 preference | C11 respected |
| 13 | C++ explicit C++23 preference | C++23 respected with notes |
| 14 | C++ targeting wasm | Emscripten in CI matrix |
| 15 | Production safety level | asan+ubsan+tsan, Wconversion |
| 16 | Minimal safety level | none sanitizers, basic static |
| 17 | Windows targeting MSVC | /W4 flags, MSVC note |
| 18 | C single-threaded constraint | Build system correct |
| 19 | Multi-platform cross-compile | Cross-compile risk flagged |
| 20 | C++ with Conan preference | Conan as dep manager |
| 21 | C++ ABI stable + production | strict static, tsan |
| 22 | Default safety level (mvp) | asan+ubsan, c-safe/cpp-modern |
| 23 | C++ embedded + performance | C++20 bumped, performance notes |
| 24 | C++ C++26 preference | Falls back to C++23 |
| 25 | Full input with all params | Complete output valid |

## CLI Enhancements

### New Flags
```bash
cfk recommend --language cpp --project-type library --library-abi-stable --safety-level production --json
cfk recommend --language c --project-type embedded --embedded --constraints noDynamicAllocation --json
```

### Output Example (JSON mode)
```json
{
  "success": true,
  "language": "cpp",
  "projectType": "library",
  "platforms": ["linux", "macos", "windows"],
  "recommendation": {
    "language": { "standard": "C++20" },
    "buildSystem": { "type": "CMake", "version": "3.21+" },
    "dependencyManager": "pkg-config",
    "template": "cpp-library",
    "testing": { "framework": "Catch2" },
    "qualityGates": { ... },
    "decisionEngine": {
      "notes": ["ABI-stable library — using pkg-config..."],
      "risks": ["ABI-stable libraries should avoid inline functions..."],
      "staticAnalysisProfile": "strict",
      "sanitizerProfile": "asan+ubsan+tsan"
    }
  }
}
```

## Playbook Structure

Each playbook follows consistent structure:
1. **Context**: When to use this playbook
2. **Assumptions**: Preconditions
3. **Steps**: Numbered procedure
4. **Quality Gates**: Validation criteria
5. **CI Matrix**: Platform coverage
6. **Checklist**: Action items

## Integration Points

### MCP Server (`cfk_recommend_stack`)
The decision engine powers the `cfk_recommend_stack` tool with structured output including notes and risks for AI agents.

### CLI (`cfk recommend`)
Enhanced command exposes all decision engine parameters through CLI flags.

## Risks and Limitations

1. **Compiler Version Detection**: Decision engine assumes compiler support based on standard, doesn't query actual toolchain
2. **C++26 Fallback**: C++26 always falls back to C++23, may not be appropriate for all projects
3. **MSVC Detection**: Uses `compilerPreference` rather than detecting actual compiler in use
4. **ABI Note Generation**: Notes about ABI stability are generated but require manual adherence

## Next Steps

1. Add compiler version detection to validate C++23/C++26 support
2. Generate CMake toolchain files for cross-compilation scenarios
3. Add template variable injection (project name, author)
4. Create decision explanation API for human-readable rationale
5. Add playbook cross-references based on decision outcomes

## Conclusion

The decision engine provides a solid foundation for intelligent stack recommendations. The 25 test scenarios ensure the logic is correct across a wide range of inputs. The playbooks provide actionable guidance for AI agents performing common C/C++ development tasks.

**Status**: ✅ COMPLETE
**Tests**: 58/58 passing
**Build**: Successful