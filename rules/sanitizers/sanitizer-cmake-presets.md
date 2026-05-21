# Sanitizer CMake Presets for CForge Kit

Ready-to-use CMake presets for sanitizer-enabled builds.

## Presets File

Create `CMakePresets.json` in your project:

```json
{
    "version": 6,
    "cmakeMinimumRequired": "3.21",
    "configurePresets": [
        {
            "name": "debug",
            "binaryDir": "build/debug",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Debug",
                "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
            }
        },
        {
            "name": "debug-asan",
            "inherits": "debug",
            "binaryDir": "build/debug-asan",
            "cacheVariables": {
                "ENABLE_ASAN": "ON",
                "ENABLE_UBSAN": "OFF",
                "ENABLE_TSAN": "OFF",
                "ENABLE_LSAN": "OFF"
            }
        },
        {
            "name": "debug-ubsan",
            "inherits": "debug",
            "binaryDir": "build/debug-ubsan",
            "cacheVariables": {
                "ENABLE_ASAN": "OFF",
                "ENABLE_UBSAN": "ON",
                "ENABLE_TSAN": "OFF",
                "ENABLE_LSAN": "OFF"
            }
        },
        {
            "name": "debug-tsan",
            "inherits": "debug",
            "binaryDir": "build/debug-tsan",
            "cacheVariables": {
                "ENABLE_ASAN": "OFF",
                "ENABLE_UBSAN": "OFF",
                "ENABLE_TSAN": "ON",
                "ENABLE_LSAN": "OFF"
            }
        },
        {
            "name": "debug-full-sanitizers",
            "inherits": "debug",
            "binaryDir": "build/debug-full",
            "cacheVariables": {
                "ENABLE_ASAN": "ON",
                "ENABLE_UBSAN": "ON",
                "ENABLE_TSAN": "OFF",
                "ENABLE_LSAN": "ON"
            }
        },
        {
            "name": "release",
            "binaryDir": "build/release",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Release",
                "CMAKE_INTERPROCEDURAL_OPTIMIZATION": "ON"
            }
        }
    ],
    "buildPresets": [
        { "name": "debug", "configurePreset": "debug" },
        { "name": "debug-asan", "configurePreset": "debug-asan" },
        { "name": "debug-ubsan", "configurePreset": "debug-ubsan" },
        { "name": "debug-tsan", "configurePreset": "debug-tsan" },
        { "name": "debug-full", "configurePreset": "debug-full-sanitizers" },
        { "name": "release", "configurePreset": "release" }
    ],
    "testPresets": [
        {
            "name": "debug-asan",
            "configurePreset": "debug-asan",
            "output": { "outputOnFailure": true }
        },
        {
            "name": "debug-tsan",
            "configurePreset": "debug-tsan",
            "output": { "outputOnFailure": true }
        }
    ]
}
```

## CMakeLists.txt Integration

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyProject LANGUAGES C CXX)

# Sanitizer options
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(ENABLE_LSAN "Enable LeakSanitizer" OFF)

# Sanitizer helper function
function(enable_sanitizer TARGET)
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT ENABLE_ASAN AND NOT ENABLE_UBSAN AND NOT ENABLE_TSAN)
        return()
    endif()

    set(SANITIZER_FLAGS "")
    set(SANITIZER_LDFLAGS "")

    if(ENABLE_ASAN)
        list(APPEND SANITIZER_FLAGS "-fsanitize=address" "-fno-omit-frame-pointer" "-g")
        list(APPEND SANITIZER_LDFLAGS "-fsanitize=address")
        message(STATUS "AddressSanitizer enabled")
    endif()

    if(ENABLE_UBSAN)
        list(APPEND SANITIZER_FLAGS "-fsanitize=undefined")
        list(APPEND SANITIZER_LDFLAGS "-fsanitize=undefined")
        message(STATUS "UndefinedBehaviorSanitizer enabled")
    endif()

    if(ENABLE_TSAN)
        list(APPEND SANITIZER_FLAGS "-fsanitize=thread" "-g" "-O1")
        list(APPEND SANITIZER_LDFLAGS "-fsanitize=thread")
        message(STATUS "ThreadSanitizer enabled")
    endif()

    if(ENABLE_LSAN AND NOT ENABLE_ASAN)
        list(APPEND SANITIZER_FLAGS "-fsanitize=leak")
        list(APPEND SANITIZER_LDFLAGS "-fsanitize=leak")
        message(STATUS "LeakSanitizer enabled")
    endif()

    if(SANITIZER_FLAGS)
        target_compile_options(${TARGET} PRIVATE ${SANITIZER_FLAGS})
    endif()

    if(SANITIZER_LDFLAGS)
        target_link_options(${TARGET} PRIVATE ${SANITIZER_LDFLAGS})
    endif()
endfunction()

# Example executable with sanitizers
add_executable(myapp src/main.cpp)
enable_sanitizer(myapp)
```

## Usage

```bash
# Debug with ASan (MVP default)
cmake --preset debug-asan
cmake --build --preset debug-asan
ctest --preset debug-asan

# Full sanitizer suite
cmake --preset debug-full
cmake --build --preset debug-full
ctest --preset debug-full

# Run with leak detection
LSAN_OPTIONS=detect_leaks=1 ./build/debug-full/myapp

# ThreadSanitizer with race detection
TSAN_OPTIONS=halt_on_error=1 ./build/debug-tsan/myapp
```

## CI Integration

```yaml
# GitHub Actions example
jobs:
  sanitizers:
    runs-on: ubuntu-latest
    strategy:
      matrix:
        sanitizer: [asan, ubsan, tsan]
    steps:
      - uses: actions/checkout@v4
      - name: Configure
        run: cmake --preset debug-${{ matrix.sanitizer }}
      - name: Build
        run: cmake --build --preset debug-${{ matrix.sanitizer }}
      - name: Test
        run: ctest --preset debug-${{ matrix.sanitizer }}
        env:
          # TSan needs more stack
          TSAN_OPTIONS: "stack_depth=50"
```

## Quick Start

Add to existing project:

```bash
# 1. Copy presets to project
cp rules/sanitizers/CMakePresets.json /your/project/

# 2. Add sanitizer function to CMakeLists.txt
# (See CMakeLists.txt Integration above)

# 3. Configure and build
cmake --preset debug-asan
cmake --build --preset debug-asan

# 4. Run tests
ctest --preset debug-asan
```