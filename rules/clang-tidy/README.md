# Clang-Tidy Rule Packs for CForge Kit

Static analysis configurations for C and C++ projects using clang-tidy.

## Files

| File | Language | Use Case |
|------|----------|----------|
| `c-safe.yml` | C | C projects requiring safety checks |
| `cpp-modern.yml` | C++ | Modern C++ with C++17/20 features (MVP default for C++) |
| `cpp-strict.yml` | C++ | Strict production C++ with maximum checks |
| `embedded-c.yml` | C | Embedded/C firmware with resource constraints |
| `library-api.yml` | Both | Library authors with stable API requirements |

## Profiles

### MVP Default Profile

**C++**: `cpp-modern.yml`
**C**: `c-safe.yml`

These profiles balance catching real bugs vs. noise. They:
- Enable modern language feature checks
- Catch common mistakes
- Avoid overly strict style checks

### Production Strict Profile

**C++**: `cpp-strict.yml`
**C**: `c-safe.yml` + manual review

Production profile adds:
- All MVP checks enabled
- Security-focused checks enabled
- Performance anti-patterns
- Manual review for edge cases

## Check Categories

| Category | c-safe | cpp-modern | cpp-strict | embedded-c |
|----------|--------|------------|-------------|-------------|
| Buffer overflow | ✓ | ✓ | ✓ | ✓ |
| Integer safety | ✓ | ✓ | ✓ | ✓ |
| Null pointer | ✓ | ✓ | ✓ | ✓ |
| Memory safety | ✓ | ✓ | ✓ | ✓ |
| Modern C++ | - | ✓ | ✓ | - |
| Concurrency | - | ✓ | ✓ | ✓ |
| Security | ✓ | ✓ | ✓ | - |
| Embedded constraints | - | - | - | ✓ |

## Agent Instructions

### When to Apply
- **CI gating**: Run on every PR/commit
- **Pre-review**: Catch issues before human review
- **New code**: Ensure new files pass checks
- **Refactoring**: Verify changes don't introduce issues

### How Strict to Be
- **MVP/dev**: Warnings allowed for `readability-*`, `modernize-use-trailing-return-type`
- **CI gating**: Fail on `clang-diagnostic-*`, `cppcoreguidelines-*`, `bugprone-*`
- **Library**: Also fail on `performance-*`

### What NOT to Auto-Fix

1. **Macro-related fixes**: `cppcoreguidelines-macro-usage` - macros may be intentional
2. **Include order**: `llvm-include-order` - may conflict with project conventions
3. **Magic numbers**: `cppcoreguidelines-avoid-magic-numbers` - some constants are intentional
4. **Raw pointer access**: `cppcoreguidelines-pro-type-reinterpret-cast` - may be necessary for FFIs
5. **Legacy code**: Don't auto-fix code that predates C++11 in legacy codebases

### When to Ask for Human Review

1. **Macro changes**: Any change involving preprocessor macros
2. **ABI changes**: Changes that affect symbol visibility or vtable layout
3. **Include reorganization**: Changes to include order affecting compilation
4. **Multiple warnings**: Fixing one warning reveals hidden warnings
5. **Style overrides**: Project has documented style exceptions

## Usage

```bash
# Run with default MVP checks (cpp-modern for C++)
clang-tidy -checks='-*,cppcoreguidelines-*,modernize-*,readability-*,performance-*,bugprone-*' src/*.cpp

# Run C checks
clang-tidy -checks='-*,c-core-*,clang-diagnostic-*' src/*.c

# Fix available warnings (careful!)
clang-tidy -fix -checks='-*,readability-*,modernize-*' src/*.cpp

# Generate compile_commands.json for accurate analysis
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
clang-tidy -p build src/*.cpp
```

## Configuration

To use a config file, place `.clang-tidy` in project root:

```yaml
Checks: '-*,cppcoreguidelines-*,modernize-*,readability-*,performance-*,bugprone-*'
WarningsAsErrors: ''
HeaderFilterRegex: '.*\\.(h|hpp)$'
FormatStyle: file
CheckOptions:
  - key: readability-identifier-naming.ClassCase
    value: CamelCase
  - key: modernize-use-nullptr.NullptrKeyword
    value: 'nullptr'
```

## Integrating with CI

```yaml
# GitHub Actions example
- name: Run clang-tidy
  run: |
    cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    cmake --build build
    find src -name "*.cpp" | xargs clang-tidy -p build
```

## Customization

Override checks in `.clang-tidy`:

```yaml
Checks: >
  - *,
  - cppcoreguidelines-avoid-magic-numbers,
  - readability-magic-numbers
  - -cppcoreguidelines-pro-type-reinterpret-cast
  - -cppcoreguidelines-macro-usage
```