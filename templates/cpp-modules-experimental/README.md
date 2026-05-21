# C++20 Modules (EXPERIMENTAL)

## WARNING: C++20 Modules are EXPERIMENTAL

This template demonstrates C++20 module support. **Do not use in production** unless you understand the limitations. Module support varies significantly between compilers and is subject to change.

## Compiler Support

| Compiler | Minimum Version | Module Support Level |
|----------|---------------|---------------------|
| **Clang** | 16+ | Good - most features work |
| **MSVC** | 19.29+ (VS 2019 16.10+) | Good - most features work |
| **GCC** | 14+ (partial) | Limited - many features missing |
| **Apple Clang** | 16+ (Xcode 15+) | Moderate - based on LLVM |

## What Works

### Clang 16+ (Recommended)
- `export module` declarations
- `import module` statements
- Module interface partitions
- Importing `std.core` and other standard library modules
- Mixing modules with traditional headers
- CMake integration with `CMAKE_CXX_MODULES_STRICT`

### MSVC 19.29+
- `export module` declarations
- `import module` statements
- Module implementation units
- Standard library header units (partial)
- Good Visual Studio IDE integration

### GCC 14 (Limited)
- Basic `export module` and `import` syntax
- NO support for importing modules within module interfaces (`import std.core;` will fail)
- NO module partitions
- Frequent ICE (Internal Compiler Errors) with complex module code
- Not recommended for serious development

## What Does NOT Work

### General Limitations
- **No sanitizer support**: ASAN/UBSAN with modules is not reliable
- **No LTO + modules**: Known issues with link-time optimization and module files
- **No混合 with pdb files**: Module debug info can conflict with sanitizers
- **Clang-Tidy limited**: Some checks may produce false positives on module code

### GCC-Specific Limitations
- Cannot import modules inside module interface units
- No standard library module support
- Module partitions not implemented
- Many edge cases cause compiler crashes

### Standard Library Modules
- `std.core` / `std.io` import works on Clang 17+ and MSVC
- Header units (converting headers to modules) has limited support
- Not all standard library components are available as modules

## Build Instructions

### Prerequisites

```bash
# Clang 16+ (recommended)
# Debian/Ubuntu:
sudo apt install clang-16
# Verify:
clang++-16 --version

# MSVC (Windows):
# Install Visual Studio 2019 16.10+ or Visual Studio 2022
# Enable "LLVM (Clang CL)" or use native MSVC with /std:c++latest
```

### Configure and Build

```bash
# Clone the template
mkdir -p build && cd build

# Configure with CMake
# For Clang:
cmake .. -DCMAKE_CXX_COMPILER=clang++-16 \
         -DCMAKE_BUILD_TYPE=Debug \
         -DCMAKE_CXX_MODULES_STRICT=ON

# For MSVC:
cmake .. -G "Visual Studio 17 2022" -A x64 \
         -DCMAKE_BUILD_TYPE=Debug

# Build
cmake --build . --verbose

# Run tests
ctest --output-on-failure
```

### CMake Presets

```bash
# Debug build
cmake --preset debug
cmake --build --preset debug

# Release build
cmake --preset release
cmake --build --preset release

# Clang-tidy (limited with modules)
cmake --preset clang-tidy
cmake --build --preset clang-tidy
```

## Known Issues

### Issue 1: Module File Recompilation
Module files (.pcm/.ifc) may need to be deleted when:
- Compiler version changes
- Build options change
- CMake cache is cleared

Solution: `rm -rf build && mkdir build && cmake --preset debug`

### Issue 2: CMake + Ninja + Modules
Ninja with modules requires CMake 3.28+ and may still have issues.
If you encounter errors, try the "Unix Makefiles" generator instead.

Solution:
```bash
cmake .. -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
```

### Issue 3: Xcode / Apple Clang Module Support
Apple Clang is based on LLVM but module support was delayed.
Xcode 15+ is required for reasonable module support on macOS.

### Issue 4: std::module support (Clang)
On older Clang 16, `import std.core;` requires linking with `-lstdc++`.
Newer Clang 17+ handles this automatically.

## Project Structure

```
.
├── CMakeLists.txt           # Build config with CMAKE_CXX_MODULES_STRICT=ON
├── CMakePresets.json        # Build presets (debug, release, clang-tidy)
├── src/
│   ├── main.cpp             # Application entry point (imports mylib)
│   ├── mylib.cppm           # Module interface unit (EXPORT)
│   └── mylib.cpp            # Module implementation unit
├── tests/
│   └── test_mylib.cpp       # Test file
├── .clang-format            # Code formatting rules
├── .clang-tidy              # Static analysis config
└── .gitignore               # Git ignore patterns
```

## When to Use This Template

### Use if:
- You want to learn C++20 modules
- You are on Clang 16+ or MSVC 19.29+
- Your project can tolerate experimental features
- You are contributing to module specification discussions

### Do NOT use if:
- Building production software
- Using GCC as your primary compiler
- Need sanitizers for memory safety
- Working with a team that has varying compiler versions
- Module support is required for other team members

## Future Outlook

C++20 modules are expected to become stable in:
- **Clang 18+** (expected late 2024)
- **GCC 15+** (expected 2025)
- **MSVC** (ongoing improvements)

Monitor:
- [Clang Modules Status](https://clang.llvm.org/docs/Modules.html)
- [MSVC Modules Status](https://learn.microsoft.com/en-us/cpp/cpp/modules-cpp?view=msvc-170)
- [GCC Modules Status](https://gcc.gnu.org/wiki/cxx-modules)

## Alternative Approaches

If modules are too unstable for your needs, consider:

1. **Header-only libraries** with traditional `#include`
2. **C++17 with precompiled headers** for faster builds
3. **CMake's unity builds** (`CMAKE_UNITY_BUILD`) for similar build-time improvements

## License

MIT