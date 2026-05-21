# Playbook: Debug CMake Errors

## Context
Diagnosing and fixing CMake configuration and build errors.

## Common CMake Errors

### 1. "Could not find CMakeLists.txt"

```
CMake Error: Could not find CMAKE_TOOCHAIN_FILE
```

Fix: Ensure you're in the project root, or provide correct path:
```bash
cmake -B build -S /path/to/project
```

### 2. "Target has no sources"

```
add_executable(myapp EMPTY)
# Or sources file doesn't exist
```

Fix: Check that source files actually exist:
```cmake
# Verify sources exist
set(SOURCES
    src/main.cpp
    src/util.cpp
)

# Filter out non-existent
foreach(SRC ${SOURCES})
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/${SRC}")
        message(FATAL_ERROR "Source file not found: ${SRC}")
    endif()
endforeach()

add_executable(myapp ${SOURCES})
```

### 3. "Unknown CMake command"

```
Unknown CMake command "target_sources"
```

Fix: Requires CMake 3.11+, update minimum version:
```cmake
cmake_minimum_required(VERSION 3.21)  # Current recommended
```

### 4. "Cannot find package"

```
find_package(GTest REQUIRED)
# Could not find GTest
```

Fix: Install package or use find_module:
```cmake
# System package
sudo apt install libgtest-dev

# Or FetchContent for header-only
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)
```

### 5. "Compiler not found"

```
The CMAKE_C_COMPILER: /usr/bin/gcc is not a full path
```

Fix: Provide full path or let CMake find it:
```bash
cmake -B build -DCMAKE_C_COMPILER=/usr/bin/gcc -DCMAKE_CXX_COMPILER=/usr/bin/g++
```

### 6. "ld returned exit code 1"

Linker error - see debug-linker-error.md playbooks.

### 7. "Could not determine C++ standard"

```
target_compile_features no applicable features for...
```

Fix: Set standard before adding targets:
```cmake
cmake_minimum_required(VERSION 3.21)
project(myapp LANGUAGES CXX)

# Must set BEFORE add_executable
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(myapp src/main.cpp)
```

### 8. "cyclomatic complexity" / Target-level warnings

```
CMake Warning (dev): Policy CMP0068 is not set...
```

Fix: Update CMake or suppress warnings:
```cmake
cmake_minimum_required(VERSION 3.21...3.27)  # Update version

# Or silence specific warning
cmake_policy(SET CMP0068 NEW)
```

### 9. "Cannot find source file" (Case sensitivity)

```
Cannot find source file: ./src/Main.cpp
```

Linux is case-sensitive. Fix:
```bash
# Check actual file names
ls -la src/

# Rename if needed
mv src/Main.cpp src/main.cpp
```

### 10. Preset Errors

```
Preset "debug" not found
```

Fix: Create CMakePresets.json:
```bash
cmake --preset=debug
# If no presets found, use:
cmake -B build -DCMAKE_BUILD_TYPE=Debug
```

### 11. Ninja Not Found

```
Ninja not found
```

Fix:
```bash
# Ubuntu/Debian
sudo apt install ninja-build

# macOS
brew install ninja

# Windows (with chocolatey)
choco install ninja

# Or use Makefiles instead
cmake -G "Unix Makefiles" -B build
```

### 12. CMAKE_MODULE_PATH Issues

```
find_package(Threads REQUIRED)
# Could not find Threads package
```

Fix: Let CMake find it automatically:
```cmake
find_package(Threads REQUIRED)
target_link_libraries(myapp PRIVATE Threads::Threads)
```

### 13. Exporting Packages Error

```
install(EXPORT MyTargets ...) - "myproject" already exists
```

Fix: Use unique namespace:
```cmake
install(TARGETS mylib EXPORT mylibTargets)
install(EXPORT mylibTargets FILE mylibTargets.cmake ...)
```

### 14. Dependency Version Mismatch

```
find_package(MyLib 1.2 REQUIRED)
# Found version 1.1
```

Fix: Update dependency or adjust version requirement:
```cmake
# Require minimum version
find_package(MyLib 1.1...1.3 REQUIRED)

# Or use any version
find_package(MyLib REQUIRED)
```

### 15. Debug CMake Configuration

```bash
# Show all variables
cmake -B build --trace-expand

# Show cache entries
cmake -B build -LA

# Verbose output
cmake --build build --verbose

# Check CMakeLists issues
cmake --build build --check-system-vars
```

## Common Fixes Checklist

| Error | Fix |
|-------|-----|
| "Could not find" | `sudo apt install libfoo-dev` or find_package |
| "Unknown command" | Update cmake_minimum_required version |
| "No sources" | Verify file paths exist and are case-sensitive |
| "Compiler not found" | Provide full path to compiler |
| "Preset not found" | Create CMakePresets.json or use `-B build` |
| Linker errors | See debug-linker-error.md |

## Useful Commands

```bash
# List all CMake variables
cmake -B build -N

# Check find_module paths
cmake --help-module FindThreads

# Validate CMakeLists
cmake --validate-metadata build

# Show computed values
cmake -B build -LA | grep VAR_NAME
```