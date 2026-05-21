# Playbook: New C++ Library

## Context
Creating a new C++ library project with potential ABI stability requirements.

## Assumptions
- Library may be distributed as a binary package
- Modern C++ with good compiler support
- May expose C API for broader compatibility

## Steps

### 1. Initialize Project Structure
```
mkdir mycpplib && cd mycpplib
git init
```

### 2. Choose Stack
Use `cfk recommend --language cpp --project-type library`:
- Standard: C++20 (stable, widely supported)
- Build: CMake 3.21+
- Deps: vcpkg or Conan for dependency management
- Tests: Catch2 or GoogleTest
- Static analysis: clang-tidy (cpp-modern → cpp-strict for production)

### 3. Library ABI Strategy

#### Option A: Header-Only
- Simpler distribution
- Larger build times for consumers
- Use `inline` for functions that must be in headers

#### Option B: Compiled + Header
- Binary distribution possible
- Must be careful with ABI
- Use Pimpl pattern for stable interfaces

### 4. CMakeLists.txt (Compiled Library)
```cmake
cmake_minimum_required(VERSION 3.21)
project(mycpplib LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Symbol visibility - hidden by default
set(CMAKE_SYMBOL_VISIBILITY_INLINES_HIDDEN 1)

# Compiler warnings - strict
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Werror)
endif()

add_library(mycpplib STATIC src/lib.cpp)
target_include_directories(mycpplib PUBLIC include)
target_sources(mycpplib PUBLIC FILE_SET headers TYPE HEADERS)

enable_testing()
```

### 5. Directory Layout
```
mycpplib/
├── CMakeLists.txt
├── CMakePresets.json
├── src/
│   └── lib.cpp
├── include/
│   └── mycpplib/
│       ├── api.hpp        # Public API
│       └── detail/
│           └── impl.hpp   # Private implementation
├── tests/
│   └── test_lib.cpp
└── examples/
    └── simple.cpp
```

### 6. Public API Design
```cpp
// include/mycpplib/api.hpp
#pragma once
#include <memory>
#include <string>
#include <optional>

namespace mycpplib {

// Forward declarations - no STL in public ABI
struct Context;
using ContextHandle = std::unique_ptr<Context>;

// Factory function - no STL types across ABI boundary
ContextHandle createContext();
void destroyContext(ContextHandle& ctx);

// API with opaque types
int processData(ContextHandle& ctx, const void* data, size_t len);

// Error handling via optional
std::optional<std::string> getLastError(ContextHandle& ctx);

} // namespace mycpplib
```

### 7. Implementation with Pimpl
```cpp
// src/lib.cpp
#include "mycpplib/api.hpp"
#include <memory>

struct Context {
    std::string internal_state;
    // ... implementation details hidden here
};

ContextHandle createContext() {
    return std::make_unique<Context>();
}

void destroyContext(ContextHandle& ctx) {
    ctx.reset();
}
```

### 8. Testing
```cpp
#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>
#include "mycpplib/api.hpp"

TEST_CASE("Context lifecycle") {
    auto ctx = createContext();
    REQUIRE(ctx != nullptr);
    destroyContext(ctx);
}
```

## ABI Stability Checklist
- [ ] No std::string, std::vector in public API (use opaque handles)
- [ ] Virtual destructors on polymorphic types
- [ ] Symbol visibility hidden by default
- [ ] Version macros for API compatibility
- [ ] No inline functions in public headers

## CI Matrix
- Linux (GCC 13+, Clang 16+)
- macOS (Apple Clang)
- Windows (MSVC 2022)
- C++20 and C++23 builds where supported