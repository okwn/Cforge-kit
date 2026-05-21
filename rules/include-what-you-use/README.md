# Include-What-You-Use (IWYU) Rule Packs for CForge Kit

IWYU ensures each file includes what it uses, reducing build dependencies and compilation times.

## Files

| File | Use Case |
|------|----------|
| `iwyu-guide.md` | Guide to IWYU usage and interpretation |
| `mappings.example.imp` | Example IWYU mapping file for libraries |

## Profiles

### MVP Default

Use IWYU for:
- New files in projects with existing IWYU configuration
- Refactoring sessions to identify unnecessary includes
- Header cleanup to reduce compilation dependencies

### Production Strict

Full IWYU adoption:
- All new code must pass IWYU
- `--transitive` analysis for comprehensive include cleanup
- Mapping files for all external dependencies

## Agent Instructions

### When to Apply
- **Refactoring**: Identify unused includes in modified files
- **Header optimization**: Reduce build dependencies
- **Library development**: Ensure clean public API includes

### How Strict to Be
- **MVP/dev**: Use `--noComments` to skip detailed annotations
- **CI gating**: Use `--check=*` with mapping files for third-party headers
- **Library**: Full IWYU with comprehensive mapping files

### What NOT to Auto-Fix
1. **IWYU pragmas**: Don't auto-remove `// IWYU pragma:` comments
2. **Conditional includes**: May be needed for platform-specific code
3. **Third-party headers**: Use mapping files, not direct fixes
4. **Export declarations**: Some includes may be needed for symbol visibility

### When to Ask for Human Review
1. **Circular dependencies**: IWYU may suggest breaking circular deps
2. **Forward declarations**: May change type relationships
3. **Template code**: Include patterns for templates can be complex
4. **Exported symbols**: Changes to public API includes

## Usage

```bash
# Basic IWYU check
include-what-you-use src/my_file.cpp 2>&1 | grep -v "^warning:"

# With mapping files
include-what-you-use -Xiwyu --mapping_file=mappings.imp src/my_file.cpp

# Generate mapping for unknown library
include-what-you-use -Xiwyu --print_public_frontend -Xiwyu --print_public_frontend > mylib.imp

# Full analysis with Clang
clang++ -std=c++17 -fsyntax-only -Xclang -add-plugin -Xclang iwyu -Xclang -plugin-arg-iwyu -Xclang -verbose src/file.cpp

# CI mode (ignore warnings, only errors)
include-what-you-use src/my_file.cpp 2>&1 | grep "error:" || echo "No IWYU errors"
```

## Mapping File Format

```imp
# For library 'mylib' which provides mylib.h
[
  { include: ['mylib.h'], symbol: ['MyClass'], internally_use: ['<utility>'] },
  { include: ['mylib/detail/base.h'], private_only: true },
]
```

## Common Fixes

```cpp
// BEFORE: Unnecessary include
#include "widget.h"
#include "helper.h"  // Only used in .cpp, not in header

// AFTER: IWYU removes unnecessary includes
#include "widget.h"  // Used in header
// helper.h moved to .cpp only
```