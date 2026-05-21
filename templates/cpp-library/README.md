# mylib

A C++20 library template with ABI stability considerations, symbol visibility control, and cross-platform build support.

## Quick Start

### Prerequisites

- CMake 3.21+
- C++20 compatible compiler (GCC 11+, Clang 14+, MSVC 2019+)
- For testing: Catch2 3.x

### Linux / macOS

```bash
# Clone and setup
git clone https://github.com/example/mylib.git
cd mylib

# Configure with a preset
cmake --preset=debug

# Build
cmake --build --preset=debug

# Run tests
ctest --preset=debug --output-on-failure

# Install (system-wide)
cmake --install build/release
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

## Library Design

### ABI Considerations

This template implements several patterns to maintain ABI stability:

1. **Impl Pointer (pimpl) Pattern**: The `Context` class uses an opaque pointer to hide implementation details. This allows the internal implementation to change without affecting the public ABI.

2. **Symbol Visibility**: On GCC/Clang, visibility is set to `hidden` by default. Only explicitly marked symbols (`MYLIB_EXPORT`) are exported, reducing symbol conflicts and improving load times.

3. **Factory Functions**: Object creation is via factory functions rather than direct construction, allowing for future plugin architectures.

4. **Versioned SO Name**: The shared library uses SOVERSION to track ABI compatibility.

### API Design Principles

- **RAII everywhere**: All resources are managed via RAII; no raw `new`/`delete`
- **Smart pointers**: `unique_ptr` for exclusive ownership, `shared_ptr` for shared ownership
- **Value semantics**: Pass by value for small types, `const&` for large types
- **No raw pointers in public API**: Return `unique_ptr` or use RAII

### Public API

```cpp
#include <mylib/mylib.hpp>

// Factory-created context (RAII)
auto ctx = mylib::create_context();

// Process strings
std::string result = mylib::process_string("hello");

// Batch processing
std::vector<std::string> results = mylib::process_batch({"a", "b", "c"});

// Error handling via Result type
auto result = mylib::process_with_result("hello");
if (!result.success) {
    // handle error
}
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
| `clang-tidy` | Static analysis during build |
| `shared` | Shared library (.so/.dll) |
| `static` | Static library (.a/.lib) |
| `cpp23` | C++23 standard (GCC/Clang only) |
| `cpp26` | C++26 standard (GCC/Clang only) |

## Versioning

The library uses semantic versioning:

- **MAJOR**: ABI-breaking changes
- **MINOR**: ABI-compatible additions
- **PATCH**: Bug fixes, no ABI changes

The SOVERSION is set to MAJOR, ensuring ABI incompatibility triggers a SOVERSION bump.

## Platform Notes

### Linux

- Tested with GCC 11+ and Clang 14+
- Sanitizers work correctly
- Symbol visibility: `hidden` by default, `MYLIB_EXPORT` for public API
- Uses GNUInstallDirs for standard install paths

### macOS

- Apple Clang is used (not GNU Clang)
- Some warnings may differ from Linux
- C++23/C++26 features depend on Apple Clang version
- dylib naming convention (.dylib vs .so)

### Windows

- MSVC 2019+ or Clang via Visual Studio
- DLL export macros via `MYLIB_EXPORTS` / `MYLIB_DLL`
- `/W4 /WX` warnings enabled
- ASAN/UBSAN require compatible Visual Studio tooling

## Project Structure

```
mylib/
├── CMakeLists.txt           # Build configuration
├── CMakePresets.json       # Build presets
├── include/
│   └── mylib/
│       ├── mylib.hpp       # Public API
│       └── detail/
│           └── export.hpp  # DLL export macros
├── src/
│   ├── mylib.cpp           # Implementation
│   └── mylib_factory.cpp   # Factory pattern
├── tests/
│   └── test_mylib.cpp      # API tests
├── scripts/
│   ├── build.sh / build.ps1
│   └── test.sh / test.ps1
└── README.md
```

## Dependencies

- **Catch2**: For testing (auto-fetched by CMake if not found)

## License

MIT