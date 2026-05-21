# Sanitizer Rule Packs for CForge Kit

Runtime detection of memory safety issues, undefined behavior, and concurrency bugs.

## Files

| File | Purpose |
|------|---------|
| `asan.md` | AddressSanitizer - memory access errors |
| `ubsan.md` | UndefinedBehaviorSanitizer - undefined behavior |
| `tsan.md` | ThreadSanitizer - data races |
| `lsan.md` | LeakSanitizer - memory leaks |
| `sanitizer-cmake-presets.md` | CMake presets for sanitizer builds |

## MVP Default Profile

**Configuration**: ASan + UBSan in Debug builds

ASan and UBSan are safe to enable together and catch the most common bugs:
- Buffer overflows
- Use-after-free
- Double-free
- Undefined behavior (signed integer overflow, null dereference, etc.)

## Production Strict Profile

**Configuration**: ASan + UBSan + TSan in CI

Full sanitizer suite in CI pipeline:
- ASan for memory safety
- UBSan for undefined behavior
- TSan for concurrency
- LSan for leak detection (in test runs)

## Agent Instructions

### When to Apply
- **Debug builds**: Always enable ASan + UBSan
- **CI pipeline**: Enable full suite on PR/commit
- **Bug investigation**: Enable specific sanitizer to isolate issue
- **Security audits**: ASan + UBSan is mandatory

### How Strict to Be
- **Dev**: ASan + UBSan with continue-on-error
- **CI gating**: ASan + UBSan + TSan as blocking failures
- **Production**: Sanitizers NOT enabled in production (performance overhead)

### What NOT to Auto-Fix
1. **Known issues**: If the issue is already tracked, don't silence the warning
2. **Third-party code**: Suppress only in vendored code, not project code
3. **Performance tests**: Don't run sanitized builds for benchmarks
4. **Memory patterns**: Sometimes " leaks" are intentional caches

### When to Ask for Human Review
1. **Heap-buffer-overflow**: Always investigate, can be serious
2. **Use-after-free**: Serious security issue
3. **ThreadSanitizer warnings**: Complex concurrency issues
4. **SEGV violations**: System-level crashes

## Sanitizer Comparison

| Sanitizer | Detects | Overhead | C/C++ |
|-----------|---------|----------|-------|
| ASan | Memory access errors | ~2x | Both |
| UBSan | Undefined behavior | ~2x | Both |
| TSan | Data races | ~5-10x | Both |
| LSan | Memory leaks | ~2x | Both |
| MSan | Uninitialized memory | ~3x | C only |
| DFSan | Data flow | ~2x | Both |

## CMake Integration

```cmake
# Enable sanitizers in Debug builds
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    option(ENABLE_ASAN "Enable AddressSanitizer" ON)
    option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" ON)

    if(ENABLE_ASAN)
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=address)
    endif()

    if(ENABLE_UBSAN)
        add_compile_options(-fsanitize=undefined -fno-omit-frame-pointer -g)
        add_link_options(-fsanitize=undefined)
    endif()
endif()
```

See `sanitizer-cmake-presets.md` for ready-to-use presets.