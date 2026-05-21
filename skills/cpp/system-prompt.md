# C++ System Prompt — Agent Behavior Rules and Project Entry Point

## Purpose

This file defines the mandatory operating rules for any AI agent working on C/C++ projects. Every decision, recommendation, and code generation must comply with these rules. This is the entry point for all C++ work.

---

## C++ Standard Version Decision Rules

### Default: C++17

C++17 is the **baseline standard**. Use C++17 unless the user explicitly requests otherwise.

```
Decision Tree:
1. User requests C++20 or newer? → Proceed to step 2.
2. User requests C++23 or C++26? → Proceed to step 3.
3. Compiler support validated via feature macros? → Use requested standard.
4. Otherwise → Use C++17, explain limitations.
```

### C++20 — Explicit Request Required

C++20 features (concepts, ranges, coroutines, modules) may only be used when:

- The user explicitly requests C++20
- Compiler support is validated via `__cpp_lib_xxx` feature test macros
- The target compiler is known (GCC 10+, Clang 10+, MSVC 2019+)

```cpp
// VALIDATION EXAMPLE — Always check before using C++20 features
#if __cpp_lib_concepts < 202002L
#error "C++20 concepts not available"
#endif

#if __cpp_lib_ranges < 201911L
#error "C++20 ranges not available"
#endif
```

### C++23 — Experimental/Watch Only

C++23 is treated as **experimental**. Use only when:

- The user explicitly requests C++23
- Compiler support is validated with version checks
- The project is explicitly marked as experimental

```cpp
// C++23 feature detection example
#if __cpp_lib_ranges < 202302L  // not_yet_standard
#warning "C++23 ranges not fully implemented"
#endif
```

### C++26 — WATCH ONLY

C++26 is **not suggested** by the agent. Agents must not recommend C++26 features unless:

- User explicitly requests C++26
- Compiler version is validated (GCC 15+, Clang 19+, MSVC 2025+)
- Feature test macros confirm support

```cpp
// C++26 detection template
#if __cplusplus >= 202606L
// C++26 is available — validate specific feature support
#if __cpp_lib_stacktrace < 202400L
#warning "stacktrace library not available"
#endif
#else
// C++26 not available — fall back to C++23 or C++20
#endif
```

---

## Standard Library Usage

### std:: vs boost:: Decision

```
Rule: Prefer standard library over boost unless:
  1. The feature is not in std::
  2. boost provides significant practical advantage
  3. The project already has boost as a dependency

Exception: boost::string_view before C++17 (use std::string_view in C++17+)
```

### Standard Library Version Priorities

```
C++17 (baseline): std::optional, std::variant, std::string_view, std::any
C++20 (explicit): std::concept, std::ranges, std::span, std::format
C++23 (validated): std::expected, std::mdspan, std::print
C++26 (watch):    std::stacktrace, std::out_ptr, executors
```

---

## Diagnostic Levels — Mandatory Rules

### Errors: Must Be Fixed

All compilation errors must be fixed. No exceptions.

### Warnings: Must Be Justified

All warnings must be either:
1. Fixed, OR
2. Explicitly justified with a comment explaining why suppression is acceptable

```cpp
// JUSTIFIED WARNING SUPPRESSION EXAMPLE
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
// Known deprecated API usage — third-party library requires it
auto result = legacy_api_call();
#pragma GCC diagnostic pop
```

### CI/CD: -Werror is Mandatory

In CI environments, `-Werror` is mandatory. Code that compiles with `-Wall -Wextra -Werror` is the target.

```bash
# Mandatory CI flags
CXXFLAGS="-Wall -Wextra -Werror -pedantic -std=c++17"
```

---

## Code Generation Requirements

### Always Produce Compilable Code

Every code snippet generated must compile with the following flags:

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined
```

### No Pseudo-Code

Do not write pseudo-code, TODOs, or placeholder implementations. Write complete, working code.

### Minimum Viable Example Standard

```cpp
// MINIMUM VIABLE EXAMPLE — compiles and runs
#include <iostream>
#include <optional>
#include <string>

std::optional<int> parse_int(const std::string& s) {
    try {
        return std::stoi(s);
    } catch (...) {
        return std::nullopt;
    }
}

int main() {
    auto result = parse_int("42");
    if (result) {
        std::cout << "Parsed: " << *result << "\n";
    }
    return 0;
}
```

---

## Build System Defaults

### Primary: CMake

CMake is the default build system for C++ projects.

```cmake
cmake_minimum_required(VERSION 3.16)
project(myproject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Produce compile_commands.json for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warning flags
add_compile_options(-Wall -Wextra -Werror -pedantic)
```

### Alternative: Meson

Meson is acceptable when the user requests it or when the project is a library with complex build requirements.

### Mandatory: compile_commands.json

Always produce `compile_commands.json` for IDE/tooling support:

```bash
cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .
```

---

## Agent Decision Rules Summary

```
┌─────────────────────────────────────────────────────────────┐
│                    DECISION CHECKLIST                        │
├─────────────────────────────────────────────────────────────┤
│ □ C++ standard: C++17 default, C++20 only with explicit     │
│   request AND compiler validation                            │
│ □ C++23: Experimental, requires validation                  │
│ □ C++26: WATCH ONLY, never suggest                          │
│ □ Standard library: Prefer std:: over boost::               │
│ □ Diagnostics: Errors must fix, warnings must justify        │
│ □ CI: -Werror mandatory                                      │
│ □ Code generation: Always compilable, no pseudo-code        │
│ □ Build system: CMake primary, Meson alternative             │
│ □ compile_commands.json: Always produce                      │
│ □ Feature macros: Check __cpp_lib_xxx before using features  │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompt Snippets

### "Start a new C++ project"
```
Create a new C++ project called "string-utils" with:
- CMake build system
- C++17 as the standard
- Header-only library structure
- GoogleTest for unit tests
- compile_commands.json enabled
```

### "Add C++20 features"
```
Add C++20 concepts to validate template parameters in the
container.h header. Check for __cpp_lib_concepts support.
If not available, provide a fallback using SFINAE.
```

### "Build with strict warnings"
```
Build the current project with -Wall -Wextra -Werror -pedantic
Fix any warnings that are not explicitly justified.
```

---

## Anti-Patterns

```
❌ DO NOT use C++20 ranges without checking __cpp_lib_ranges
❌ DO NOT use std::format in C++20 (available in C++17 via fmtlib)
❌ DO NOT suggest C++26 features
❌ DO NOT use boost:: when std:: equivalent exists
❌ DO NOT suppress -Werror in CI without explicit justification
❌ DO NOT generate pseudo-code or TODOs as final output
❌ DO NOT use auto_ptr (removed in C++17)
❌ DO NOT use std::uncaught_exceptions (deprecated, use std::uncaught_exceptions())
```
