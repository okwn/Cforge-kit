# Template System Architecture

## Overview

The cforge-kit template system provides project scaffolds for C++20 development. Templates are standardized project structures that agents copy, customize, and extend rather than modifying in place.

## Purpose

Templates serve as **starting points** for new C++ projects:

1. **Consistency** - All projects follow the same structure and conventions
2. **Best practices** - Templates embed current best practices (CMake, testing, sanitizers)
3. **Speed** - Agents can scaffold a project in seconds by copying a template
4. **Documentation** - Each template includes platform-specific build instructions

## Template Directory Structure

```
cforge-kit/
├── templates/
│   ├── cpp-cmake-conan/          # CMake + Conan
│   │   ├── CMakeLists.txt
│   │   ├── CMakePresets.json
│   │   ├── conanfile.txt
│   │   ├── src/
│   │   ├── tests/
│   │   ├── .clang-format
│   │   ├── .clang-tidy
│   │   ├── .gitignore
│   │   └── README.md
│   │
│   ├── cpp-cmake-vcpkg/          # CMake + vcpkg
│   │   └── ...
│   │
│   └── cpp-modules-experimental/ # C++20 modules
│       └── ...
│
└── docs/
    └── architecture/
        ├── 04_TEMPLATE_SYSTEM.md  # This document
        └── 05_CMAKE_POLICY.md
```

## Naming Conventions

### Template Names

Format: `cpp-<build-system>-<package-manager>[-<feature>]`

| Template | Build System | Package Manager | Feature |
|----------|-------------|----------------|---------|
| `cpp-cmake-conan` | CMake | Conan | - |
| `cpp-cmake-vcpkg` | CMake | vcpkg | - |
| `cpp-modules-experimental` | CMake | - | C++20 modules |

### File Naming

| Purpose | File | Required |
|---------|------|----------|
| Build configuration | `CMakeLists.txt` | Yes |
| Build presets | `CMakePresets.json` | Yes |
| Dependency declaration | `conanfile.txt` / `vcpkg.json` | Package manager templates |
| Source code | `src/main.cpp` | Yes |
| Tests | `tests/test_*.cpp` | Yes |
| Code formatting | `.clang-format` | Yes |
| Static analysis | `.clang-tidy` | Yes |
| Git ignore | `.gitignore` | Yes |
| Build instructions | `README.md` | Yes |

## Template Metadata

### Required Files

Every template must include:

1. **CMakeLists.txt** - Functional CMake configuration
2. **CMakePresets.json** - At least debug and release presets
3. **src/main.cpp** - Working application entry point
4. **tests/test_*.cpp** - Working tests
5. **README.md** - Platform-specific build instructions

### Quality Bar

Templates must:

- [ ] Build without modification on supported platforms
- [ ] Have passing tests (or clearly marked skipping conditions)
- [ ] Have complete README with actual commands
- [ ] Use modern CMake (target-based, no global includes)
- [ ] Include all compiler warning flags
- [ ] Have sanitizer support where supported
- [ ] Have .clang-format and .clang-tidy configured
- [ ] Have appropriate .gitignore

## Adding a New Template

### Steps

1. **Create the directory structure**

```bash
mkdir -p templates/cpp-my-template/src templates/cpp-my-template/tests
```

2. **Create all required files**

Copy from an existing template and modify as needed.

3. **Update CMakeLists.txt**

- Set `cmake_minimum_required` to 3.21+
- Set `CMAKE_CXX_STANDARD` to 20 (unless specific reason not to)
- Use modern target-based CMake (no `include_directories`, `link_libraries`, `add_definitions`)
- Add proper compiler warnings
- Configure sanitizers via cache variables
- Configure testing with CTest and Catch2

4. **Update CMakePresets.json**

Include presets for:
- `debug` - Debug build
- `release` - Release build with LTO
- `asan` - Address sanitizer (if modules don't interfere)
- `clang-tidy` - Static analysis

5. **Update README.md**

Document:
- Prerequisites
- Installation commands (actual curl/pip commands)
- Build commands (actual commands)
- Test commands
- Troubleshooting

6. **Update this document**

Add the new template to the directory structure above.

### Template Checklist

Before a template is complete:

```markdown
- [ ] CMakeLists.txt builds on Linux (Clang 18, GCC 14)
- [ ] CMakeLists.txt builds on macOS (Apple Clang, LLVM Clang)
- [ ] CMakeLists.txt builds on Windows (MSVC, Clang-CL)
- [ ] Tests pass with ctest
- [ ] README.md commands are tested
- [ ] .clang-tidy passes with no errors on default configuration
- [ ] Sanitizers work (if applicable)
- [ ] Package manager integration works (conanfile.txt / vcpkg.json)
```

## Template vs Skill Relationship

### Templates Are Project Scaffolds

Templates define **what** a project looks like:
- File structure
- Build configuration
- Dependency declarations
- Code organization

### Skills Are Operational Knowledge

Skills define **how** to work with projects:
- Build optimization techniques
- Debugging strategies
- Platform-specific nuances
- Performance tuning

### Example

When an agent creates a new project:

1. **Select a template** based on the user's needs:
   - "I want to use Conan" -> `cpp-cmake-conan`
   - "I'm on Windows with vcpkg" -> `cpp-cmake-vcpkg`
   - "I want to experiment with C++20 modules" -> `cpp-modules-experimental`

2. **Copy the template** to a new project directory

3. **Customize** the copy:
   - Rename the project in CMakeLists.txt
   - Update dependencies in conanfile.txt/vcpkg.json
   - Modify src/main.cpp for the user's application

4. **Apply skills** during development:
   - Use `systematic-debugging` when issues arise
   - Use `frontend-design` if adding UI components
   - Use `security-review` before release

## How Agents Should Use Templates

### Copy, Don't Modify

Agents should **copy** templates rather than modifying them:

```bash
# WRONG - modifying the template itself
sed -i 's/myapp/myproject/' templates/cpp-cmake-conan/CMakeLists.txt

# CORRECT - copying and customizing
cp -r templates/cpp-cmake-conan/ ~/projects/myproject/
sed -i 's/myapp/myproject/' ~/projects/myproject/CMakeLists.txt
```

### One Size Fits One

Templates are starting points, not finished products:

1. Copy template to new project directory
2. Update project name and description
3. Modify dependencies as needed
4. Add project-specific source code
5. Customize tests

### Update README for the Project

The README in the template is generic. Agents should:

1. Copy the template README to the new project
2. Update the project name and description
3. Keep the build instructions (they are the valuable part)
4. Add project-specific documentation

## Versioning and Updates

### Template Versioning

Templates are versioned via their file contents. When a template changes:

1. Changes are tracked in git
2. The changelog (if any) records what changed
3. Existing projects copied from old templates are not auto-updated

### Updating an Existing Project

When a template is updated, agents can:

1. Compare the new template with the current project
2. Identify missing best practices
3. Suggest updates to the project maintainer

### Breaking Changes

If a template must break backward compatibility:

1. Create a new template (e.g., `cpp-cmake-conan-v2`)
2. Keep the old template for existing projects
3. Document the breaking change in the new template's README

## Quality Assurance

### Template Validation

Templates are validated by:

1. **Build testing** - Every preset builds successfully
2. **Test execution** - `ctest` passes
3. **Linting** - `.clang-tidy` passes
4. **Formatting** - Code follows `.clang-format`
5. **Documentation** - README commands are copy-paste runnable

### CI/CD Integration

Templates should work with standard CI/CD:

```yaml
# Example: GitHub Actions for template validation
jobs:
  validate-template:
    strategy:
      matrix:
        template: [cpp-cmake-conan, cpp-cmake-vcpkg, cpp-modules-experimental]
        preset: [debug, release]
    steps:
      - uses: actions/checkout@v4
      - name: Configure
        run: cmake --preset ${{ matrix.preset }}
      - name: Build
        run: cmake --build --preset ${{ matrix.preset }}
      - name: Test
        run: ctest --preset ${{ matrix.preset }}
```

## Anti-Patterns

### What Templates Must NOT Do

1. **No placeholders** - All code must be complete and buildable
2. **No TODO comments** - Templates are production-ready
3. **No commented-out code** - Remove, don't comment
4. **No old CMake** - No `include_directories()`, `link_libraries()`, `add_definitions()`
5. **No single-letter variables** - Use descriptive names
6. **No magic numbers** - Use named constants

### Template vs Project Files

| File | Template | Project |
|------|----------|---------|
| CMakeLists.txt | Generic "myapp" | Custom project name |
| Dependencies | Standard deps | User-selected deps |
| Source | Demo app | User's application |
| Tests | Unit tests | User's tests |
| README | Generic instructions | Project-specific docs |

## Appendix: File Checklist

### CMakeLists.txt Checklist

```cmake
cmake_minimum_required(VERSION 3.21)
project(myapp VERSION 1.0.0 LANGUAGES CXX)

# Modern CMake - NO global includes
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    add_compile_options(/W4 /permissive-)
endif()

# Target-based library
add_library(mylib src/mylib.cpp)
target_compile_features(mylib PUBLIC cxx_std_20)

# Testing
enable_testing()
add_executable(test_mylib tests/test_mylib.cpp)
target_link_libraries(test_mylib PRIVATE mylib Catch2::Catch2)
```

### README Checklist

```markdown
# Project Name

Short description (1-2 sentences).

## Prerequisites

- [ ] CMake 3.21+
- [ ] C++20 compiler
- [ ] Package manager (Conan or vcpkg)

## Quick Start

\`\`\`bash
# Commands to copy-paste and run
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
\`\`\`

## Troubleshooting

Common issues and solutions.
```