// Resource handlers for cfk:// URIs

import { readFileSync, readdirSync, existsSync } from 'fs';
import { join, resolve } from 'path';
import { z } from 'zod';
import { ResourceUriSchema } from '../schemas/index.js';

const SKILLS_DIR = resolve(process.cwd(), 'skills');
const TEMPLATES_DIR = resolve(process.cwd(), 'templates');
const DOCS_DIR = resolve(process.cwd(), 'docs');
const RULES_DIR = resolve(process.cwd(), 'rules');

// Resource URI to file path mapping
const RESOURCE_MAP: Record<z.infer<typeof ResourceUriSchema>, string | null> = {
  'cfk://skills/c/system': join(SKILLS_DIR, 'c/system-prompt.md'),
  'cfk://skills/cpp/system': join(SKILLS_DIR, 'cpp/system-prompt.md'),
  'cfk://skills/c/safety-checklist': join(SKILLS_DIR, 'c/safety-checklist.md'),
  'cfk://skills/cpp/safety-checklist': join(SKILLS_DIR, 'cpp/safety-checklist.md'),
  'cfk://templates/index': null, // Generated dynamically
  'cfk://rules/clang-format': join(RULES_DIR, 'clang-format/README.md'),
  'cfk://rules/clang-tidy': join(RULES_DIR, 'clang-tidy/README.md'),
  'cfk://rules/cppcheck': join(RULES_DIR, 'cppcheck/README.md'),
  'cfk://rules/include-what-you-use': join(RULES_DIR, 'include-what-you-use/README.md'),
  'cfk://rules/sanitizers': join(RULES_DIR, 'sanitizers/README.md'),
  'cfk://rules/compiler-warnings': join(RULES_DIR, 'compiler-warnings/README.md'),
  'cfk://rules/secure-c': join(RULES_DIR, 'secure-c/README.md'),
  'cfk://rules/secure-cpp': join(RULES_DIR, 'secure-cpp/README.md'),
  'cfk://architecture/decision-tree': join(DOCS_DIR, 'architecture/decision-tree.md'),
  'cfk://architecture/07_RULE_PACKS_AND_QUALITY_GATES': join(DOCS_DIR, 'architecture/07_RULE_PACKS_AND_QUALITY_GATES.md'),
};

// Templates index - lists all available templates
function generateTemplatesIndex(): string {
  const templates: string[] = [];

  if (existsSync(TEMPLATES_DIR)) {
    const items = readdirSync(TEMPLATES_DIR);
    for (const item of items) {
      const templatePath = join(TEMPLATES_DIR, item);
      const stat = readdirSync(templatePath, { withFileTypes: true });
      const files = stat.filter(f => f.isFile()).map(f => f.name);
      templates.push(`- **${item}**: ${files.join(', ')}`);
    }
  }

  return `# CForge Kit Templates\n\n${templates.join('\n')}\n`;
}

// Decision tree - project type to toolchain mapping
const DECISION_TREE_CONTENT = `# Architecture Decision Tree

## Project Type → Toolchain Decision

### 1. What is the project type?

**C Library** (pure C, no C++):
- Size ≤ 5 source files → Makefile (see \`c/system-prompt.md\`)
- Size > 5 source files or cross-platform → CMake
- Embedded/bare-metal → Custom Makefile or CMake with embedded profiles

**C++ Library**:
- Header-only → CMake with INTERFACE library
- Single compiled module → CMake
- Multi-module enterprise → CMake with submodules

**C++ Application**:
- CLI tool → CMake + CLI11 or cxxopts
- Service/Daemon → CMake + framework (Boost, POCO)
- Game → Custom Makefile or CMake with game-specific profiles

### 2. What are the target platforms?

| Platform | C Toolchain | C++ Toolchain |
|----------|------------|--------------|
| Linux | GCC, Clang | GCC, Clang, CMake |
| macOS | Clang | Clang, Xcode, CMake |
| Windows | MSVC, MinGW | MSVC, MinGW, CMake |
| Embedded | ARM-GCC, LLVM | LLVM for ARM |
| WASM | Emscripten | Emscripten, CMake |

### 3. What are the constraints?

- **No dynamic allocation** → Embedded profile, \`#define EMBEDDED_NO_HEAP\`
- **No exceptions** (C++) → \`-fno-exceptions\`, \`noexcept\` everywhere
- **No RTTI** (C++) → \`-fno-rtti\`
- **Single-threaded** → Document thread safety requirements
- **Minimal deps** → Header-only libraries, vendoring

### 4. Dependency Management

| Manager | Use Case | C | C++ |
|---------|----------|---|-----|
| None | No external deps | ✓ | ✓ |
| pkg-config | System libs (linux) | ✓ | ✓ |
| CMake FetchContent | Vendored deps | | ✓ |
| Conan | C/C++ packages | ✓ | ✓ |
| vcpkg | C/C++ packages | | ✓ |
| CPM | CMake packages | | ✓ |

### 5. Testing Framework

| Language | Framework | Use Case |
|----------|-----------|----------|
| C | Unity | Simple, embedded |
| C | Check | Modular, POSIX |
| C | CMocka | Modular, cross-platform |
| C++ | GoogleTest | Feature-rich |
| C++ | Catch2 | Header-only, BDD |
| C++ | doctest | Header-only, fast |
`;

// Clang-tidy rules summary
const CLANG_TIDY_CONTENT = `# Clang-Tidy Rules Summary

## Essential Checks

### modernize-*
- \`modernize-use-nullptr\` - Use \`nullptr\` instead of \`NULL\`
- \`modernize-use-emplace\` - Use \`emplace\` instead of \`push_back\`
- \`modernize-use-std-numbers\` - Use \`std::numbers\` (C++20)
- \`modernize-use-transparent-operators\` - Use transparent operators

### performance-*
- \`performance-avoid-binding-passthrough\` - Avoid binding temporary
- \`performance-enum-size\` - Enum size optimization
- \`performance-faster-string-find\` - Use \`string_view::find\`
- \`performance-for-range-copy\` - Copy vs const-ref in range-for
- \`performance-implicit-cast-in-loop\` - Implicit cast in loop
- \`performance-inefficient-algorithm\` - Use STL algorithms
- \`performance-inefficient-vector-operation\` - Reserve before push_back
- \`performance-move-const-arg\` - Move on non-const
- \`performance-noexcept-move-constructor\` - Mark move constructor noexcept
- \`performance-type-promotion-in-math-fn\` - Type promotion in math
- \`performance-unnecessary-copy-initialization\` - Unnecessary copy

### readability-*
- \`readability-avoid-const-params-in-decls\` - No const in declarations
- \`readability-container-const-pointer\` - Const pointer in containers
- \`readability-container-size-pointer\` - Size check before data()
- \`readability-deleted-default\` - Mark defaulted functions
- \`readability-identifier-naming\` - Naming conventions
- \`readability-implicit-bool-conversion\` - Implicit bool conversion
- \`readability-misleading-indentation\` - Misleading indentation
- \`readability-misplaced-const\` - Const misplaced
- \`readability-non-const-parameter\` - Non-const pointer/reference
- \`readability-redundant-access-specifiers\` - Redundant access specifiers
- \`readability-redundant-initializer-list\` - Redundant initializer list
- \`readability-redundant-string-init\` - Redundant string init
- \`readability-suspicious-call-argument\` - Suspicious argument
- \`readability-uniqueptr-delete-release\` - unique_ptr patterns

### cppcoreguidelines-*
- \`cppcoreguidelines-avoid-goto\` - Avoid goto
- \`cppcoreguidelines-avoid-magic-numbers\` - No magic numbers
- \`cppcoreguidelines-explicit-virtual-destructor\` - Virtual destructor
- \`cppcoreguidelines-interfaces-global-init\` - Global init
- \`cppcoreguidelines-macro-usage\` - Macro usage
- \`cppcoreguidelines-no-malloc\` - No malloc
- \`cppcoreguidelines-non-private-member\` - Non-private members
- \`cppcoreguidelines-pro-type-const-cast\` - No const_cast
- \`cppcoreguidelines-pro-type-cstyle-cast\` - No C-style cast
- \`cppcoreguidelines-pro-type-member-init\` - Member initialization
- \`cppcoreguidelines-pro-type-reinterpret-cast\` - No reinterpret_cast
- \`cppcoreguidelines-pro-type-static-cast-downcast\` - Static cast
- \`cppcoreguidelines-slicing\` - No slicing
- \`cppcoreguidelines-special-member-functions\` - Special members

## Recommended Configuration

\`\`\`yaml
Checks: >
  clang-diagnostic-*,
  clang-analyzer-*,
  cppcoreguidelines-*,
  modernize-*,
  performance-*,
  readability-*,
  -modernize-use-trailing-return-type,
  -cppcoreguidelines-avoid-magic-numbers,
  -cppcoreguidelines-pro-type-reinterpret-cast
\`\`\`
`;

// Sanitizers reference
const SANITIZERS_CONTENT = `# Sanitizers Reference

## AddressSanitizer (ASan)

**Purpose:** Memory errors (buffer overflow, use-after-free, double-free, leaks)

\`\`\`bash
# GCC/Clang
gcc -fsanitize=address -g -O1 program.c -o program
clang++ -fsanitize=address -g -O1 program.cpp -o program

# CMake
target_compile_options(myapp PRIVATE -fsanitize=address)
target_link_options(myapp PRIVATE -fsanitize=address)
\`\`\`

**Detects:**
- Out-of-bounds accesses (heap, stack, global)
- Use-after-free
- Double-free
- Memory leaks

## UndefinedBehaviorSanitizer (UBSan)

**Purpose:** Undefined behavior (signed overflow, null deref, invalid cast)

\`\`\`bash
gcc -fsanitize=undefined -g -O1 program.c -o program
clang++ -fsanitize=undefined -g -O1 program.cpp -o program
\`\`\`

**Checks:**
- \`-fsanitize=undefined\` (all UB)
- \`-fsanitize=null\` (null dereference)
- \`-fsanitize=integer\` (integer overflow)
- \`-fsanitize=alignment\` (alignment issues)
- \`-fsanitize=vptr\` (invalid type conversion)

## ThreadSanitizer (TSan)

**Purpose:** Data races and thread safety issues

\`\`\`bash
clang++ -fsanitize=thread -g -O1 program.cpp -o program
\`\`\`

**Note:** TSan is compile-time only, cannot be added to already-compiled binaries.

## MemorySanitizer (MSan)

**Purpose:** Use of uninitialized memory

\`\`\`bash
# Clang only
clang++ -fsanitize=memory -g -O1 program.cpp -o program
\`\`\`

**Note:** Requires Clang. MSan-instrumented code must be compiled with MSan.

## LeakSanitizer (LSan)

**Purpose:** Memory leak detection (included in ASan)

\`\`\`bash
# Run with leak detection explicitly
./program                    # ASan includes LSan
ASAN_OPTIONS=detect_leaks=1 ./program
ASAN_OPTIONS=detect_leaks=0 ./program  # Disable leak detection
\`\`\`

## Combined Sanitizers

\`\`\`bash
# Multiple sanitizers (Clang)
clang++ -fsanitize=address,undefined -g -O1 program.cpp -o program

# All sanitizers (Clang)
clang++ -fsanitize=address,undefined,thread,memory -g -O1 program.cpp -o program
\`\`\`

## CMake Integration

\`\`\`cmake
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(ENABLE_TSAN "Enable ThreadSanitizer" OFF)

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

if(ENABLE_UBSAN)
    add_compile_options(-fsanitize=undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=undefined)
endif()

if(ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
endif()
\`\`\`

## Suppressions

For known issues in dependencies, create a suppression file:

\`\`\`
# asan_suppressions.txt
leak:libc.so
leak:libstdc++
\`\`\`

\`\`\`bash
ASAN_OPTIONS=suppressions=asan_suppressions.txt ./program
\`\`\`
`;

export interface ResourceContent {
  uri: string;
  content: string;
  mimeType: string;
}

export function getResource(uri: string): ResourceContent | null {
  // Handle dynamic content
  if (uri === 'cfk://templates/index') {
    return {
      uri,
      content: generateTemplatesIndex(),
      mimeType: 'text/markdown',
    };
  }

  if (uri === 'cfk://architecture/decision-tree') {
    return {
      uri,
      content: DECISION_TREE_CONTENT,
      mimeType: 'text/markdown',
    };
  }

  if (uri === 'cfk://rules/clang-tidy') {
    return {
      uri,
      content: CLANG_TIDY_CONTENT,
      mimeType: 'text/markdown',
    };
  }

  if (uri === 'cfk://rules/sanitizers') {
    return {
      uri,
      content: SANITIZERS_CONTENT,
      mimeType: 'text/markdown',
    };
  }

  // Validate URI
  const parseResult = ResourceUriSchema.safeParse(uri);
  if (!parseResult.success) {
    return null;
  }

  const filePath = RESOURCE_MAP[parseResult.data];
  if (!filePath || !existsSync(filePath)) {
    return null;
  }

  try {
    const content = readFileSync(filePath, 'utf-8');
    return {
      uri,
      content,
      mimeType: 'text/markdown',
    };
  } catch {
    return null;
  }
}

export function listResources(): Array<{ uri: string; mimeType: string }> {
  return [
    { uri: 'cfk://skills/c/system', mimeType: 'text/markdown' },
    { uri: 'cfk://skills/cpp/system', mimeType: 'text/markdown' },
    { uri: 'cfk://skills/c/safety-checklist', mimeType: 'text/markdown' },
    { uri: 'cfk://skills/cpp/safety-checklist', mimeType: 'text/markdown' },
    { uri: 'cfk://templates/index', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/clang-format', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/clang-tidy', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/cppcheck', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/include-what-you-use', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/sanitizers', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/compiler-warnings', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/secure-c', mimeType: 'text/markdown' },
    { uri: 'cfk://rules/secure-cpp', mimeType: 'text/markdown' },
    { uri: 'cfk://architecture/decision-tree', mimeType: 'text/markdown' },
    { uri: 'cfk://architecture/07_RULE_PACKS_AND_QUALITY_GATES', mimeType: 'text/markdown' },
  ];
}