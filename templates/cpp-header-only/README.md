# mylib - C++20 Header-Only Library

A modern C++20 header-only library template featuring:

- **Result type** - Rust-inspired error handling with `Result<T>`
- **String utilities** - `trim()`, `starts_with()`, `ends_with()`
- **Container utilities** - `filter()`, `map()`, `join()`
- **Version information** - Compile-time version queries

## Quick Start

### Using CMake (Recommended)

```bash
# Clone the library
git clone https://github.com/yourname/mylib.git
cd mylib

# Configure (uses CMakePresets.json)
cmake --preset debug

# Build
cmake --build --preset debug

# Run tests
ctest --preset debug
```

### Manual Configuration

```bash
cmake -B build -DCMAKE_CXX_STANDARD=20
cmake --build build
ctest --build build --output-on-failure
```

## Include Path Setup

### Method 1: CMake Integration (Recommended)

```cmake
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE mylib::mylib)
target_include_directories(myapp PRIVATE ${mylib_INCLUDE_DIR})
```

Or via install:

```cmake
find_package(mylib REQUIRED)
target_link_libraries(myapp PRIVATE mylib::mylib)
```

### Method 2: Direct Include

Add `include/` to your include paths:

```cpp
#include <mylib/mylib.hpp>
```

### Method 3: Subdirectory

```cmake
add_subdirectory(path/to/mylib)
target_link_libraries(myapp PRIVATE mylib)
```

## Advantages of Header-Only Libraries

| Advantage | Description |
|-----------|-------------|
| **No linking required** | Consumers link against headers only |
| **Simpler distribution** | Single-file distribution possible |
| **Better inlining** | Compiler can inline across translation units |
| **No ABI concerns** | No library binary compatibility issues |
| **Easier to get started** | Add to include path and use |

## Disadvantages to Consider

| Disadvantage | Mitigation |
|-------------|------------|
| **Longer compile times** | Use precompiled headers (PCH) |
| **Code duplication** | Templates instantiated per TU |
| **No binary distribution** | Source-only distribution |
| **Exposing implementation** | Implementation in detail namespace |

## Architecture

```
include/
└── mylib/
    ├── mylib.hpp          # Public API
    └── detail/
        └── mylib_impl.hpp # Implementation
```

### Namespace Organization

- `mylib` - Public API
- `mylib::detail` - Implementation details (internal use)

## Usage Examples

### Result Type

```cpp
#include <mylib/mylib.hpp>

mylib::Result<int> divide(int a, int b) {
    if (b == 0) {
        return mylib::Result<int>::error("division by zero");
    }
    return mylib::Result<int>::ok(a / b);
}

int main() {
    auto result = divide(10, 2);
    if (result.has_value()) {
        std::cout << "Result: " << result.value() << "\n";
    }
    if (result.is_error()) {
        std::cerr << "Error: " << result.error() << "\n";
    }
    return 0;
}
```

### String Utilities

```cpp
#include <mylib/mylib.hpp>

int main() {
    std::string trimmed = mylib::trim("  hello  ");  // "hello"
    bool starts = mylib::starts_with("hello world", "hello");  // true
    bool ends = mylib::ends_with("hello world", "world");  // true
    return 0;
}
```

### Container Utilities

```cpp
#include <mylib/mylib.hpp>
#include <vector>

int main() {
    std::vector<int> nums = {1, 2, 3, 4, 5, 6};

    // Filter even numbers
    auto even = mylib::filter(nums, [](int n) { return n % 2 == 0; });
    // Result: {2, 4, 6}

    // Map to strings
    auto strs = mylib::map(nums, [](int n) { return std::to_string(n); });

    // Join with delimiter
    std::string joined = mylib::join(nums, ", ");
    // Result: "1, 2, 3, 4, 5, 6"

    return 0;
}
```

## Platform-Specific Notes

### Linux

- Requires GCC 10+ or Clang 12+ for full C++20 support
- Install via: `apt install g++-10` or use LLVM packages

### macOS

- Requires Xcode 12+ or LLVM via Homebrew
- Install via: `brew install llvm`

### Windows

- Requires Visual Studio 2019 16.10+ or Clang/LLVM
- Supports MSVC with `/std:c++20`
- Use Git Bash or MSYS2 for shell scripts

## Dependencies

This library has no external dependencies. It uses only C++20 standard library features.

## Building Tests

Tests are built when `MYLIB_BUILD_TESTS=ON` (default in-source builds).

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

## Compiler Support

| Compiler | Minimum Version |
|----------|-----------------|
| GCC | 10.0 |
| Clang | 12.0 |
| MSVC | 19.28 |
| Apple Clang | 12.0 |

## License

MIT License - See LICENSE file for details