# C++20 CMake + vcpkg Project Template

A production-ready C++20 project scaffold using CMake for build management and vcpkg for dependency management.

## Features

- **C++20** with modern CMake target-based configuration
- **vcpkg** for cross-platform dependency management
- **Catch2** testing framework
- **Sanitizers**: AddressSanitizer (ASAN)
- **Clang-Tidy** static analysis integration
- **CMake Presets** for consistent developer workflows

## Dependencies

| Package | Version | Purpose |
|---------|---------|---------|
| nlohmann-json | 3.10.5 | JSON parsing and generation |
| spdlog | 1.12.0 | Structured logging |
| catch2 | 3.4.0 | Unit testing framework |

## Prerequisites

### Install vcpkg

```bash
# Clone the vcpkg repository
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg

# Run the bootstrap script for your platform
# Linux/macOS:
./bootstrap-vcpkg.sh

# Windows (PowerShell):
.\bootstrap-vcpkg.ps1

# Add vcpkg to your PATH or integrate with CMake
# For global integration (Linux/macOS):
sudo ./vcpkg integrate install

# For project-specific integration:
# Set CMAKE_TOOLCHAIN_FILE in CMakePresets.json
```

### Install CMake

```bash
# Debian/Ubuntu
sudo apt install cmake ninja-build

# macOS
brew install cmake ninja

# Windows (winget)
winget install CMake.CMake
# Or download from cmake.org
```

## Quick Start

### 1. Configure

```bash
# Using CMake presets (vcpkg toolchain auto-detected)
cmake --preset debug

# Or manually specify the vcpkg toolchain:
cmake -S . -B build/debug \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
```

### 2. Build

```bash
cmake --build --preset debug
```

### 3. Test

```bash
ctest --preset debug --output-on-failure
```

## CMake Presets

| Preset | Purpose |
|--------|---------|
| `debug` | Debug build with symbols |
| `release` | Release build with LTO |
| `asan` | AddressSanitizer enabled |
| `clang-tidy` | Static analysis run |

## Project Structure

```
.
├── CMakeLists.txt           # Main build configuration
├── CMakePresets.json        # Build preset definitions
├── vcpkg.json               # Dependency declarations
├── src/
│   ├── main.cpp             # Application entry point
│   └── mylib.cpp            # Library implementation
├── tests/
│   └── test_main.cpp        # Catch2 test suite
├── include/                  # Public headers (if any)
├── .clang-format            # Code formatting rules
├── .clang-tidy              # Static analysis config
└── .gitignore               # Git ignore patterns
```

## Troubleshooting

### Triplet Selection

If you need to specify a different target triplet:

```bash
cmake --preset debug \
      -DVCPKG_TARGET_TRIPLET=x64-linux-static

# Common triplets:
#   x64-linux        - Linux x64, dynamic linking
#   x64-linux-static - Linux x64, static linking
#   x64-windows      - Windows x64
#   x64-osx          - macOS x64
#   arm64-osx        - macOS ARM64
```

### Missing Dependencies

```bash
# vcpkg will download and build dependencies automatically
# If you see link errors, ensure triplet matches your build type:
cmake --preset debug \
      -DCMAKE_BUILD_TYPE=Debug \
      -DVCPKG_BUILD_TYPE=debug
```

### Windows MSVC Notes

When using MSVC on Windows, the default runtime is `/MD` (dynamic linking).
To use static runtime (`/MT`), use a static triplet:

```powershell
cmake --preset debug ^
      -DVCPKG_TARGET_TRIPLET=x64-windows-static
```

## Additional Resources

- [vcpkg Documentation](https://github.com/microsoft/vcpkg)
- [CMake + vcpkg Integration](https://github.com/microsoft/vcpkg/blob/master/docs/users/buildsystems/cmake-integration.md)

## License

MIT