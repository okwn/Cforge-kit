# C++20 CMake + Conan Project Template

A production-ready C++20 project scaffold using CMake for build management and Conan for dependency management.

## Features

- **C++20** with modern CMake target-based configuration
- **Conan** for portable, reproducible dependency management
- **Catch2** testing framework
- **Sanitizers**: AddressSanitizer (ASAN), UndefinedBehaviorSanitizer (UBSAN)
- **Clang-Tidy** static analysis integration
- **CMake Presets** for consistent developer workflows

## Dependencies

| Package | Version | Purpose |
|---------|---------|---------|
| nlohmann_json | 3.10.5 | JSON parsing and generation |
| spdlog | 1.12.0 | Structured logging |
| Catch2 | 3.4.0 | Unit testing framework |

## Prerequisites

### Install Conan

```bash
# Install via pip (recommended)
pip install --user conan

# Or via official installer
curl -Ls https://getconan.io | bash

# Verify installation
conan --version
# Conan version 2.x.y
```

### Install Build Tools

```bash
# Debian/Ubuntu
sudo apt install build-essential cmake ninja-build

# macOS
xcode-select --install
brew install cmake ninja

# Windows (via Chocolatey)
choco install cmake ninja
```

## Quick Start

### 1. Generate Dependencies

```bash
# Create a build directory
mkdir -p build && cd build

# Install dependencies via Conan
conan install .. --build=missing
```

### 2. Configure

```bash
# Using CMake presets (Conan-generated toolchain)
cmake --preset ..
# Or manually:
cmake -S .. -B build/debug -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_TOOLCHAIN_FILE=build/generators/conan_toolchain.cmake
```

### 3. Build

```bash
cmake --build --preset debug
```

### 4. Test

```bash
ctest --preset debug --output-on-failure
```

## CMake Presets

| Preset | Purpose |
|--------|---------|
| `debug` | Debug build with symbols |
| `release` | Release build with LTO |
| `asan` | AddressSanitizer enabled |
| `ubsan` | UndefinedBehaviorSanitizer enabled |
| `clang-tidy` | Static analysis run |

## Project Structure

```
.
├── CMakeLists.txt           # Main build configuration
├── CMakePresets.json        # Build preset definitions
├── conanfile.txt            # Dependency declarations
├── src/
│   ├── main.cpp             # Application entry point
│   └── mylib.cpp            # Library implementation
├── tests/
│   └── test_main.cpp        # Catch2 test suite
├── include/                 # Public headers (if any)
├── .clang-format            # Code formatting rules
├── .clang-tidy              # Static analysis config
└── .gitignore               # Git ignore patterns
```

## Build Commands Reference

```bash
# Configure with preset
cmake --preset debug

# Build
cmake --build --preset debug

# Test
ctest --preset debug

# All presets
cmake --preset release && cmake --build --preset release
cmake --preset asan && cmake --build --preset asan
cmake --preset ubsan && cmake --build --preset ubsan
cmake --preset clang-tidy && cmake --build --preset clang-tidy
```

## Windows-Specific Notes

When using Visual Studio generators (Ninja Multi-Config available):

```powershell
# Ensure Visual Studio Build Tools are installed
# Then configure and build:
cmake --preset debug
cmake --build --preset debug
```

## Troubleshooting

### Conan Authentication

If you need to authenticate with Conan remotes:

```bash
conan remote login <remote_name> <username>
```

### Outdated Conan Cache

```bash
conan cache purge  # Removes old builds
conan install .. --build=missing
```

### CMake Toolchain Issues

If CMake cannot find the Conan-generated toolchain:

```bash
# Check the toolchain file exists
ls build/generators/conan_toolchain.cmake

# Manually specify if needed
cmake -S .. -B build/debug \
      -DCMAKE_TOOLCHAIN_FILE=build/generators/conan_toolchain.cmake
```

## License

MIT