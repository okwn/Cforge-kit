# cpp-cli

A C++20 command-line application template with sanitizers, warnings, and cross-platform build support.

## Quick Start

### Prerequisites

- CMake 3.21+
- C++20 compatible compiler (GCC 11+, Clang 14+, MSVC 2019+)
- For testing: Catch2 3.x

### Linux / macOS

```bash
# Clone and setup
git clone https://github.com/example/cpp-cli.git
cd cpp-cli

# Configure with a preset
cmake --preset=debug

# Build
cmake --build --preset=debug

# Run
./build/debug/cpp-cli --help
./build/debug/cpp-cli --version

# Run tests
ctest --preset=debug --output-on-failure
```

### Windows

```powershell
# Using PowerShell
.\scripts\build.ps1
.\scripts\test.ps1

# Or manually with CMake
cmake --preset=debug
cmake --build --preset=debug
ctest --preset=debug --output-on-failure
```

## C++ Standard Policy

| Standard | Status | Notes |
|----------|--------|-------|
| C++20 | **Stable Default** | Use this for production |
| C++23 | Opt-in | Pass `-DCMAKE_CXX_STANDARD=23` explicitly |
| C++26 | **Experimental** | Requires explicit opt-in, not for production |

### Enabling C++23 or C++26

```bash
cmake --preset=cpp23         # C++23 (experimental)
cmake --preset=cpp26-experimental  # C++26 (experimental)
```

## Build Presets

| Preset | Purpose |
|--------|---------|
| `debug` | Default debug build with symbols |
| `release` | Optimized release build |
| `asan` | AddressSanitizer for memory errors |
| `ubsan` | UndefinedBehaviorSanitizer |
| `tsan` | ThreadSanitizer for threading issues |
| `clang-tidy` | Static analysis during build |
| `cpp23` | C++23 standard (GCC/Clang only) |
| `cpp26` | C++26 standard (GCC/Clang only) |

## Platform Notes

### Linux

- Tested with GCC 11+ and Clang 14+
- Sanitizers work correctly
- Use system Catch2 or fetch via CMake

### macOS

- Apple Clang is used (not GNU Clang)
- Some warnings may differ from Linux
- C++23/C++26 features depend on Apple Clang version
- Sanitizers may have limited support

### Windows

- MSVC 2019+ or Clang via Visual Studio
- `/W4 /WX` warnings enabled
- ASAN/UBSAN require compatible Visual Studio tooling
- DLL export macros available via `export.hpp`

## Project Structure

```
cpp-cli/
├── CMakeLists.txt          # Build configuration
├── CMakePresets.json      # Build presets
├── include/
│   ├── cli.hpp            # CLI parsing interface
│   └── version.hpp        # Version interface
├── src/
│   ├── main.cpp           # Entry point
│   ├── cli.cpp            # CLI implementation
│   └── version.cpp        # Version implementation
├── tests/
│   └── test_cli.cpp       # CLI tests
├── scripts/
│   ├── build.sh / build.ps1
│   └── test.sh / test.ps1
└── README.md
```

## Dependencies

- **CLI11**: Not used - hand-rolled getopt-long style parser included
- **Catch2**: For testing (auto-fetched by CMake if not found)

## License

MIT