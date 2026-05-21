# CMake Best Practices

## Overview

This document defines the CMake coding and configuration standards for cforge-kit projects. Following these practices ensures portable, maintainable, and fast builds.

## Modern CMake Principles

### Target-Based Configuration

All configuration must be target-based. Never modify global state.

**Wrong:**
```cmake
include_directories(${CMAKE_SOURCE_DIR}/include)
link_libraries(myapp)
add_definitions(-DDEBUG)
```

**Correct:**
```cmake
target_include_directories(myapp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(myapp PUBLIC mylib)
target_compile_definitions(myapp PRIVATE DEBUG=1)
```

### Policy Compliance

CMake 3.21+ is the minimum. Key policies:

| Policy | ID | Description |
|--------|-----|-------------|
| CMP0091 | NEW | MSVC runtime flags as cache variables |
| CMP0099 | NEW | Fails if target dependency has wrong CXX_STANDARD |
| CMP0102 | NEW | find_package uses NO_POLICY_VERSION if available |
| CMP0112 | NEW | generator expression in target sources requires CXX_STANDARD |

### Export Compile Commands

Always enable for IDE and tooling support:

```cmake
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
```

## C++ Standard Configuration

### Standard Selection

```cmake
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
```

- `CMAKE_CXX_STANDARD_REQUIRED ON` - Errors if compiler doesn't support
- `CMAKE_CXX_EXTENSIONS OFF` - Use standard C++ only (no compiler extensions)

### Standard Features Per Target

Use `target_compile_features()` for feature-level requirements:

```cmake
add_library(mylib src/mylib.cpp)
target_compile_features(mylib PUBLIC cxx_std_20)

add_executable(myapp src/main.cpp)
target_compile_features(myapp PUBLIC cxx_std_20)
```

## Compiler Warnings

### GCC

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-command-line-argument)
endif()
```

### Clang

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-unused-command-line-argument)
endif()
```

### MSVC

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /permissive- /Zc:wchar_t)
endif()
```

| Flag | Description |
|------|-------------|
| `/W4` | All reasonable warnings |
| `/permissive-` | Enable strict conformance mode |
| `/Zc:wchar_t` | wchar_t is a native type |

## Generator Expressions

Use generator expressions for platform-specific configuration:

```cmake
target_compile_definitions(myapp PRIVATE
    $<$<CONFIG:Debug>:DEBUG_MODE=1>
    $<$<CONFIG:Release>:OPTIMIZE=1>
)

target_include_directories(myapp PUBLIC
    $<$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>:${CMAKE_INSTALL_INCLUDEDIR}>
)
```

### Common Generator Expression Patterns

| Pattern | Purpose |
|---------|---------|
| `$<BUILD_INTERFACE:...>` | Source dir include |
| `$<INSTALL_INTERFACE:...>` | Install dir include |
| `$<CONFIG:Debug>:...>` | Debug-configured content |
| `$<TARGET_ARCH:...>` | Architecture-specific content |
| `$<PLATFORM_ID:Windows:...>` | Platform-specific content |

## MSVC Runtime Configuration

### CMP0091 (NEW Default)

With CMake 3.15+, MSVC runtime is controlled via cache variables:

```cmake
# In CMakeLists.txt - no global change
# Users set on command line:
# cmake -B build -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded

# Or via presets in CMakePresets.json
"cacheVariables": {
    "CMAKE_MSVC_RUNTIME_LIBRARY": "MultiThreaded"
}
```

| Value | Meaning |
|-------|---------|
| `MultiThreaded` | `/MT` - Static, release |
| `MultiThreadedDebug` | `/MTd` - Static, debug |
| `MultiThreadedDLL` | `/MD` - Dynamic, release |
| `MultiThreadedDebugDLL` | `/MDd` - Dynamic, debug |

## Sanitizer Configuration

### ASAN (AddressSanitizer)

```cmake
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()
```

### UBSAN (UndefinedBehaviorSanitizer)

```cmake
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)

if(ENABLE_UBSAN)
    add_compile_options(-fsanitize=undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=undefined)
endif()
```

### TSAN (ThreadSanitizer)

```cmake
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)

if(ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
endif()
```

### Preset Configuration

In `CMakePresets.json`:

```json
{
    "name": "asan",
    "cacheVariables": {
        "ENABLE_ASAN": "ON",
        "ENABLE_UBSAN": "OFF"
    }
}
```

## Warning Flags Per Compiler

### Complete Warning Configuration

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wno-unused-command-line-argument
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wno-unused-command-line-argument
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(
        /W4
        /permissive-
        /Zc:wchar_t
        /utf-8
    )
endif()
```

## Install Rules

### Target-Based Installation

```cmake
install(TARGETS myapp mylib
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
```

### Component-Based Installation

```cmake
install(TARGETS myapp
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        COMPONENT runtime)

install(TARGETS myapp
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        COMPONENT development)
```

### Usage

```bash
# Install everything
cmake --install build --prefix /usr/local

# Install only runtime
cmake --install build --prefix /usr/local --component runtime
```

## Testing with CTest

### Enable Testing

```cmake
include(CTest)

enable_testing()
```

### Add Tests

```cmake
add_executable(test_mylib tests/test_mylib.cpp)
target_link_libraries(test_mylib PRIVATE mylib Catch2::Catch2)

catch_discover_tests(test_mylib)
```

### CTest Options

```cmake
# Timeout per test (seconds)
ctest(<LOCATION> --timeout 60)

# Parallel execution
ctest(<LOCATION> --parallel 4)

# Verbose output on failure
ctest(<LOCATION> --output-on-failure)
```

### CMakePresets for Testing

```json
{
    "testPresets": [
        {
            "name": "debug",
            "configurePreset": "debug",
            "output": { "outputOnFailure": true }
        }
    ]
}
```

## Bundle Utilities

### FindPython

```cmake
find_package(Python COMPONENTS Interpreter REQUIRED)

python_add_library(my_python_module MODULE src/my_module.cpp)
```

### FindThreads

```cmake
find_package(Threads REQUIRED)

add_executable(myapp src/main.cpp)
target_link_libraries(myapp PRIVATE Threads::Threads)
```

### FindOpenMP

```cmake
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    target_link_libraries(myapp PUBLIC OpenMP::OpenMP_CXX)
endif()
```

### FindMPI

```cmake
find_package(MPI)
target_link_libraries(myapp PUBLIC MPI::MPI_CXX)
```

## CMakePresets Configuration

### Standard Presets

```json
{
    "version": 6,
    "configurePresets": [
        {
            "name": "debug",
            "binaryDir": "${sourceDir}/build/debug",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Debug",
                "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
            }
        },
        {
            "name": "release",
            "binaryDir": "${sourceDir}/build/release",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Release",
                "CMAKE_INTERPROCEDURAL_OPTIMIZATION": "ON"
            }
        }
    ]
}
```

### Hidden Presets

Use `hidden: true` for presets that are only inherited:

```json
{
    "name": "shared",
    "hidden": true,
    "cacheVariables": {
        "BUILD_SHARED_LIBS": "ON"
    }
},
{
    "name": "debug-shared",
    "inherits": ["debug", "shared"]
}
```

## Deprecation of Old Patterns

### add_definitions() - DEPRECATED

```cmake
# WRONG
add_definitions(-DDEBUG)

# CORRECT
target_compile_definitions(myapp PRIVATE DEBUG=1)
```

### include_directories() - DEPRECATED

```cmake
# WRONG
include_directories(${CMAKE_SOURCE_DIR}/include)

# CORRECT
target_include_directories(myapp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
```

### link_libraries() - DEPRECATED

```cmake
# WRONG
link_libraries(myapp)

# CORRECT
target_link_libraries(myapp PRIVATE mylib)
```

### add_custom_target() for linking - DEPRECATED

```cmake
# WRONG
add_custom_target(shared ALL DEPENDS mylib)

# CORRECT
# Modern CMake handles this through target dependencies
target_link_libraries(myapp PUBLIC mylib)
```

## LTO (Link-Time Optimization)

### GCC/Clang

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    include(CheckIPOSupported)
    check_ipo_supported(RESULT LTO_SUPPORTED)
    if(LTO_SUPPORTED)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
    endif()
endif()
```

### MSVC

```cmake
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/GL)
    add_link_options(/LTCG)
endif()
```

## CMake Lists Organization

### Recommended Structure

```cmake
# 1. Prerequisites
cmake_minimum_required(VERSION 3.21)

# 2. Project definition
project(myapp VERSION 1.0.0 LANGUAGES CXX)

# 3. Options
option(BUILD_TESTS "Build tests" ON)

# 4. Build configuration
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 5. Include policies
include(CTest)

# 6. Compiler warnings
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 7. Dependencies
find_package(nlohmann_json REQUIRED)

# 8. Targets
add_library(mylib src/mylib.cpp)
target_link_libraries(mylib PUBLIC nlohmann_json::nlohmann_json)

add_executable(myapp src/main.cpp)
target_link_libraries(myapp PRIVATE mylib)

# 9. Testing
if(BUILD_TESTS)
    enable_testing()
    add_executable(test_mylib tests/test_mylib.cpp)
    target_link_libraries(test_mylib PRIVATE mylib Catch2::Catch2)
endif()

# 10. Installation
install(TARGETS myapp mylib ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
```

## Quick Reference

| Pattern | Deprecated | Modern |
|---------|-----------|--------|
| Global includes | `include_directories()` | `target_include_directories()` |
| Global links | `link_libraries()` | `target_link_libraries()` |
| Global defines | `add_definitions()` | `target_compile_definitions()` |
| Non-target custom | `add_custom_target()` | `add_library()`, `add_executable()` |
| Find module | `find_package(GTest)` | `find_package(GTest MODULE)` |

## Appendix: Common CMake Variables

| Variable | Description |
|----------|-------------|
| `CMAKE_CXX_STANDARD` | C++ standard (11, 14, 17, 20) |
| `CMAKE_BUILD_TYPE` | Build type (Debug, Release, RelWithDebInfo, MinSizeRel) |
| `CMAKE_EXPORT_COMPILE_COMMANDS` | Export compile_commands.json |
| `CMAKE_INSTALL_PREFIX` | Installation root |
| `CMAKE_TOOLCHAIN_FILE` | Toolchain file for cross-compilation |
| `CMAKE_MSVC_RUNTIME_LIBRARY` | MSVC runtime selection |