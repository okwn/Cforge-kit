# Include-What-You-Use Guide for CForge Kit

## Overview

Include-What-You-Use (IWYU) is a Clang-based tool that analyzes #includes and ensures each file includes what it uses, and nothing more. This reduces compilation dependencies and improves build times.

## Core Principle

> Every `#include` should be necessary. If a symbol (type, function, macro) is used, its definition must be included. If it's not used, the include should be removed.

## Good Patterns

### 1. Include in Header What's Needed in Header

```cpp
// widget.h - GOOD: includes what's used in declaration
#ifndef WIDGET_H
#define WIDGET_H

#include <string>      // std::string used in signature
#include "fwd.h"       // Forward declaration, not full definition

class Widget {
public:
    explicit Widget(std::string name);  // needs <string>
    void render();  // needs forward decl only
private:
    std::string name_;
    Impl* impl_;    // Opaque pointer, forward decl sufficient
};

#endif
```

### 2. Private Includes in .cpp File

```cpp
// widget.cpp - GOOD: includes implementation details here
#include "widget.h"
#include "renderer.h"   // Used only in implementation
#include <algorithm>     // std::max for algorithm

void Widget::render() {
    renderer_.draw(impl_, std::max(0, 100));
}
```

### 3. Use Forward Declarions

```cpp
// GOOD: Forward declaration when only pointers/references
class Renderer;  // Forward declaration

void draw(const Renderer& renderer);  // Pointer/reference only

// BAD: Unnecessary include
#include "renderer.h"  // Full definition not needed
```

### 4. IWYU Pragma for Exports

```cpp
// widget.h - IWYU pragma to guide the tool
#ifndef WIDGET_H
#define WIDGET_H

#include "export.h"  // IWYU pragma: keep for export

// IWYU pragma: forward declare
// class Renderer;  // Commented: IWYU prefers actual forward decl

class Widget {
    // ...
};

#endif

// IWYU pragma: export special
// IWYU pragma: export "widget.h"
```

## Bad Patterns

### 1. Missing Required Include

```cpp
// BAD: Declaration needs <string> but it's not included
class Widget {
public:
    explicit Widget(std::string name);  // Needs <string>
    std::string getName() const;        // Needs <string>
};
// If <string> not included, compilation may fail
```

### 2. Unnecessary Include

```cpp
// BAD: Includes heavy header not used in this file
#include "heavy_dependency.h"  // Only used in .cpp, not header

class Widget {
    // This class doesn't use heavy_dependency at all
};
```

### 3. Indirect Includes

```cpp
// BAD: Relies on transitive includes
#include "a.h"  // a.h includes b.h which defines needed type
// Type is available but transitively - fragile

// GOOD: Direct include of what you use
#include "b.h"  // Directly include definition
```

## IWYU Output Interpretation

### "X.h is included but Y.h is not"

You need to add `#include "Y.h"` because you use symbols from it.

### "X.h is included but not needed"

Remove `#include "X.h"` - the file doesn't use symbols from it.

### "[export] symbol Y used in header requires X.h"

The header needs to include X.h to export symbols correctly.

## Mapping Files

For third-party libraries, create mapping files to guide IWYU:

```imp
[
  # std::vector always needs <vector>
  { include: ['<vector>'], symbol: ['vector'] },

  # mylib uses std::string internally
  { include: ['mylib.h'], symbol: ['MyClass'], internally_use: ['<string>'] },

  # Private implementation details
  { include: ['mylib/detail/base.h'], private_only: true },
]
```

## CI Integration

```bash
#!/bin/bash
# iwyu-check.sh - CI integration for IWYU

set -e

for file in src/*.cpp src/*.h; do
    echo "Checking $file..."
    include-what-you-use -Xiwyu --mapping_file=rules/include-what-you-use/mappings.example.imp "$file" 2>&1 || true
done | grep -E "(error:|warning:)" | head -20

if [ ${PIPESTATUS[0]} -ne 0 ]; then
    echo "IWYU found issues"
    exit 1
fi
```

## Configuration

Add to CMakeLists.txt:

```cmake
find_program(IWYU NAMES include-what-you-use)
if(IWYU)
    set(IWYU_FLAGS "-Xiwyu --mapping_file=${CMAKE_SOURCE_DIR}/rules/include-what-you-use/mappings.example.imp")
endif()
```