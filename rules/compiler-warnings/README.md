# Compiler Warning Rule Packs for CForge Kit

Compiler-specific and cross-platform warning configurations for C and C++ projects.

## Files

| File | Compiler | Use Case |
|------|----------|----------|
| `gcc.md` | GCC | GCC/Clang on Linux |
| `clang.md` | Clang | Clang on macOS/Linux |
| `msvc.md` | MSVC | Visual Studio on Windows |
| `cross-platform-warning-map.md` | All | Map warnings across compilers |

## MVP Default Profile

**Configuration**: `-Wall -Wextra -Wpedantic -Werror`

This catches most common issues:
- Unused variables
- Missing prototypes
- Portability issues
- Deprecated functions

## Production Strict Profile

**Configuration**: All MVP checks + `-Weverything -Wno-documentation` (Clang) or `-Wall -Wextra -Wpedantic -Wconversion -Werror` (GCC)

Adds:
- Conversion warnings
- Strict mode
- All warnings as errors

## Agent Instructions

### When to Apply
- **All builds**: Warnings should always be enabled
- **CI gating**: `-Werror` to treat warnings as errors
- **Migration**: Relax specific warnings for legacy code

### How Strict to Be
- **Dev**: `-Wall -Wextra` without `-Werror`
- **CI gating**: Add `-Werror`
- **Library**: Add `-Wpedantic` for POSIX compliance

### What NOT to Auto-Fix
1. **Third-party code**: Don't modify warnings in vendored code
2. **Generated code**: Don't enforce warnings on generated sources
3. **System headers**: `-Wsystem-headers` can cause noise
4. **Legacy code**: Some warnings may require extensive refactoring

### When to Ask for Human Review
1. **Conversion warnings**: May indicate semantic changes
2. **Deprecated warnings**: May break API compatibility
3. **Portability warnings**: May affect cross-platform builds

## Cross-Platform Approach

```cmake
# cross-platform warning flags
if(MSVC)
    add_compile_options(/W4 /permissive- /Werror)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()
```

See `cross-platform-warning-map.md` for warning equivalences.