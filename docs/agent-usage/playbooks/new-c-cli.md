# Playbook: New C CLI Project

## Context
Creating a new C command-line interface project from scratch.

## Assumptions
- Target: Linux, macOS, Windows (cross-platform)
- No special constraints (can use dynamic allocation, standard libc)
- Standard security requirements (MVP level)
- General-purpose CLI application

## Steps

### 1. Initialize Project Structure
```
mkdir my-cli && cd my-cli
git init
```

### 2. Choose Stack
Use `cfk recommend --language c --project-type cli`:
- Standard: C17
- Build: CMake 3.21+
- Deps: pkg-config (minimal, system-integrated)
- Tests: CMocka
- Static analysis: clang-tidy (c-safe), cppcheck

### 3. Create CMakeLists.txt
```cmake
cmake_minimum_required(VERSION 3.21)
project(my_cli LANGUAGES C VERSION 1.0.0)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Debug sanitizers
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
endif()

add_executable(my_cli src/main.c src/cli.c include/cli.h)
target_include_directories(my_cli PRIVATE include)

enable_testing()
include(CTest)
```

### 4. Directory Layout
```
my-cli/
├── CMakeLists.txt
├── src/
│   ├── main.c
│   └── cli.c
├── include/
│   └── cli.h
├── tests/
│   └── test_cli.c
├── CMakePresets.json
└── .clang-format
```

### 5. Create CMakePresets.json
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
            "name": "release",
            "binaryDir": "build/release",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Release"
            }
        }
    ]
}
```

### 6. Create .clang-format
```yaml
BasedOnStyle: LLVM
IndentWidth: 4
```

### 7. Create .clang-tidy
```yaml
Checks: '-*,c-safe-*,clang-analyzer-*,readability-*'
```

### 8. Write Tests
```c
#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>

void test_cli_parse_args(void **state) {
    // Test argument parsing logic
}
```

### 9. Build and Test
```bash
cmake --preset=debug
cmake --build build/debug
ctest --preset=debug
```

### 10. Run Static Analysis
```bash
clang-tidy -p build/debug src/*.c
cppcheck --std=c17 src/
```

## Quality Gates

| Gate | Command | Threshold |
|------|---------|-----------|
| Warnings | `-Wall -Wextra -Wpedantic -Werror` | 0 warnings |
| Sanitizers | ASan in debug | 0 errors |
| Tests | CTest | 100% pass |
| Format | clang-format --dry-run | No diff |

## Cross-Platform Considerations

### Linux/macOS
- Use `getopt.h` for argument parsing
- POSIX-compatible file I/O

### Windows
- Consider MinGW or MSVC
- Use `#ifdef _WIN32` for Windows-specific code
- Test with MinGW-w64 in CI

## CI Matrix
- Linux (GCC, Clang)
- macOS (Clang)
- Windows (MinGW, MSVC)
- compile_commands.json always generated