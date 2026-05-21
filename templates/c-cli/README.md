# c_cli - Minimal C Command-Line Application

A minimal C17 command-line application demonstrating best practices for argument parsing, project structure, and testing.

## Features

- C17 with optional C23 support
- CMake-based build system with presets
- Address Sanitizer, Undefined Behavior Sanitizer, and Thread Sanitizer support
- clang-tidy integration
- Catch2 testing framework
- Portable shell scripts (bash/powershell)

## Dependencies

- CMake 3.21 or later
- C compiler (GCC, Clang, or MSVC)
- For sanitizers: appropriate compiler support
- For testing: internet connection (to fetch Catch2)
- Optional: clang-tidy, clang-format

## Build Instructions

### Using CMake Presets (Recommended)

```bash
# Debug build
cmake --preset debug
cmake --build --preset debug

# Release build
cmake --preset release
cmake --build --preset release

# Address Sanitizer build
cmake --preset asan
cmake --build --preset asan

# Undefined Behavior Sanitizer build
cmake --preset ubsan
cmake --build --preset ubsan

# Thread Sanitizer build
cmake --preset tsan
cmake --build --preset tsan

# clang-tidy analysis
cmake --preset clang-tidy
cmake --build --preset clang-tidy

# C23 experimental build
cmake --preset c23
cmake --build --preset c23
```

### Using Shell Scripts

```bash
# Build with debug preset
./scripts/build.sh

# Build with specific preset
./scripts/build.sh release

# Run tests
./scripts/test.sh
```

### Manual Build

```bash
# Create build directory
mkdir -p build/debug
cd build/debug

# Configure
cmake ../.. -DCMAKE_BUILD_TYPE=Debug

# Build
cmake --build .

# Run
./c_cli --help
```

## Usage

```
Usage: c_cli [OPTIONS]

A minimal C command-line application.

Options:
  -h, --help          Display this help and exit
  -V, --version       Display version information and exit
  -v, --verbose       Increase verbosity level (repeat for more)
  -o, --output FILE   Write output to FILE
```

### Examples

```bash
# Show help
c_cli --help

# Show version
c_cli --version

# Run with verbose output
c_cli -vvv

# Write output to file
c_cli -o output.txt
```

## Running Tests

```bash
# Using CMake preset
ctest --preset debug --output-on-failure

# Or build and run tests manually
cmake --build --preset debug
ctest --build output --preset debug --output-on-failure
```

## C Standard Options

- Default: C17 (stable)
- To enable C23 experimental support: `cmake --preset c23` or pass `-DENABLE_C23=ON`

## Sanitizers

Sanitizers are available for Debug builds:

| Sanitizer | Flag | Purpose |
|-----------|------|---------|
| Address Sanitizer | ASAN | Memory errors (buffer overflow, use-after-free) |
| Undefined Behavior Sanitizer | UBSAN | Undefined behavior (null dereference, signed overflow) |
| Thread Sanitizer | TSAN | Data races and threading issues |

## Project Structure

```
c_cli/
├── CMakeLists.txt          # Main build configuration
├── CMakePresets.json       # Build presets
├── include/
│   ├── cli.h              # CLI argument parsing interface
│   └── version.h          # Version API
├── src/
│   ├── main.c             # Application entry point
│   ├── cli.c              # CLI implementation
│   └── version.c          # Version implementation
├── tests/
│   └── test_cli.c         # CLI tests (Catch2)
├── scripts/
│   ├── build.sh / build.ps1    # Build scripts
│   └── test.sh / test.ps1     # Test scripts
├── .clang-format          # Code formatting rules
├── .clang-tidy            # Static analysis configuration
└── .gitignore
```

## Code Quality

### Formatting

Format code with clang-format:

```bash
find . -name '*.c' -o -name '*.h' | xargs clang-format -i
```

### Static Analysis

Run clang-tidy:

```bash
cmake --preset clang-tidy
cmake --build --preset clang-tidy
```

## Exit Codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Usage (help displayed) |
| 2 | Version (version displayed) |
| 3 | Error |

## API Reference

### CLI Functions

```c
int cli_parse(int argc, char **argv, int *verbosity, char **output_file);
```

Parses command-line arguments. Returns `CLI_EXIT_SUCCESS`, `CLI_EXIT_USAGE`, `CLI_EXIT_VERSION`, or `CLI_EXIT_ERROR`.

### Version Functions

```c
const char *version_get_version(void);
int version_get_major(void);
int version_get_minor(void);
int version_get_patch(void);
```

Access version information. The version string is statically allocated and must not be freed.