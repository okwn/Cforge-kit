# Rule Packs and Quality Gates Architecture

**Status:** Accepted
**Date:** 2026-05-21
**Phase:** 5

## Context

CForge Kit needs a comprehensive system for enforcing code quality and security standards across C and C++ projects. This document defines the rule pack architecture and quality gate integration.

## Decision

### Rule Pack Structure

```
rules/
├── clang-format/       # Code formatting rules
│   ├── google-ish.yaml
│   ├── llvm-ish.yaml   # MVP default
│   ├── microsoft-ish.yaml
│   ├── compact-library.yaml
│   └── README.md
├── clang-tidy/         # Static analysis
│   ├── c-safe.yml      # MVP default for C
│   ├── cpp-modern.yml  # MVP default for C++
│   ├── cpp-strict.yml  # Production strict
│   ├── embedded-c.yml
│   ├── library-api.yml
│   └── README.md
├── cppcheck/           # Additional static analysis
│   ├── cppcheck-default.md
│   ├── cppcheck-strict.md
│   └── README.md
├── include-what-you-use/
│   ├── iwyu-guide.md
│   ├── mappings.example.imp
│   └── README.md
├── sanitizers/
│   ├── asan.md
│   ├── ubsan.md
│   ├── tsan.md
│   ├── lsan.md
│   ├── sanitizer-cmake-presets.md
│   └── README.md
├── compiler-warnings/
│   ├── gcc.md
│   ├── clang.md
│   ├── msvc.md
│   ├── cross-platform-warning-map.md
│   └── README.md
├── secure-c/
│   ├── buffer-safety.md
│   ├── integer-safety.md
│   ├── ownership-contracts.md
│   ├── file-io.md
│   ├── network-io.md
│   └── README.md
└── secure-cpp/
    ├── lifetime.md
    ├── exceptions.md
    ├── concurrency.md
    ├── abi-boundaries.md
    ├── dependency-risk.md
    └── README.md
```

### Quality Gate Profiles

#### MVP (Minimum Viable Product)

```yaml
clang-format: llvm-ish
clang-tidy: cpp-modern (C++) or c-safe (C)
sanitizers: ASan + UBSan in debug builds
compiler-warnings: -Wall -Wextra -Wpedantic -Werror
```

**Use case:** Development, CI on merge, quick feedback

#### Production Strict

```yaml
clang-format: llvm-ish (strict CI mode)
clang-tidy: cpp-strict + security checks
sanitizers: ASan + UBSan + TSan in CI
compiler-warnings: -Wall -Wextra -Wpedantic -Wconversion -Werror
security: Manual review for critical paths
```

**Use case:** Production releases, security-sensitive code, libraries

## Agent Instructions

### When to Apply Rules

| Context | Profile | Actions |
|---------|---------|---------|
| New project setup | MVP | Apply default formatting + clang-tidy config |
| Pre-commit hook | MVP | Run clang-format, clang-tidy (fast checks) |
| CI on PR | MVP | Full clang-tidy + sanitizers |
| Pre-release | Production | Full analysis + manual review |
| Security-sensitive | Production | + Dependency audit + security doc review |

### How Strict to Be

- **Formatting:** Always auto-fix, never block on style warnings
- **Clang-tidy:** MVP uses `warningsAsErrors` for critical checks only
- **Production:** All MVP + manual review for concurrency/security/ABI
- **Library:** Additional library-api checks for API stability

### What NOT to Auto-Fix

1. Macro-related changes (may be intentional)
2. Include order (project-specific conventions)
3. Magic numbers (may be intentional)
4. Third-party code (use suppressions)
5. Large refactorings without human review

## MCP Integration

### cfk_recommend_stack

When recommending stack, include relevant rule packs:

```typescript
{
  language: { standard: 'C17' },
  buildSystem: { type: 'CMake', presets: ['debug', 'release', 'asan', 'ubsan'] },
  staticAnalysis: ['clang-tidy', 'cppcheck'],
  qualityGates: {
    mvp: {
      clangFormat: 'llvm-ish',
      clangTidy: 'c-safe',  // or cpp-modern for C++
      sanitizers: ['asan', 'ubsan'],
      compilerWarnings: '-Wall -Wextra -Wpedantic -Werror'
    }
  }
}
```

### cfk_static_analysis_plan

Generate commands based on rule packs:

```typescript
{
  'clang-tidy': {
    config: 'rules/clang-tidy/cpp-modern.yml',
    commands: [
      'clang-tidy -p build src/*.cpp',
      'find src -name "*.cpp" | xargs clang-tidy -checks="cppcoreguidelines-*,modernize-*"'
    ]
  },
  'sanitizers': {
    AddressSanitizer: { preset: 'debug-asan' },
    UndefinedBehaviorSanitizer: { preset: 'debug-ubsan' },
    ThreadSanitizer: { preset: 'debug-tsan' }
  }
}
```

### cfk_security_review_plan

Reference secure-c and secure-cpp rules:

```typescript
{
  language: 'c',
  checklist: {
    bufferOverflow: rules['secure-c/buffer-safety.md'],
    integerOverflow: rules['secure-c/integer-safety.md'],
    ownership: rules['secure-c/ownership-contracts.md'],
    fileIO: rules['secure-c/file-io.md'],
    networkIO: rules['secure-c/network-io.md']
  }
}
```

## Validation Pipeline

### Phase 1: Format Check
```bash
clang-format --dry-run -Werror src/*.cpp
```

### Phase 2: Static Analysis
```bash
clang-tidy -p build src/*.cpp
cppcheck --enable=all --std=c17 src/
```

### Phase 3: Sanitizers (Debug)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON
ctest --preset debug-asan
```

### Phase 4: Security Review
- Automated: clang-tidy security checks
- Manual: Threat modeling for critical paths

### Phase 5: Production Release
```bash
clang-tidy -p build -checks='cppcoreguidelines-*,bugprone-*,cert-*' src/*
cppcheck --enable=all --std=c17 --inconclusive src/
# Manual review for concurrency/security/ABI
```

## Consequences

### Positive
- Consistent code quality across projects
- Clear profiles for different contexts (MVP vs Production)
- Security rules integrated into development workflow
- Agent instructions guide correct tool usage

### Negative
- More configuration files in projects
- Some false positives require suppressions
- Multiple sanitizer modes may confuse new users

### Risks
- Rule packs may need updates as tools evolve
- Profile recommendations may not fit all project types
- Over-strict rules could discourage adoption

## References

- [clang-format documentation](https://clang.llvm.org/docs/ClangFormat.html)
- [clang-tidy documentation](https://clang.llvm.org/extra/clang-tidy/)
- [cppcheck manual](https://cppcheck.sourceforge.io/manual.pdf)
- [IWYU documentation](https://include-what-you-use.org/)
- [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html)
- [CERT C++ Secure Coding](https://wiki.sei.cmu.edu/confluence/display/cplusplus)
- [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/)