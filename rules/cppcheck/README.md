# Cppcheck Rule Packs for CForge Kit

Static analysis configurations for C and C++ projects using cppcheck.

## Files

| File | Use Case |
|------|----------|
| `cppcheck-default.md` | Default checks for general C/C++ projects |
| `cppcheck-strict.md` | Strict checks for production/high-safety projects |

## Profiles

### MVP Default Profile

**C/C++**: `cppcheck-default.md`

Default checks catch the most common bugs with minimal noise:
- Memory leaks
- Buffer overruns
- Invalid usage of STL containers
- Uninitialized variables

### Production Strict Profile

**C/C++**: `cppcheck-strict.md`

Strict profile adds:
- All default checks
- Style warnings
- Unused functions
- Missing returns

## Agent Instructions

### When to Apply
- **CI gating**: Run on every PR/commit
- **Pre-review**: Catch issues before human review
- **Security audits**: Enable all checks for vulnerability detection
- **Legacy code review**: Find hidden bugs

### How Strict to Be
- **MVP/dev**: Use `--enable=warning,portability,performance` to reduce noise
- **CI gating**: Use `--enable=all` with appropriate suppressions
- **Security review**: Enable `--enable=all --std=POSIX` for maximum coverage

### What NOT to Auto-Fix
1. **Platform-specific**: `--platform=unix64` may produce false positives on Windows
2. **Third-party code**: `--suppress=missingInclude` for external code
3. **Unused functions**: May be intentionally kept for future use
4. **oldStylePointer**: C++ code using `TYPE* name` is valid
5. **PassedByValue**: May be intentional for small types

### When to Ask for Human Review
1. **Complex macros**: cppcheck may misunderstand macro expansion
2. **Thread safety**: Static analysis can't fully verify thread safety
3. **Platform-specific code**: `--platform` mismatches
4. **Performance suggestions**: Not all performance suggestions apply

## Usage

```bash
# Default check
cppcheck --enable=all --std=c17 --verbose src/

# CI mode (quiet)
cppcheck --enable=all --std=c17 --quiet src/

# With suppressions
cppcheck --enable=all --std=c17 --suppressions.txt=suppressions.cfg src/

# HTML report
cppcheck --enable=all --std=c17 --html --output-file=report.html src/

# Generate suppressions from current codebase
cppcheck --enable=all --std=c17 --suppressalls 2>&1 | grep "Suppressions:" -A 100
```

## Suppression File Format

```cfg
# cppcheck.suppressions
# Suppress warnings in specific files
unusedFunction:src/legacy/*.c
missingInclude:*/external/*

# Suppress specific warning types
duplicateBreak
uninitVar

# Suppress all warnings in a function
function:process_buffer
```

## Configuration

Create `cppcheck.cfg`:

```xml
<?xml version="1.0"?>
<project version="1">
  </cppcheck>
    <dir>src/</dir>
    <enable>all</enable>
    <std>c17</std>
    <platform>unix64</platform>
    <suppressions>suppressions.cfg</suppressions>
  </cppcheck>
</project>
```