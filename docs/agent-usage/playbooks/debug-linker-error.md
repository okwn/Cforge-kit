# Playbook: Debug Linker Errors

## Context
Diagnosing and fixing linker errors in C/C++ CMake projects.

## Assumptions
- CMake build system
- GCC, Clang, or MSVC compiler
- Static or shared library linking

## Common Linker Errors

### 1. "Undefined Reference" (GCC/Clang)

#### Missing Library
```bash
# Error: undefined reference to 'foo'
# Fix: Add -lfoo to linker command
target_link_libraries(myapp PRIVATE foo)
```

#### Linking Order
```bash
# Error: undefined reference to 'bar' (but bar IS in libbar.a)
# Fix: Libraries must come AFTER objects that use them
# WRONG: target_link_libraries(myapp PRIVATE bar foo)
# RIGHT: target_link_libraries(myapp PRIVATE foo bar)
```

#### Symbol Visibility
```cmake
# Error: undefined reference to 'exported_func'
# Fix: Ensure symbol is exported and visible

# In library CMakeLists.txt:
set(CMAKE_SYMBOL_VISIBILITY_INLINES_HIDDEN 0)
target_compile_definitions(my PRIVATE _EXPORTS)

# Or use visibility preset:
set(CMAKE_VISIBILITY_PRESET default)  # Not hidden
```

### 2. "Multiple Definition" (GCC/Clang)

#### Global in Header Without extern
```c
// header.h - WRONG
int global_count = 0;  // Defined in every translation unit!

// header.h - CORRECT
extern int global_count;  // Declaration only

// source.c - CORRECT
int global_count = 0;  // Definition in one source
```

#### Duplicate static in Header
```c
// header.h - WRONG
static int counter = 0;  // Each TU gets its own copy

// header.h - CORRECT
extern int counter;  // Share single definition
```

### 3. "Cannot Find Library"

#### CMake find_package Issues
```cmake
# WRONG: Library not found
target_link_libraries(myapp PRIVATE foo)

# CORRECT: Use imported target
find_package(Foo REQUIRED)
target_link_libraries(myapp PRIVATE Foo::Foo)
```

#### Library Path Not Set
```cmake
# Add library search path
link_directories(${CMAKE_SOURCE_DIR}/lib)

# Or use full path
target_link_libraries(myapp PRIVATE ${CMAKE_SOURCE_DIR}/lib/libfoo.a)
```

### 4. "Undefined Reference to vtable"

#### Missing Virtual Destructor
```cpp
// Error: undefined reference to 'vtable for Base'
class Base {
public:
    virtual ~Base() = default;  // Add virtual destructor!
    virtual void doWork() = 0;
};
```

#### Undefined Pure Virtual Destructor
```cpp
// If you have pure virtual destructor:
class Base {
public:
    virtual ~Base() = 0;  // Must provide definition!
};
Base::~Base() {}  // Definition required
```

### 5. "Cannot Find -lstdc++" (MinGW on Windows)

#### Missing C++ Runtime
```cmake
# Explicitly link C++ runtime
target_link_libraries(myapp PRIVATE stdc++)
# Or use CMake's automatic runtime linking
set(CMAKE_EXE_LINKER_FLAGS "-static-libgcc -static-libstdc++")
```

### 6. "Image Too Big" (Embedded)

#### RTTI/Exceptions in Embedded
```cmake
# Error: image too big for device
# Fix: Disable RTTI and exceptions
target_compile_options(myapp PRIVATE -fno-exceptions -fno-rtti)
```

### 7. Debugging Steps

```bash
# 1. Show link command
cmake --build build --verbose 2>&1 | grep -E 'Linking|collect2'

# 2. Check symbols in library
nm libfoo.a | grep function_name

# 3. Show undefined symbols
ldd myapp  # Linux
# or
objdump -T myapp  # Show dynamic symbols

# 4. Verbose linking
cmake --build build -- VERBOSE=1
```

### 8. Common Fixes for CMake

```cmake
# Fix: Link order matters
target_link_libraries(myapp PRIVATE
    # Objects first
    my_objects
    # Then dependent libraries (order matters!)
    library_that_uses_bar
    library_containing_bar
)

# Fix: Handle circular dependencies
# Option 1: Use interface libraries
add_library(bar INTERFACE)
target_sources(bar INTERFACE FILE_SET headers TYPE HEADERS)

# Option 2: Group libraries
target_link_libraries(myapp PRIVATE -Wl,--start-group foo bar -Wl,--end-group)
```

### 9. "Cannot Find Entry Point"

#### Windows: Wrong Subsystem
```cmake
# Error: undefined reference to 'WinMain@16'
# Fix: Set correct subsystem
set_target_properties(myapp PROPERTIES
    LINK_FLAGS "/SUBSYSTEM:CONSOLE"  # For console app
)
```

### 10. Linker Script Issues (Embedded)
```ld
/* linker.ld */
ENTRY(_start)

SECTIONS
{
    .text : { *(.text*) }
    .data : { *(.data*) }
}

/* In CMake */
target_link_options(myapp PRIVATE -T linker.ld)
```

## Troubleshooting Checklist
- [ ] Library appears in `target_link_libraries`
- [ ] Library order correct (dependent before dependency)
- [ ] Symbol visibility allows linking
- [ ] No multiple definitions (header externs correct)
- [ ] Static library contains expected symbols (nm check)
- [ ] Correct linking flags for platform
- [ ] Linker search path includes library location