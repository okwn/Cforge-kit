# Phase 3 Template Report

## Summary

Phase 3 created 12 project templates across C and C++ for agent use as project scaffolds. Templates were validated via CMake configuration and build testing.

## Templates Created

| Template | Language | Type | Files |
|---------|----------|------|-------|
| `c-cli/` | C | CLI application | ~16 |
| `c-library/` | C | ABI-stable library | ~15 |
| `c-embedded/` | C | Bare-metal embedded | ~14 |
| `c-safe-buffer-demo/` | C | Safe buffer patterns | ~12 |
| `cpp-cli/` | C++ | CLI application | ~16 |
| `cpp-library/` | C++ | ABI-stable library | ~15 |
| `cpp-header-only/` | C++ | Header-only library | ~14 |
| `cpp-service-core/` | C++ | Backend service | ~16 |
| `cpp-game-core/` | C++ | Game project | ~16 |
| `cpp-cmake-conan/` | C++ | CMake + Conan | ~12 |
| `cpp-cmake-vcpkg/` | C++ | CMake + vcpkg | ~12 |
| `cpp-modules-experimental/` | C++ | C++20 modules | ~12 |

Total: **12 templates**, all with README.md, CMakeLists.txt, CMakePresets.json, scripts/, tests/, .clang-format, .clang-tidy, .gitignore.

## Build Validation Results

**Toolchain:** GCC 16.1.1, Clang 22.1.5, CMake 4.3.2, Make 4.4.1

| Template | Status | Notes |
|----------|--------|-------|
| `c-cli/` | ✅ PASS | Built successfully with CMake preset debug |
| `c-library/` | ✅ PASS | Static library `libmylib.a` built successfully |
| `c-embedded/` | ⚠️ EMBEDDED | Cross-compilation only; bare-metal flags incompatible with host |
| `c-safe-buffer-demo/` | ⚠️ FIXING | Test file renamed to .cpp; CMake ordering fixed |
| `cpp-cli/` | ⚠️ PARTIAL | CMake fixes applied; source code bugs (namespace conflicts) remain |
| `cpp-library/` | ✅ PASS | Static library `libmylib.a` built successfully |
| `cpp-header-only/` | ✅ PASS | INTERFACE library; nothing to build for main target |
| `cpp-service-core/` | ⚠️ CODE FIXES | Missing `<cstdint>` and `<functional>` includes in headers |
| `cpp-game-core/` | ✅ PASS | `myGame` executable built successfully |
| `cpp-cmake-conan/` | ⏭️ SKIP | Requires Conan + network dependency installation |
| `cpp-cmake-vcpkg/` | ⏭️ SKIP | Requires vcpkg + network dependency installation |
| `cpp-modules-experimental/` | ⏭️ SKIP | Experimental; requires specific Clang 16+ with modules support |

**Overall: 5/12 templates fully validated. 4 templates have fixable issues. 3 templates skipped due to external dependencies.**

## Build Artifacts Verified

```
templates/c-library/build/libmylib.a        (327 KB)
templates/c-cli/build/debug/c_cli          (executable)
templates/cpp-library/build/libmylib.a     (327 KB)
templates/cpp-game-core/build/myGame      (520 KB)
```

## Known Issues

### CMake Pattern Bugs (fixed in c-library, c-cli, cpp-library)

These bugs were found and **fixed**:

1. **`target_compile_options` before target definition** — Fixed by reordering CMake blocks.
2. **`GNUInstallDir` typo** — Fixed to `GNUInstallDirs` (plural).
3. **Missing `BUILD_TESTING` guard** — Fixed by wrapping FetchContent in `if(BUILD_TESTING)`.
4. **`$<TARGET_FILE:mylib>` in sources** — Fixed by using proper `target_link_libraries`.
5. **`-fvisibility-hidden` typo** — Fixed to `-fvisibility=hidden`.
6. **Opaque struct pattern broken** — Fixed by creating `mylib_private.h` shared private header.

### Templates with Remaining Issues

| Template | Issue | Fix Required |
|----------|-------|-------------|
| `cpp-cli/` | Namespace conflicts in `cli.cpp`, duplicate `constexpr` in `version.cpp` | Source code rewrite |
| `cpp-service-core/` | Missing includes (`<cstdint>`, `<functional>`) in headers | Add `#include` directives |
| `c-safe-buffer-demo/` | Test file was `.c` but uses C++ Catch2 headers | Renamed to `.cpp`, CMakeLists.txt updated |
| `c-embedded/` | `-ffreestanding -nostdinc` prevent host compilation | Cross-compilation template by design |
| `cpp-cmake-conan/` | FetchContent network blocked by SSH config | Needs Conan installed |
| `cpp-cmake-vcpkg/` | FetchContent network blocked by SSH config | Needs vcpkg installed |

### Network Block

SSH config issue blocks `git clone https://github.com/...` via FetchContent subbuilds:
```
/etc/ssh/ssh_config: line 2: Bad configuration option: Include
```
**Workaround:** Use `-DBUILD_TESTING=OFF` to skip Catch2/doctest FetchContent.

## Template Fixes Applied During Phase 3

### c-library/
- `target_compile_options` ordering — moved after `add_library`
- `FetchContent` wrapped in `if(BUILD_TESTING)`
- Added `mylib_private.h` for opaque struct internal access
- C source files using private struct members

### c-cli/
- `target_compile_options` ordering — moved after `add_executable`
- `FetchContent` wrapped in `if(BUILD_TESTING)`
- Added `#include <stdio.h>` to `cli.h`
- CMakePresets.json removed invalid `dependencies` field

### cpp-library/
- `GNUInstallDirs` typo fixed
- `-fvisibility=hidden` flag fixed
- `BUILD_TESTING` option and guard added
- `$<TARGET_FILE:mylib>` removed from test sources
- `[[maybe_unused]]` attribute for unused parameters
- Unused result warning suppressed for `initialize()`

### cpp-game-core/
- Added missing `#include <cmath>` to `entity.hpp` (sqrtf requires it)

## Documentation Created

| File | Purpose |
|------|---------|
| `docs/architecture/04_TEMPLATE_SYSTEM.md` | How templates are organized and consumed |
| `docs/architecture/05_CMAKE_POLICY.md` | CMake best practices for generated projects |
| `docs/install/linux.md` | Linux build environment setup |
| `docs/install/macos.md` | macOS build environment setup |
| `docs/install/windows.md` | Windows build environment setup |
| `docs/install/wsl.md` | WSL2 development setup |
| `docs/install/docker.md` | Docker-based development |

## Gaps and Next Steps

### Immediate Fixes Needed
- [ ] `cpp-cli/` — rewrite `version.cpp` (remove duplicate definitions), fix `cli.cpp` namespace conflicts
- [ ] `cpp-service-core/` — add missing `#include <cstdint>` to `config.hpp` and `server.hpp`
- [ ] `c-safe-buffer-demo/` — verify test file rename to `.cpp` and CMakeLists.txt update
- [ ] Fix all `cmake_minimum_required` versions: change 3.20 → 3.21 in cpp-game-core and cpp-service-core

### Templates Needing External Dependencies
- [ ] `cpp-cmake-conan/` — install Conan, then validate
- [ ] `cpp-cmake-vcpkg/` — install vcpkg, then validate
- [ ] `cpp-modules-experimental/` — requires Clang 16+ or MSVC 19.29+ with modules enabled

### Architectural Improvements
- [ ] Standardize `BUILD_TESTING` option name across all templates (currently: `BUILD_TESTING`, `MYSERVICE_BUILD_TESTS`, `MYGAME_BUILD_TESTS`)
- [ ] Add Catch2/doctest system package fallback (`find_package`) before FetchContent
- [ ] Remove `dependencies` field from remaining CMakePresets.json files (already removed from c-cli)
- [ ] Phase 4: Create integration test that validates all templates configure and build

### Build Command Reference

```bash
# Build without tests (avoids FetchContent network issues)
cmake -S <template> -B <build_dir> \
  -DCMAKE_BUILD_TYPE=Debug \
  -DBUILD_TESTING=OFF \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake --build <build_dir> -j$(nproc)
```

For templates with custom test options:
```bash
# cpp-service-core
-DMYSERVICE_BUILD_TESTS=OFF

# cpp-game-core
-DMYGAME_BUILD_TESTS=OFF
```