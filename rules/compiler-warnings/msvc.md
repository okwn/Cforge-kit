# MSVC Warning Configuration

MSVC warning flags for C and C++ projects on Windows.

## Warning Levels

### W0 - Disable All
```makefile
# No warnings
CFLAGS += /W0
```

### W1 - Default Warnings
```makefile
# Default warnings - minimal
CFLAGS += /W1
```

### W2 - Higher Warnings
```makefile
# Additional warnings
CFLAGS += /W2
```

### W3 - High Warnings (MVP Default)
```makefile
# Recommended warning level
CFLAGS += /W3
```

### W4 - All Warnings
```makefile
# All warnings including questionable ones
CFLAGS += /W4
```

### Wall - All Warnings
```makefile
# Enable all warnings (Clang-style)
CFLAGS += /Wall
```

## Essential Warnings

### Recommended Set

```makefile
# Standard warning flags
CFLAGS += /W3
CFLAGS += /WX-           # Warnings as errors (disabled for now)
CFLAGS += /permissive-   # Strict conformance mode

CXXFLAGS += /W3
CXXFLAGS += /WX-         # Disabled - too many warnings in standard headers
CXXFLAGS += /permissive- # Strict conformance mode
```

### Strict Set (Production)

```makefile
CFLAGS += /W4
CFLAGS += /WX            # Treat warnings as errors
CFLAGS += /permissive-   # Strict mode

CXXFLAGS += /W4
CXXFLAGS += /WX          # Treat warnings as errors
CXXFLAGS += /permissive-
```

## MSVC-Specific Warnings

### Recommended

```
/W3
  4100 - unreferenced formal parameter
  4127 - conditional expression is constant
  4242 - 'identifier': conversion from 'type1' to 'type2', possible loss of data
  4244 - 'operation': conversion from 'type1' to 'type2', possible loss of data
  4255 - 'function': function type assumed '__cdecl'
  4263 - 'function': member function does not override any base class virtual function
  4264 - 'virtual_function': no override; function hidden
  4265 - 'class': class has virtual functions, but destructor is not virtual
  4266 - 'function': no override found for 'virtual_function'
  4267 - 'var': conversion from 'size_t' to 'type', possible loss of data
  4302 - 'type cast': truncation from 'type1' to 'type2'
  4311 - 'variable': pointer truncation from 'type' to 'type'
  4312 - 'operation': conversion from 'type1' to 'type2' of greater size
  4351 - elements of array will be default initialized
  4355 - 'this': used in base member initializer list
  4373 - 'virtual_function': virtual function override; previous versions differed
  4388 - 'variable': signed/unsigned mismatch
  4512 - 'class': assignment operator could not be generated
  4514 - unreferenced inline function has been removed
  4584 - 'class': base class 'class' is already marked as virtual
  4619 - /W4 has been changed to include more warnings
  4625 - 'class': base class copy constructor is not accessible
  4626 - 'class': base class assignment operator is not accessible
  4640 - 'object': construction of local static object is not thread safe
  4668 - 'symbol' is not defined as a preprocessor macro, replacing with '0'
  4686 - 'function': cannot be inlined during debugging
  4688 - 'expression': evaluation result contains a 'type'
  4702 - unreachable code
  4706 - assignment within conditional expression
  4710 - function not inlined
  4711 - function selected for automatic inlining
  4800 - forcing value to bool 'true' or 'false'
  4820 - 'class': 'N' bytes padding added after data member
  4996 - 'function': was declared deprecated
```

### Security-Safe Windows

```makefile
# Security-aware compilation
CFLAGS += /W3
CFLAGS += /sdl          # Enable additional security checks
CFLAGS += /GS          # Buffer security check
CFLAGS += /guard:cf    # Control flow guard
```

## Warning Disable Patterns

```makefile
# Disable specific warnings
CFLAGS += /wd4100    # unreferenced formal parameter
CFLAGS += /wd4127    # conditional expression is constant
CFLAGS += /wd4242    # conversion with possible data loss
CFLAGS += /wd4244    # conversion with possible data loss
CFLAGS += /wd4255    # assumed __cdecl
CFLAGS += /wd4388    # signed/unsigned mismatch
CFLAGS += /wd4514    # unreferenced inline function removed

CXXFLAGS += /wd4514  # unreferenced inline function removed
CXXFLAGS += /wd4625  # base class copy constructor inaccessible
CXXFLAGS += /wd4626  # base class assignment operator inaccessible
```

## Example Patterns

### Good: Proper Type Conversions

```cpp
// GOOD: Explicit casts to avoid conversion warnings
void process(uint32_t value) {
    uint64_t large = static_cast<uint64_t>(value);
}

// GOOD: Proper buffer sizes
void copy_data(char* dest, size_t dest_size, const char* src) {
    if (dest_size == 0) return;
    size_t len = strnlen(src, dest_size);
    memcpy(dest, src, len);
}
```

### Bad: Silent Conversions

```cpp
// BAD: Implicit conversion may truncate
void process(int value) {
    uint16_t small = value;  // Warning: possible data loss
}

// BAD: Mismatched types in comparison
void check(int* ptr) {
    if (ptr != (int*)0) {  // Warning: pointer conversion
        // ...
    }
}
```

## SDL (Security Development Lifecycle)

```makefile
# Enable SDL checks (implies /W4)
CFLAGS += /sdl
CFLAGS += /GS
CFLAGS += /guard:cf

# Additional security
CFLAGS += /DYNAMICBASE       # ASLR
CFLAGS += /HIGHENTROPYVA     # 64-bit ASLR
```

## C++ Exception Handling

```makefile
# Exception handling
CXXFLAGS += /EHsc    # Standard C++ exception handling
CXXFLAGS += /EHs     # C++ exception handling
CXXFLAGS += /EHa     # Asynchronous exception handling
```

## Concurrency

```makefile
# Concurrency Runtime
CXXFLAGS += /await    # Resumable functions
CXXFLAGS += /Concurrency -  # Concurrency safety
```

## Note on /Wall

`/Wall` enables many warnings from system headers and third-party code. It is often too noisy for practical use. Use `/W4` with targeted disables instead.