// Prompt definitions for CForge Kit MCP server

import { z } from 'zod';
import {
  PromptNameSchema,
  CreateProjectPromptArgsSchema,
  ReviewProjectPromptArgsSchema,
  ModernizeCppPromptArgsSchema,
  HardenCProjectPromptArgsSchema,
  DesignApiPromptArgsSchema,
  DesignCppLibraryPromptArgsSchema,
  ExplainCompilerErrorPromptArgsSchema,
  CreateCMakeProjectPromptArgsSchema,
} from '../schemas/index.js';

export interface PromptDefinition {
  name: string;
  description: string;
  inputSchema: z.ZodType<unknown>;
  getPrompt: (args: unknown) => string;
}

// Prompt templates
const PROMPTS: Record<string, { description: string; template: (args: Record<string, unknown>) => string }> = {
  create_c_project: {
    description: 'Create a new C project with proper structure, build system, and testing',
    template: (args) => `# Create C Project Prompt

## Context
You are building a C project using CForge Kit best practices.

## Project Details
- **Project Name**: ${args.projectName}
- **Type**: ${args.projectType}
- **Language**: C

## Steps

### 1. Read Skill Files
Read \`skills/c/system-prompt.md\` for C conventions, then \`skills/c/01_Project_Startup.md\` for scaffolding.

### 2. Determine Build System
Based on project type:
- Library or multi-module → CMake
- Single file or simple project → Makefile

### 3. Create Project Structure
\`\`\`
${args.projectName}/
├── src/
│   └── main.c
├── include/
│   └── ${args.projectName}/
├── tests/
├── CMakeLists.txt  # or Makefile
├── .clang-format
├── .clang-tidy
└── README.md
\`\`\`

### 4. Implement with Quality Standards
- C17 standard (default)
- Strict warnings: \`-Wall -Wextra -Wpedantic -Werror\`
- All code must compile without errors

### 5. Testing Setup
Choose appropriate framework:
- Unity (embedded/simple)
- Check (POSIX)
- CMocka (cross-platform)

## Output Requirements
1. Complete project structure with all necessary files
2. Working build configuration
3. Basic test infrastructure
4. README with build instructions`,
  },

  create_cpp_project: {
    description: 'Create a new C++ project with CMake, testing, and modern C++ practices',
    template: (args) => `# Create C++ Project Prompt

## Context
You are building a C++ project using CForge Kit best practices.

## Project Details
- **Project Name**: ${args.projectName}
- **Type**: ${args.projectType}
- **Language**: C++ (C++17 default)

## Steps

### 1. Read Skill Files
Read \`skills/cpp/system-prompt.md\` for C++ conventions, then \`skills/cpp/01_Project_Startup.md\` for scaffolding.

### 2. Build System: CMake
CMake is the default for C++ projects. Minimum version 3.16.

### 3. Create Project Structure
\`\`\`
${args.projectName}/
├── src/
├── include/
│   └── ${args.projectName}/
├── tests/
├── cmake/
├── CMakeLists.txt
├── CMakePresets.json
├── .clang-format
├── .clang-tidy
└── README.md
\`\`\`

### 4. C++ Standard
- **Default**: C++17
- Use C++20 only with explicit request AND compiler validation

### 5. Quality Standards
- Smart pointers required (no raw new/delete)
- RAII for all resource management
- Strict warnings with \`-Werror\` in CI

### 6. Testing Setup
Choose framework:
- Catch2 (header-only, BDD style)
- GoogleTest (feature-rich)
- doctest (header-only, fast)

## Output Requirements
1. Complete CMake-based project
2. Modern C++17 code with RAII
3. Test infrastructure
4. compile_commands.json enabled`,
  },

  review_c_project: {
    description: 'Perform comprehensive C code review for safety, portability, and quality',
    template: (args) => `# Review C Project Prompt

## Context
Review the C project at: ${args.projectPath}

## Review Checklist

### 1. Safety (see \`skills/c/safety-checklist.md\`)
- [ ] Buffer overflow: scan all strcpy, strcat, sprintf, memcpy
- [ ] Integer overflow: check all arithmetic with size_t
- [ ] Null pointer: verify all public function inputs
- [ ] Use-after-free: check all free() calls
- [ ] Thread safety: check all global state access

### 2. Portability
- [ ] POSIX functions abstracted for cross-platform
- [ ] Windows constraints documented
- [ ] No hardcoded paths

### 3. Build System
- [ ] Proper warning flags: \`-Wall -Wextra -Wpedantic -Werror\`
- [ ] compile_commands.json generated
- [ ] Test target works

### 4. Code Quality
- [ ] Self-contained headers with #pragma once
- [ ] No pseudocode or TODO without placeholder
- [ ] Error handling on all failure paths

## Output Format
\`\`\`json
{
  "findings": [
    {
      "file": "path/to/file.c",
      "line": 42,
      "severity": "high|medium|low",
      "category": "buffer-overflow|integer-overflow|null-pointer|...",
      "description": "...",
      "recommendation": "..."
    }
  ],
  "summary": "...",
  "riskAssessment": "low|medium|high"
}
\`\`\``,
  },

  review_cpp_project: {
    description: 'Perform comprehensive C++ code review for memory safety, RAII, and modern C++ practices',
    template: (args) => `# Review C++ Project Prompt

## Context
Review the C++ project at: ${args.projectPath}

## Review Checklist

### 1. Memory Safety (see \`skills/cpp/safety-checklist.md\`)
- [ ] No raw new/delete (use smart pointers)
- [ ] No use-after-free (check object lifetimes)
- [ ] No double-free
- [ ] All members initialized in constructors

### 2. RAII Compliance
- [ ] All resources acquired in constructor
- [ ] All resources released in destructor
- [ ] No throwing destructors (noexcept)

### 3. Modern C++ Practices
- [ ] Smart pointers: unique_ptr, shared_ptr
- [ ] std::optional for optional values
- [ ] std::variant for discriminated unions
- [ ] Range-based for loops
- [ ] Constexpr where applicable

### 4. Thread Safety
- [ ] Shared mutable state protected
- [ ] Deadlock-free lock ordering
- [ ] Correct memory ordering

### 5. Standard Library Usage
- [ ] std:: over boost:: where available
- [ ] Correct container selection
- [ ] No manual memory management

## Output Format
\`\`\`json
{
  "findings": [...],
  "summary": "...",
  "riskAssessment": "low|medium|high"
}
\`\`\``,
  },

  modernize_cpp_project: {
    description: 'Modernize C++ project to current standards (C++17/20)',
    template: (args) => `# Modernize C++ Project Prompt

## Context
Modernize the C++ project at: ${args.projectPath}
Target standard: ${args.targetStandard}

## Modernization Steps

### 1. Pre-Modernization Analysis
- Inventory current C++ standard and features used
- Identify feature macros (\`__cplusplus\`)
- Check compiler support for target standard

### 2. Core Guidelines Compliance
Run \`clang-tidy\` with modernization checks:
\`\`\`bash
clang-tidy -checks='modernize-*' src/*.cpp
\`\`\`

### 3. Common Modernizations

#### Smart Pointers (C++11)
\`\`\`cpp
// Before: raw pointer
Widget* w = new Widget(args);

// After: smart pointer
auto w = std::make_unique<Widget>(args);
\`\`\`

#### nullptr (C++11)
\`\`\`cpp
// Before
Foo* ptr = NULL;

// After
Foo* ptr = nullptr;
\`\`\`

#### auto (C++11)
\`\`\`cpp
// Before
std::vector<std::string>::const_iterator it = vec.begin();

// After
auto it = vec.begin();
\`\`\`

#### Range-based for (C++11)
\`\`\`cpp
// Before
for (auto it = vec.begin(); it != vec.end(); ++it) { ... }

// After
for (const auto& item : vec) { ... }
\`\`\`

#### std::optional (C++17)
\`\`\`cpp
// Before: sentinel values
int findIndex(const std::string& s); // returns -1 if not found

// After: optional
std::optional<size_t> findIndex(const std::string& s);
\`\`\`

#### std::variant (C++17)
\`\`\`cpp
// Before: union or inheritance
struct Value { int type; union { int i; std::string s; }; };

// After: variant
using Value = std::variant<int, std::string>;
\`\`\`

### 4. Deprecation Removal
- Remove \`auto_ptr\` (removed in C++17)
- Remove \`std::uncaught_exceptions\` (use \`std::uncaught_exceptions()\`)
- Remove \`register\` keyword (deprecated)

### 5. Testing
After modernization:
\`\`\`bash
cmake -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_STANDARD=${args.targetStandard}
cmake --build build
ctest --test-dir build
\`\`\`

## Validation
All tests must pass with target standard. Report any breaking changes.`,
  },

  harden_c_project: {
    description: 'Add security hardening to C project with sanitizers, FORTIFY, and safe defaults',
    template: (args) => `# Harden C Project Prompt

## Context
Add security hardening to: ${args.projectPath}

## Security Checklist

### 1. Compiler Hardening Flags
\`\`\`makefile
CFLAGS += -Wall -Wextra -Wpedantic -Werror
CFLAGS += -fstack-protector-strong  # Stack protection
CFLAGS += -D_FORTIFY_SOURCE=2       # Buffer overflow detection
CFLAGS += -fPIE -pie                # Position independent executable
CFLAGS += -Wl,-z,relro,-z,now       # Full RELRO
\`\`\`

### 2. Sanitizers (for testing)
\`\`\`bash
# AddressSanitizer
gcc -fsanitize=address -g -O1 program.c -o program

# UndefinedBehaviorSanitizer
gcc -fsanitize=undefined -g -O1 program.c -o program
\`\`\`

### 3. Input Validation
- Validate all external input at API boundary
- Use safe string functions: snprintf, strncpy, strncat
- Check all malloc/calloc return values

### 4. Safety Functions
\`\`\`c
// Safe integer handling
#include <stdckdint.h>  // C23

bool ckd_add(size_t* result, size_t a, size_t b);
bool ckd_mul(size_t* result, size_t a, size_t b);
\`\`\`

### 5. Static Analysis
\`\`\`bash
# clang-tidy
clang-tidy -checks='*' src/*.c

# cppcheck
cppcheck --enable=all --std=c11 src/
\`\`\`

### 6. Security Review (see \`skills/c/safety-checklist.md\`)
- Buffer overflow: all bounds checking
- Integer overflow: safe arithmetic
- Null pointers: validation at API boundaries
- Use-after-free: pointer invalidation
- Thread safety: mutex/atomic for shared state

## Output
1. Updated build configuration with hardening flags
2. List of security changes made
3. How to test with sanitizers`,
  },

  design_c_api: {
    description: 'Design a type-safe C API with proper error handling and documentation',
    template: (args) => `# Design C API Prompt

## Context
Design a C library API for: ${args.projectName}
Style: ${args.apiStyle}

## API Design Principles

### 1. Error Handling
\`\`\`c
// Always return error codes, never exit()
int function_with_error(obj** out) {
    if (!out) return EINVAL;
    // ... work ...
    *out = result;
    return 0;  // 0 = success
}

// For optional output
int optional_output(obj** out) {
    if (!out) return 0;  // OK to pass NULL
    // ... work ...
    *out = result;
    return 0;
}
\`\`\`

### 2. Opaque Types (${args.apiStyle === 'opaque' ? 'required' : 'recommended'})
\`\`\`c
//.h
typedef struct MyObj MyObj;  // Opaque forward declaration

MyObj* myobj_create(void);
void myobj_destroy(MyObj* obj);
int myobj_operation(MyObj* obj, int param);

//.c
struct MyObj {
    // ... private data ...
};
\`\`\`

### 3. Handle-Based API (alternative)
\`\`\`c
// For C-compatible handle semantics
typedef void* MyHandle;

MyHandle create_object(void);
int destroy_object(MyHandle handle);  // Returns error
int object_operation(MyHandle handle, int param);
\`\`\`

### 4. Memory Management Contract
\`\`\`c
// Ownership transfer
typedef struct {
    char* data;      // Owned by struct
    size_t size;
} OwnedBuffer;

OwnedBuffer create_buffer(void);  // Caller owns returned struct
void free_buffer(OwnedBuffer* buf);  // Frees internals, not struct

char* buffer_data(OwnedBuffer* buf);  // Returns owned pointer, caller must free
\`\`\`

### 5. Thread Safety Annotations
\`\`\`c
// Document thread safety in headers
typedef struct {
    pthread_mutex_t mutex;
    // ...
} ThreadSafeObj;

/*
 * Thread Safety: REQUIRES_LOCK(obj->mutex)
 */
int thread_safe_op(ThreadSafeObj* obj, int param);
\`\`\`

## Documentation Requirements
1. Doxygen-style comments for all public functions
2. Error code meanings
3. Memory ownership contract
4. Thread safety guarantees
5. Example usage

## Output
1. Header file with complete API declarations
2. Implementation stubs (TODO where logic goes)
3. Usage example
4. Error code documentation`,
  },

  design_cpp_library: {
    description: 'Design a modern C++ library with RAII, templates, and STL compliance',
    template: (args) => `# Design C++ Library Prompt

## Context
Design a C++ library for: ${args.projectName}
Type: ${args.libraryType}

## Design Principles

### 1. RAII (Non-Negotiable)
\`\`\`cpp
class ResourceHolder {
    std::unique_ptr<Resource> res_;
    std::vector<char> buffer_;
public:
    ResourceHolder() : res_(std::make_unique<Resource>()) {}
    // Automatic cleanup via destructors
};
\`\`\`

### 2. No Raw Pointers for Ownership
\`\`\`cpp
// Ownership: use smart pointers
std::unique_ptr<Widget> createWidget();
std::shared_ptr<Cache> createCache();

// Non-owning: use pointers or references
void processWidget(Widget& w);  // Reference for non-owning
Widget* getWidget();            // Pointer for optional/nnullable
\`\`\`

### 3. Interface Classes
\`\`\`cpp
class IWidget {
public:
    virtual ~IWidget() = default;
    virtual void operation() = 0;
    virtual int query() const = 0;
};
\`\`\`

### 4. Value Semantics Where Possible
\`\`\`cpp
// Return by value (copy elision guaranteed)
std::string formatName(const std::string& first, const std::string& last) {
    return first + " " + last;  // No copies in C++17+
}

// Use std::span for arrays
void process(const std::span<int>& data);
\`\`\`

### 5. Template Design
\`\`\`cpp
// Concepts (C++20) or SFINAE (C++17)
template<typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

template<Numeric T>
T add(T a, T b) { return a + b; }
\`\`\`

## Library Structure

### Header-Only (${args.libraryType === 'header-only' ? 'required' : 'alternative'})
\`\`\`
include/
└── mylib/
    ├── mylib.hpp       // Single header
    └── detail/         // Implementation details
\`\`\`

### Compiled Library
\`\`\`
include/
├── mylib/
│   ├── mylib.hpp
│   └── mylib_fwd.hpp
src/
└── mylib.cpp
libmylib.a
\`\`\`

## Output
1. Complete header design
2. Implementation structure
3. CMakeLists.txt for library target
4. Test structure
5. Usage examples`,
  },

  explain_compiler_error: {
    description: 'Explain compiler/linker errors and propose fixes',
    template: (args) => `# Explain Compiler Error

## Error Message
\`\`\`
${args.errorMessage}
\`\`\`

${args.compiler ? `**Compiler**: ${args.compiler}` : ''}
${args.language ? `**Language**: ${args.language}` : ''}

## Analysis

### Step 1: Identify Error Type
- **Syntax error**: Missing semicolon, parentheses, braces
- **Type error**: Wrong type for operation
- **Linker error**: Undefined reference, multiple definition
- **Header error**: Missing include, cyclic dependency

### Step 2: Root Cause Analysis
Examine the error message carefully. The line number may point to:
- The actual error location
- A downstream effect (e.g., missing semicolon causes subsequent errors)

### Step 3: Explanation
Provide:
1. What the error means in plain language
2. Why it occurs (code-level explanation)
3. The fix with before/after code

### Step 4: Prevention
Suggest how to avoid similar errors in the future.

## Output Format
\`\`\`markdown
## Error Explanation

**Type**: syntax-error|type-error|linker-error|...

**What it means**:
[Plain-language explanation]

**Root cause**:
[Code-level explanation]

**Fix**:
\`\`\`${args.language || 'cpp'}
// Before
[broken code]

// After
[fixed code]
\`\`\`

**Prevention**:
[How to avoid this error]
\`\`\``,
  },

  create_cmake_project: {
    description: 'Create a CMake-based project with modern CMake best practices',
    template: (args) => `# Create CMake Project Prompt

## Context
Create a CMake project: ${args.projectName}
Type: ${args.projectType}
Language: ${args.language}

## Modern CMake Principles

### 1. Target-Based Configuration
\`\`\`cmake
# WRONG - Global state
include_directories(\${CMAKE_SOURCE_DIR}/include)
link_libraries(mylib)
add_definitions(-DDEBUG)

# CORRECT - Target-based
target_include_directories(myapp PUBLIC
    \$<BUILD_INTERFACE:\${CMAKE_CURRENT_SOURCE_DIR}/include>
    \$<INSTALL_INTERFACE:include>
)
target_link_libraries(myapp PUBLIC mylib)
target_compile_definitions(myapp PRIVATE DEBUG=1)
\`\`\`

### 2. Policy Compliance
\`\`\`cmake
cmake_minimum_required(VERSION 3.21)

# CMP0091: MSVC runtime as cache variable
# CMP0099: Fails if dependency has wrong CXX_STANDARD
# CMP0102: find_package uses NO_POLICY_VERSION if available
\`\`\`

### 3. C/C++ Standard
\`\`\`cmake
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
\`\`\`

## Project Structure
\`\`\`
${args.projectName}/
├── CMakeLists.txt
├── CMakePresets.json
├── cmake/
│   └── StandardSettings.cmake  # Reusable settings
├── src/
├── include/
├── tests/
├── docs/
└── README.md
\`\`\`

## CMakePresets.json
\`\`\`json
{
    "version": 6,
    "configurePresets": [
        { "name": "debug", "binaryDir": "build/debug", "cacheVariables": { "CMAKE_BUILD_TYPE": "Debug" } },
        { "name": "release", "binaryDir": "build/release", "cacheVariables": { "CMAKE_BUILD_TYPE": "Release" } },
        { "name": "asan", "inherits": "debug", "cacheVariables": { "ENABLE_ASAN": "ON" } }
    ],
    "buildPresets": [
        { "name": "debug", "configurePreset": "debug" },
        { "name": "release", "configurePreset": "release" }
    ]
}
\`\`\`

## Testing Integration
\`\`\`cmake
include(CTest)
enable_testing()

add_executable(test_mylib tests/test_mylib.cpp)
target_link_libraries(test_mylib PRIVATE mylib Catch2::Catch2)
catch_discover_tests(test_mylib)
\`\`\`

## Output
1. Complete CMakeLists.txt structure
2. CMakePresets.json with standard presets
3. Helper cmake files for reusable settings
4. Test integration
5. Installation rules`,
  },
};

export function getPrompt(name: string, args: Record<string, unknown> = {}): { description: string; template: string } | null {
  const prompt = PROMPTS[name];
  if (!prompt) return null;

  return {
    description: prompt.description,
    template: prompt.template(args),
  };
}

export function listPrompts(): Array<{ name: string; description: string }> {
  return Object.entries(PROMPTS).map(([name, data]) => ({
    name,
    description: data.description,
  }));
}

export function validatePromptArgs(name: string, args: unknown): { success: true; args: Record<string, unknown> } | { success: false; error: string } {
  const schemaMap: Record<string, z.ZodType<unknown>> = {
    create_c_project: CreateProjectPromptArgsSchema,
    create_cpp_project: CreateProjectPromptArgsSchema,
    review_c_project: ReviewProjectPromptArgsSchema,
    review_cpp_project: ReviewProjectPromptArgsSchema,
    modernize_cpp_project: ModernizeCppPromptArgsSchema,
    harden_c_project: HardenCProjectPromptArgsSchema,
    design_c_api: DesignApiPromptArgsSchema,
    design_cpp_library: DesignCppLibraryPromptArgsSchema,
    explain_compiler_error: ExplainCompilerErrorPromptArgsSchema,
    create_cmake_project: CreateCMakeProjectPromptArgsSchema,
  };

  const schema = schemaMap[name];
  if (!schema) {
    return { success: false, error: `Unknown prompt: ${name}` };
  }

  const result = schema.safeParse(args);
  if (!result.success) {
    return { success: false, error: result.error.message };
  }

  return { success: true, args: result.data as Record<string, unknown> };
}