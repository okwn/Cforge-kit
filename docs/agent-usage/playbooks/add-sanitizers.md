# Playbook: Add Sanitizers to C/C++ Project

## Context
Adding AddressSanitizer (ASan), UndefinedBehaviorSanitizer (UBSan), and ThreadSanitizer (TSan) to an existing CMake project for debugging and CI.

## Assumptions
- CMake 3.21+ project
- GCC or Clang compiler (sanitizers not available for MSVC)
- Debug build configuration

## Steps

### 1. Create Sanitizer CMake Module
```cmake
# cmake/sanitizers.cmake

function(enable_sanitizers target sanitizer_type)
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
        message(WARNING "Sanitizers recommended for Debug builds only")
    endif()

    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        set(SANITIZER_FLAGS "")
        string(TOUPPER "${sanitizer_type}" SANITIZER_TYPE_UPPER)

        foreach(SANITIZER ${ARGV})
            if(SANITIZER STREQUAL "asan")
                list(APPEND SANITIZER_FLAGS "-fsanitize=address" "-fno-omit-frame-pointer")
            elseif(SANITIZER STREQUAL "ubsan")
                list(APPEND SANITIZER_FLAGS "-fsanitize=undefined" "-fno-omit-frame-pointer")
            elseif(SANITIZER STREQUAL "tsan")
                list(APPEND SANITIZER_FLAGS "-fsanitize=thread" "-O1")
            elseif(SANITIZER STREQUAL "lsan")
                list(APPEND SANITIZER_FLAGS "-fsanitize=leak")
            endif()
        endforeach()

        target_compile_options(${target} PRIVATE ${SANITIZER_FLAGS})
        target_link_options(${target} PRIVATE ${SANITIZER_FLAGS})
    else()
        message(FATAL_ERROR "Sanitizers only supported with GCC or Clang")
    endif()
endfunction()
```

### 2. Update CMakeLists.txt
```cmake
include(cmake/sanitizers.cmake)

add_executable(myapp src/main.cpp)

# Option to enable sanitizers
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)

if(ENABLE_ASAN)
    enable_sanitizers(myapp asan)
endif()

if(ENABLE_UBSAN)
    enable_sanitizers(myapp ubsan)
endif()

if(ENABLE_TSAN)
    enable_sanitizers(myapp tsan)
endif()
```

### 3. CMakePresets for Sanitizers
```json
{
    "version": 6,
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
            "name": "asan",
            "inherits": "debug",
            "binaryDir": "build/asan",
            "cacheVariables": {
                "ENABLE_ASAN": "ON",
                "CMAKE_BUILD_TYPE": "Debug"
            },
            "notes": "AddressSanitizer enabled"
        },
        {
            "name": "ubsan",
            "inherits": "debug",
            "binaryDir": "build/ubsan",
            "cacheVariables": {
                "ENABLE_UBSAN": "ON",
                "CMAKE_BUILD_TYPE": "Debug"
            },
            "notes": "UndefinedBehaviorSanitizer enabled"
        },
        {
            "name": "tsan",
            "inherits": "debug",
            "binaryDir": "build/tsan",
            "cacheVariables": {
                "ENABLE_TSAN": "ON",
                "CMAKE_BUILD_TYPE": "Debug"
            },
            "notes": "ThreadSanitizer enabled"
        }
    ],
    "buildPresets": [
        { "name": "debug" },
        { "name": "asan" },
        { "name": "ubsan" },
        { "name": "tsan" }
    ],
    "testPresets": [
        {
            "name": "asan",
            "configurePreset": "asan",
            "output": { "outputOnFailure": true }
        },
        {
            "name": "ubsan",
            "configurePreset": "ubsan",
            "output": { "outputOnFailure": true }
        },
        {
            "name": "tsan",
            "configurePreset": "tsan",
            "output": { "outputOnFailure": true }
        }
    ]
}
```

### 4. Build with Sanitizers
```bash
# AddressSanitizer
cmake --preset=asan
cmake --build build/asan
./build/asan/myapp

# UndefinedBehaviorSanitizer
cmake --preset=ubsan
cmake --build build/ubsan
./build/ubsan/myapp

# ThreadSanitizer
cmake --preset=tsan
cmake --build build/tsan
./build/tsan/myapp
```

### 5. Common Sanitizer Errors

#### AddressSanitizer (ASan)
```
ERROR: AddressSanitizer: heap-buffer-overflow
WRITE of size 4 at 0x...
```

Fix: Check array bounds, ensure proper allocation size.

#### UndefinedBehaviorSanitizer (UBSan)
```
runtime error: signed integer overflow: 2000000000 + 2000000000 cannot be represented
```

Fix: Use checked arithmetic, avoid undefined behavior.

#### ThreadSanitizer (TSan)
```
WARNING: ThreadSanitizer: data race
Write of size 4 at 0x... by thread T1
```

Fix: Add proper synchronization (mutex, atomic).

### 6. CI Integration
```yaml
jobs:
  sanitizers:
    strategy:
      matrix:
        sanitizer: [asan, ubsan, tsan]
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Configure
        run: cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_${.upper(sanitizer)}=ON
      - name: Build
        run: cmake --build build
      - name: Test
        run: ctest --preset=debug --output-on-failure || true
      - name: Upload
        if: failure()
        uses: actions/upload-artifact@v4
        with:
          name: ${sanitizer}-logs
          path: build/**/*.log
```

### 7. MSVC Alternative (Dr. Memory on Windows)
```cmake
# For MSVC, use Dr. Memory or Visual Studio's built-in sanitizers
# MSVC 2019 16.9+ has /fsanitize=address
if(MSVC)
    option(ENABLE_ASAN_MSVC "Enable ASan for MSVC" OFF)
    if(ENABLE_ASAN_MSVC)
        add_compile_options(/fsanitize=address)
        add_link_options(/fsanitize=address)
    endif()
endif()
```

## Sanitizer Summary

| Sanitizer | Flag | Detects |
|-----------|------|---------|
| AddressSanitizer | -fsanitize=address | Heap/stack/global buffer overflow, use-after-free |
| UndefinedBehaviorSanitizer | -fsanitize=undefined | Undefined behavior (overflow, null deref) |
| ThreadSanitizer | -fsanitize=thread | Data races |
| LeakSanitizer | -fsanitize=leak | Memory leaks |

## Checklist
- [ ] ASan builds without errors
- [ ] UBSan builds without errors
- [ ] TSan builds without errors
- [ ] Tests pass under each sanitizer
- [ ] No memory leaks detected (LSan)
- [ ] No data races detected (TSan)
- [ ] CI runs sanitizer builds regularly