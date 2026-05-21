# Playbook: New C++ CLI Project

## Context
Creating a new C++ command-line interface project from scratch.

## Assumptions
- Target: Linux, macOS, Windows (cross-platform)
- Modern C++ (C++20 if toolchain supports, else C++17)
- Standard library usage is fine
- No embedded constraints

## Steps

### 1. Initialize Project Structure
```
mkdir my-cpp-cli && cd my-cpp-cli
git init
```

### 2. Choose Stack
Use `cfk recommend --language cpp --project-type cli`:
- Standard: C++20 (modern features, ranges, concepts)
- Build: CMake 3.21+
- Deps: vcpkg (C++ package manager)
- Tests: Catch2 (header-only, modern)
- Static analysis: clang-tidy (cpp-modern)

### 3. CMakeLists.txt
```cmake
cmake_minimum_required(VERSION 3.21)
project(my_cpp_cli LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    add_compile_options(/W4 /permissive- /WX)
endif()

# Sanitizers in debug
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

add_executable(my_cpp_cli src/main.cpp src/cli.cpp)
target_include_directories(my_cpp_cli PRIVATE include)

enable_testing()
include(CTest)
```

### 4. Directory Layout
```
my-cpp-cli/
├── CMakeLists.txt
├── CMakePresets.json
├── src/
│   ├── main.cpp
│   └── cli.cpp
├── include/
│   └── cli.hpp
├── tests/
│   └── test_cli.cpp
├── .clang-format
└── .clang-tidy
```

### 5. C++20 Features to Use
```cpp
#include <string>
#include <vector>
#include <optional>
#include <expected>  // C++23, use std::optional for C++20
#include <span>

// Use std::optional for error handling
std::optional<std::string> parseArg(int argc, char** argv);

// Use spans instead of pointer+size
void processData(std::span<const std::byte> data);
```

### 6. Error Handling
```cpp
#include <expected>  // C++23 fallback to std::optional

// For C++20, use std::optional
std::optional<Args> parseArgs(int argc, char** argv) {
    if (argc < 2) return std::nullopt;
    return Args{argv[1]};
}

// Main with error handling
int main(int argc, char** argv) {
    auto args = parseArgs(argc, argv);
    if (!args) {
        std::cerr << "Usage: " << argv[0] << " <input>\n";
        return 1;
    }
    return run(*args) ? 0 : 1;
}
```

### 7. Build and Test
```bash
cmake --preset=debug
cmake --build build/debug
ctest --preset=debug
```

### 8. Run Static Analysis
```bash
clang-tidy -p build/debug src/*.cpp
cppcheck --enable=all --std=c++20 src/
```

## Quality Gates

| Gate | Command | Threshold |
|------|---------|-----------|
| Warnings | `-Wall -Wextra -Wpedantic -Werror` | 0 warnings |
| Sanitizers | ASan + UBSan in debug | 0 errors |
| Tests | CTest | 100% pass |
| Format | clang-format --dry-run | No diff |
| Modern | clang-tidy checks | cpp-modern passes |

## Cross-Platform CI
- Linux (GCC 13+, Clang 16+)
- macOS (Apple Clang, x86_64 + arm64)
- Windows (MSVC 2022, MinGW-w64)
- compile_commands.json generated

## Dependencies via vcpkg
```bash
vcpkg install spdlog  # Logging library
vcpkg install CLI11   # CLI parsing
```