# mylib - ABI-Stable C Library Template

A production-ready C library template demonstrating ABI stability, symbol visibility control, opaque handles, and cross-platform DLL support.

## Features

- **ABI Stability**: Opaque handle types hide implementation, ensuring ABI compatibility across versions
- **Symbol Visibility Control**: Hidden symbols by default, only public API is exported
- **Cross-Platform DLL Support**: Windows DLL export/import macros
- **Version Information**: Semantic versioning with compile-time constants
- **C17 Standard**: Modern C with optional C23 experimental support
- **Sanitizers**: ASAN and UBSAN support for development
- **Catch2 Testing**: Modern C testing framework

## Architecture

### Opaque Handle Pattern

Library users see only an opaque pointer type (`mylib_context`), while the actual structure is defined in the implementation file:

```c
// User code sees only this (in include/mylib/mylib.h):
typedef struct mylib_context_t *mylib_context;

// Implementation (in src/mylib_handle.c) defines the actual structure:
typedef struct mylib_context_t {
    uint32_t magic;
    mylib_error last_error;
    int some_state;
} mylib_context_t;
```

This ensures:
1. **Binary compatibility**: Users cannot depend on internal structure layout
2. **Encapsulation**: Internal state is protected from external access
3. **Version stability**: Internal changes don't break user code

### Symbol Visibility

All symbols are hidden by default (`-fvisibility=hidden`). Only explicitly marked symbols (`MYLIB_API`) are exported:

```c
// In include/mylib/mylib.h
MYLIB_API mylib_error mylib_context_create(mylib_context *ctx);

// Internal functions (in src/mylib.c) are NOT exported:
static int _mylib_context_is_valid(mylib_context ctx);
```

### DLL Export Pattern (Windows)

The `MYLIB_API` macro handles cross-platform DLL export/import:

```c
// Building the DLL: MYLIB_API = __declspec(dllexport)
// Using the DLL:    MYLIB_API = __declspec(dllimport)
// Non-Windows:      MYLIB_API = (visibility default)
```

## Building

### Using CMake Presets

```bash
# Debug build (static + shared)
cmake --preset debug
cmake --build --preset debug

# Release build
cmake --preset release
cmake --build --preset release

# Address Sanitizer
cmake --preset asan
cmake --build --preset asan

# clang-tidy analysis
cmake --preset clang-tidy
cmake --build --preset clang-tidy
```

### Using Shell Scripts

```bash
# Build
./scripts/build.sh

# Test
./scripts/test.sh
```

### Manual Build

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .
```

## Installation

```bash
# Install to system (default: /usr/local)
cmake --install build/debug

# Install to custom prefix
cmake --install build/debug --prefix /opt/mylib
```

## Library Design Notes

### Memory Ownership Model

| Function | Ownership Transfer |
|----------|-------------------|
| `mylib_context_create()` | Returns new context; caller must call `mylib_context_destroy()` |
| `mylib_context_destroy()` | Releases context and all its resources |
| `mylib_process()` | No ownership transfer; caller owns input/output buffers |

### Error Handling

All functions return `mylib_error` enum. Error messages can be retrieved with `mylib_error_string()`:

```c
mylib_context ctx;
mylib_error err = mylib_context_create(&ctx);
if (err != MYLIB_ERROR_NONE) {
    fprintf(stderr, "Failed to create context: %s\n", mylib_error_string(err));
    return;
}
```

### Thread Safety

This template is **not thread-safe**. If you need thread safety:
1. Add mutex protection to context operations
2. Use thread-local storage for global state
3. Document thread safety guarantees in your API

## Project Structure

```
mylib/
├── CMakeLists.txt
├── CMakePresets.json
├── include/
│   └── mylib/
│       ├── mylib.h      # Public API
│       └── export.h     # DLL export macros
├── src/
│   ├── mylib.c          # Core implementation
│   └── mylib_handle.c   # Handle lifecycle
├── tests/
│   └── test_mylib.c     # Catch2 tests
├── scripts/
│   ├── build.sh / build.ps1
│   └── test.sh / test.ps1
├── .clang-format
├── .clang-tidy
└── .gitignore
```

## Versioning

The library uses semantic versioning (MAJOR.MINOR.PATCH):
- **MAJOR**: Breaking API changes
- **MINOR**: New features, ABI compatible
- **PATCH**: Bug fixes, ABI compatible

Current version: **1.0.0**

## API Reference

### Context Management

```c
mylib_error mylib_init(void);
void mylib_shutdown(void);
mylib_error mylib_context_create(mylib_context *ctx);
void mylib_context_destroy(mylib_context ctx);
```

### Data Processing

```c
mylib_error mylib_process(
    mylib_context ctx,
    const uint8_t *input,
    size_t input_len,
    uint8_t *output,
    size_t output_len,
    size_t *actual_output_len
);
```

### Error Handling

```c
mylib_error mylib_get_error(mylib_context ctx);
const char *mylib_error_string(mylib_error error);
```

### Version Information

```c
uint32_t mylib_get_version_major(void);
uint32_t mylib_get_version_minor(void);
uint32_t mylib_get_version_patch(void);
const char *mylib_get_version_string(void);
```

## Extending the Library

### Adding New Functions

1. Add function declaration to `include/mylib/mylib.h`
2. Add function implementation to `src/mylib.c`
3. Add tests to `tests/test_mylib.c`
4. Use `MYLIB_API` macro for public functions
5. Use `static` for internal helper functions

### Adding New Types

1. Add enum typedefs to `include/mylib/mylib.h`
2. Add struct definitions to `src/mylib_handle.c` (if opaque) or header (if public)
3. Update tests

## Dependencies

- CMake 3.21+
- C compiler (GCC, Clang, MSVC)
- Catch2 (fetched automatically during CMake configure)
- Optional: clang-tidy, clang-format