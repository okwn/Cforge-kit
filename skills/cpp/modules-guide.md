# C++ Modules Guide

## Purpose

Guide the use of C++ modules (C++20). Modules are an **experimental feature** requiring careful compiler support validation.

---

## Modules Status: EXPERIMENTAL

### Critical Warning

```
┌─────────────────────────────────────────────────────────────┐
│  ⚠️  C++ MODULES ARE EXPERIMENTAL                            │
│                                                             │
│  - Module support varies significantly between compilers   │
│  - Not all standard library headers are modularized        │
│  - Build system support is incomplete (CMake 3.28+ has    │
│    experimental support)                                    │
│  - Not recommended for production or public library headers │
│                                                             │
│  Modules require EXPLICIT compiler support validation        │
│  before use in any project.                                │
└─────────────────────────────────────────────────────────────┘
```

---

## When to Use Modules

### Appropriate Use Cases

Use modules only when ALL of these conditions are met:

1. **Explicit user request** for module support
2. **Large project** with slow compile times (100+ translation units)
3. **Validated compiler support** (GCC 15+, Clang 16+, MSVC 2022 17.8+)
4. **Homogeneous build environment** (all build machines have same compiler)
5. **No public library distribution** (modules don't mix well with headers)

### Compile Time Benchmarks

```
Typical compile time improvements with modules:
- 30-50% faster incremental builds
- 10-20% faster full builds (after BMZ compilation)
- First compile of a TU importing std modules: SLOWER
- Subsequent imports: FASTER (due to precompiled BMI)

BMZ (BMI Zero) impact: First import of any module is expensive.
```

### Example: Valid Module Use Case

```cpp
// math core.ixx — C++20 module interface
module;  // Global module fragment

#include <cmath>  // Still needed for C++20 headers

export module math.core;

export namespace math {
    constexpr double PI = 3.141592653589793;

    double sin(double x) { return std::sin(x); }
    double cos(double x) { return std::cos(x); }

    template<typename T>
    T square(T x) { return x * x; }
}
```

```cpp
// user.ixx — Module interface
export module user;

import math.core;

export void compute() {
    auto result = math::sin(math::PI / 4);
}
```

---

## When NOT to Use Modules

### Public Library Headers

```
NEVER use modules in public library headers unless:
- The library is private/internal to one project
- ABI stability is not required
- All consumers can use the same compiler version

Modules create ABI coupling between compiler versions.
```

### Mixed Build Environments

```cpp
// BAD: Modules in a library consumed by different compilers
export module mylib.core;  // Consumer might not have module support

// GOOD: Traditional header for public libraries
// mylib/core.hpp — works everywhere
#pragma once
namespace mylib {
    inline constexpr double PI = 3.141592653589793;
    double sin(double x);
}
```

### Header Units as Transition Path

Header units are a middle ground: headers compiled to BMI (Binary Module Interface) for faster parsing, but still distributed as source.

```bash
# Compile header to header unit (BMZ)
g++ -std=c++20 -x c++-header -fsyntax-only core.hpp
g++ -std=c++20 -x c++-system-header <iostream>

# Import as header unit (faster than raw header, more portable than module)
import <iostream>;
import "core.hpp";
```

---

## Module Support Detection

### Feature Test Macro

```cpp
// Module support detection
#if __cpp_modules >= 202400L
    #define HAVE_CPP_MODULES 1
#else
    #define HAVE_CPP_MODULES 0
#endif

// Compiler version checks
#if defined(__clang__)
    #if __clang_major__ >= 16
        #define CLANG_HAS_MODULES 1
    #endif
#elif defined(__GNUC__)
    #if __GNUC__ >= 15
        #define GCC_HAS_MODULES 1
    #endif
#elif defined(_MSC_VER)
    #if _MSC_VER >= 1938  // MSVC 2022 17.8+
        #define MSVC_HAS_MODULES 1
    #endif
#endif

#ifndef HAVE_CPP_MODULES
    #error "C++ modules not supported — requires GCC 15+, Clang 16+, or MSVC 2022 17.8+"
#endif
```

### Build System Support

```cmake
# CMake 3.28+ has experimental module support
cmake_minimum_required(VERSION 3.28)

project(myproject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable experimental module support
cmake_policy(SET CMP0144 NEW)  # Dependency management

# Module-specific flags
if(CMAKE_CXX_COMPILER_ID IN_LIST "Clang")
    target_compile_options(myproject PRIVATE -fmodules)
endif()
```

---

## Partition Modules Patterns

### Module Partitions

Partitions allow breaking a large module into smaller pieces while maintaining a single module name.

```cpp
// math.constants.ixx — Module partition (internal)
module;  // Global module fragment

export module math.constants;
export namespace math {
    inline constexpr double PI = 3.141592653589793;
    inline constexpr double E = 2.718281828459045;
}

// math.core.ixx — Module partition (implementation)
module math.core;
import :constants;  // Import partition

export namespace math {
    double sin(double x) { return std::sin(x); }
}

// math.ixx — Primary module interface (umbrella)
export module math;
export import :constants;  // Re-export partitions
export import :core;

export namespace math {
    using namespace math;
}
```

### Module Naming Conventions

```
Module naming hierarchy:
  project.name          — Top-level module
  project.name.part      — Module partition
  project.name.sub       — Submodule (conceptually part of parent)

Standard library modules (when available):
  std                   — The std module (C++23 experimental)
  std.ioformat          — Formatting facilities
  std.memory            — Smart pointers, allocators
  std.coroutine         — Coroutines (C++20)

Note: std module is partially available in GCC 15+ and Clang 16+
as experimental. Most std headers still require #include.
```

---

## Header Units as Migration Path

### What Are Header Units

Header units are headers that have been compiled to a binary format (BMI) for faster parsing.

```bash
# GCC: Compile header to header unit
g++ -std=c++20 -x c++-header -fmodule-header=magic墙角 <algorithm>
g++ -std=c++20 -x c++-header -fmodule-header=magic墙角 <vector>

# Clang: Use prebuilt module maps (experimental)
clang++ -std=c++20 -fprebuilt-module-path=./modules -c user.cpp
```

### CMake Header Units Support

```cmake
# CMake experimental header units support (3.28+)
cmake_policy(SET CMAKE_POLICY_VERSION_MINIMUM 3.28)

add_library(myproject)

# Enable header units (experimental)
target_enable_header_units(myproject)

# Traditional includes still work alongside header units
target_sources(myproject PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}/myproject.h.gcmap  # Generated
    src/main.cpp
)
```

---

## Modules Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              MODULES ADOPTION CHECKLIST                     │
├─────────────────────────────────────────────────────────────┤
│ Preconditions:                                              │
│ □ Compiler support validated (__cpp_modules >= 202400)     │
│ □ Build system supports modules (CMake 3.28+)              │
│ □ All build machines have same compiler version           │
│ □ User explicitly requested modules                       │
│                                                             │
│ When to Use:                                               │
│ □ Large project with 100+ translation units               │
│ □ Slow compile times affecting productivity                │
│ □ Private library (no public distribution)                 │
│ □ Homogeneous compiler toolchain                           │
│                                                             │
│ When NOT to Use:                                           │
│ □ Public library headers                                   │
│ □ Mixed compiler environments                              │
│ □ ABI compatibility required                               │
│ □ Simple/small projects                                    │
│                                                             │
│ Implementation:                                            │
│ □ Partition modules for large modules                      │
│ □ Header units as intermediate migration path              │
│ □ Keep .ixx files alongside traditional .hpp               │
│ □ Test with multiple compilers                             │
│                                                             │
│ Migration Strategy:                                        │
│ □ Start with header units (lower risk)                    │
│ □ Convert internal libraries to modules first             │
│ □ Keep public API as headers                               │
│ □ Have fallback headers for non-module consumers           │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Add module support"
```
Add C++20 module support to my math library:
- Create a module interface (math.ixx) exporting the public API
- Create a module partition for implementation details
- Add CMake support for building the module
- Ensure backwards compatibility with header-only usage
- Validate compiler support with #if checks
```

### "Migrate to header units"
```
Migrate the heavy template headers in my project to header units:
- Identify the heaviest include dependencies
- Compile them to header units with supported compiler
- Update CMake to use header units
- Ensure traditional includes still work for non-module consumers
```

### "Compare modules vs headers"
```
Compare modules vs headers for my project:
- Estimate compile time improvement
- Assess build system readiness
- Recommend whether to use modules, header units, or stay with headers
- Provide migration path if modules recommended
```
