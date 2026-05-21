# Playbook: Modernize Legacy C++ Project

## Context
Modernizing an existing C++ codebase to use contemporary C++ standards and tooling.

## Assumptions
- Existing C++98/03/11/14 codebase
- Need to migrate to C++17 or C++20
- Existing build system (possibly Make or legacy CMake)
- Tests may or may not exist

## Steps

### 1. Assess Current State
```
cfk inspect-project --path /path/to/project
```

### 2. Identify Migration Targets
- C++98/03 → C++11 (smart pointers, auto, range-for)
- C++11 → C++14 (generic lambdas, constexpr)
- C++14 → C++17 (if constexpr, structured bindings)
- C++17 → C++20 (concepts, ranges, coroutines)

### 3. Build System Migration to CMake
Create CMakeLists.txt:
```cmake
cmake_minimum_required(VERSION 3.16)  # Wide toolchain support
project(myproject LANGUAGES CXX)

# Detect current standard from source
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands for tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Modern warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wno-old-style-cast
    )
endif()

add_executable(myproject src/main.cpp src/*.cpp)
target_include_directories(myproject PRIVATE include)

enable_testing()
include(CTest)
```

### 4. Modernize Code Patterns

#### Smart Pointers (C++11)
```cpp
// BEFORE: Raw pointer
class Resource {
    Something* something_;
public:
    ~Resource() { delete something_; }
};

// AFTER: Smart pointer
#include <memory>
class Resource {
    std::unique_ptr<Something> something_;
};
```

#### Auto (C++11)
```cpp
// BEFORE: Verbose typing
std::vector<std::string>::iterator it = container.begin();

// AFTER: Auto
auto it = container.begin();
```

#### Range-for (C++11)
```cpp
// BEFORE: Iterator loop
for (auto it = vec.begin(); it != vec.end(); ++it) {
    process(*it);
}

// AFTER: Range-for
for (const auto& item : vec) {
    process(item);
}
```

#### Structured Bindings (C++17)
```cpp
// BEFORE: Manual extraction
auto pair = getPair();
auto first = pair.first;
auto second = pair.second;

// AFTER: Structured bindings
auto [first, second] = getPair();
```

#### if constexpr (C++17)
```cpp
// BEFORE: Template specialization
template<typename T>
void process() {
    if (std::is_integral<T>::value) {
        // integral path
    } else {
        // non-integral path
    }
}

// AFTER: if constexpr
template<typename T>
void process() {
    if constexpr (std::is_integral_v<T>) {
        // integral path
    } else {
        // non-integral path
    }
}
```

### 5. Migrate to Modern CMake
```cmake
# Modern target-based CMake
add_library(mylib STATIC src/lib.cpp)
target_compile_features(mylib PUBLIC cxx_std_17)

# Interface libraries for header-only
add_library(mylib INTERFACE)
target_compile_features(mylib INTERFACE cxx_std_20)
```

### 6. Add Testing
```bash
# Add GoogleTest or Catch2
find_package(GTest CONFIG REQUIRED)
target_link_libraries(myproject PRIVATE GTest::GTest)
```

### 7. Static Analysis
```bash
# clang-tidy with modernization checks
clang-tidy -p compile_commands.json \
    -checks='-*,modernize-*,performance-*,readability-*' \
    src/*.cpp

# cppcheck
cppcheck --enable=all --std=c++17 src/
```

### 8. CI Integration
```yaml
# GitHub Actions example
jobs:
  build:
    strategy:
      matrix:
        std: [c++17, c++20]
    steps:
      - uses: actions/checkout@v4
      - name: Configure
        run: cmake -B build -DCMAKE_CXX_STANDARD=${{ matrix.std }}
      - name: Build
        run: cmake --build build
      - name: Test
        run: ctest --preset=debug
```

## Risks and Mitigations

| Risk | Mitigation |
|------|------------|
| Breaking existing ABI | Maintain C API wrapper, test with downstream |
| Large codebase | Phased migration, module-by-module |
| Compiler support | Use CMake's `target_compile_features` |

## Common Migration Patterns

### Resource Management
```cpp
// Old manual resource management
void process() {
    Resource* r = new Resource();
    // ... use r
    delete r;
}

// Modern RAII
void process() {
    auto r = std::make_unique<Resource>();
    // ... use r, automatically freed
}
```

### String Conversion
```cpp
// Old C-style
const char* str = getCString();
std::string s(str);

// Modern from_chars (C++17)
auto [ptr, ec] = std::from_chars(data, data + len, value);
```