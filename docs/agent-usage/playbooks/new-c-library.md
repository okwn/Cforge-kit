# Playbook: New C Library

## Context
Creating a new C library project with stable ABI requirements.

## Assumptions
- Library will be distributed as a system package or dependency
- ABI stability is critical (opaque handles, no exposure of implementation details)
- Target: Linux, macOS, Windows
- May be used from C++ projects

## Steps

### 1. Initialize Project Structure
```
mkdir mylib && cd mylib
git init
```

### 2. Choose Stack
Use `cfk recommend --language c --project-type library --library-abi-stable`:
- Standard: C17 (C11 if no-dynamic-allocation needed)
- Build: CMake 3.21+
- Deps: pkg-config (minimal, avoid heavy deps)
- Tests: Unity (minimal) or CMocka
- Static analysis: clang-tidy (c-safe)

### 3. ABI Design Principles
- Use opaque handles (typedef struct opaque* Handle)
- Never expose struct definitions in public headers
- Pimpl idiom for implementation details
- No function pointers crossing ABI boundary unless versioned
- Symbol visibility: hidden by default, export only public API

### 4. CMakeLists.txt
```cmake
cmake_minimum_required(VERSION 3.21)
project(mylib LANGUAGES C VERSION 1.0.0)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Symbol visibility
set(CMAKE_SYMBOL_VISIBILITY_INLINES_HIDDEN 1)

# Compiler warnings
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)
endif()

add_library(mylib STATIC src/mylib.c)
target_include_directories(mylib PUBLIC include)
target_sources(mylib PUBLIC FILE_SET headers TYPE HEADERS)

enable_testing()
```

### 5. Directory Layout
```
mylib/
├── CMakeLists.txt
├── src/
│   └── mylib.c
├── include/
│   └── mylib.h          # Public API (opaque handles only)
├── src-private/
│   └── mylib_impl.c    # Implementation details
├── tests/
│   └── test_mylib.c
└── cmake/
    └── mylibConfig.cmake.in  # CMake package config
```

### 6. Public Header (mylib.h)
```c
#ifndef MYLIB_H
#define MYLIB_H

#include <stddef.h>

// Opaque handle - implementation hidden
typedef struct mylib_ctx* mylib_ctx_t;

// Context lifecycle
mylib_ctx_t mylib_init(void);
void mylib_free(mylib_ctx_t ctx);

// API functions - no struct sizes exposed
int mylib_process(mylib_ctx_t ctx, const void* data, size_t len);

#endif // MYLIB_H
```

### 7. Private Implementation (mylib_impl.c)
```c
#include "mylib_impl.h"
#include <stdlib.h>

struct mylib_ctx {
    void* internal;
    size_t capacity;
};

mylib_ctx_t mylib_init(void) {
    return calloc(1, sizeof(struct mylib_ctx));
}

void mylib_free(mylib_ctx_t ctx) {
    free(ctx->internal);
    free(ctx);
}
```

### 8. Quality Gates

| Gate | Command | Threshold |
|------|---------|-----------|
| ABI | nm -g libmylib.a | No unexpected globals |
| Warnings | `-Wconversion` | 0 warnings |
| Tests | CTest | 100% pass |
| API | cppcheck --std=c17 | 0 issues |

### 9. CMake Package Config (mylibConfig.cmake.in)
```cmake
@PACKAGE_INIT@
include("${CMAKE_CURRENT_LIST_DIR}/mylibTargets.cmake")
check_required_components(mylib)
```

### 10. Install and Distribute
```bash
cmake --install build/release
# Creates:
#   lib/libmylib.a
#   include/mylib.h
#   cmake/mylibConfig.cmake
```

## CI Matrix
- Linux (GCC, Clang)
- macOS (Clang)
- Windows (MinGW-w64)
- Valgrind for memory leak detection

## ABI Checklist
- [ ] No struct definitions in public headers
- [ ] All heap allocation hidden inside implementation
- [ ] Symbol visibility controlled
- [ ] Version macro for API compatibility
- [ ] No exposing sizeof() to consumers