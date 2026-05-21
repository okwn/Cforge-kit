# Cross-Platform Warning Map

Maps equivalent warnings across GCC, Clang, and MSVC.

## Warning Equivalents Table

| Category | GCC | Clang | MSVC |
|----------|-----|-------|------|
| **Basic** | | | |
| All warnings | `-Wall` | `-Wall` | `/W3` |
| Extra warnings | `-Wextra` | `-Wextra` | `/W4` |
| Pedantic | `-Wpedantic` | `-Wpedantic` | `/permissive-` |
| Warnings as errors | `-Werror` | `-Werror` | `/WX` |
| **Conversions** | | | |
| Implicit conversion | `-Wconversion` | `-Wconversion` | `/W4` (on by default) |
| Sign compare | `-Wsign-compare` | `-Wsign-compare` | (enabled at /W3) |
| Narrowing | `-Wnarrowing` | `-Wnarrowing` | (enabled at /W3) |
| **Functions** | | | |
| Missing prototypes | `-Wimplicit-function-declaration` | `-Wimplicit-function-declaration` | `/W3` |
| Strict prototypes | `-Wstrict-prototypes` | `-Wstrict-prototypes` | N/A |
| Non-return functions | `-Wnoreturn` | `-Wnoreturn` | `/W3` |
| **Memory/Safety** | | | |
| Stack protection | `-fstack-protector` | `-fstack-protector` | `/GS` |
| Bounds checking | (built-in) | (built-in) | `/GS` |
| **Null** | | | |
| Null dereference | `-Wnonnull` | `-Wnull` | `/W4` |
| **Uninitialized** | | | |
| Uninit variables | `-Wuninitialized` | `-Wuninitialized` | `/W4` |
| **Format** | | | |
| Format strings | `-Wformat` | `-Wformat` | (enabled at /W3) |
| **Deprecated** | | | |
| Deprecated functions | `-Wdeprecated-declarations` | `-Wdeprecated-declarations` | (enabled at /W3) |

## CMake Cross-Platform Warning Setup

```cmake
# Cross-platform compiler flags
if(MSVC)
    # MSVC
    add_compile_options(
        /W3
        /permissive-
        /WX-
    )
else()
    # GCC or Clang
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()
```

## Warning Compatibility Matrix

### Common Denominator (All Platforms)

```cmake
if(MSVC)
    add_compile_options(/W3 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()
```

### Strict Mode

```cmake
if(MSVC)
    add_compile_options(/W4 /WX /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror -Wconversion)
endif()
```

## C/C++ Language Standard Warnings

| Feature | GCC | Clang | MSVC |
|---------|-----|-------|------|
| C17 | `-std=c17` | `-std=c17` | `/std:c17` |
| C99 | `-std=c99` | `-std=c99` | `/std:c99` |
| C++17 | `-std=c++17` | `-std=c++17` | `/std:c++17` |
| C++20 | `-std=c++20` | `-std=c++20` | `/std:c++20` |

## Specific Warnings

### Implicit Fallthrough (C++17/20 switch)

| Compiler | Flag |
|----------|------|
| GCC 7+ | `-Wimplicit-fallthrough` |
| Clang 4+ | `-Wimplicit-fallthrough` |
| MSVC | `/W4` (C++17 scoped enums: on by default) |

### Empty Body in Loop/If

| Compiler | Flag |
|----------|------|
| GCC | `-Wempty-body` |
| Clang | `-Wempty-body` |
| MSVC | (enabled at /W3) |

### Unused Variables

| Compiler | Flag |
|----------|------|
| GCC | `-Wunused-variable` |
| Clang | `-Wunused-variable` |
| MSVC | `/W4` (C4100: unreferenced formal parameter) |

### Missing Return

| Compiler | Flag |
|----------|------|
| GCC | `-Wreturn-type` |
| Clang | `-Wreturn-type` |
| MSVC | (enabled at /W3) |

## Platform-Specific Notes

### GCC-Specific Warnings
- `-Wformat-overflow` - format string overflow
- `-Wformat-truncation` - format truncation
- `-Wstringop-overflow` - string operation overflow
- `-Warray-bounds` - array bounds checking

### Clang-Specific Warnings
- `-Weverything` - all warnings (very strict)
- `-Wdocumentation` - documentation comments
- `-Wweak-vtables` - weak vtables (C++)

### MSVC-Specific Warnings
- `/permissive-` - strict conformance mode
- `/W4` - highest warning level without /Wall
- `/Wall` - all warnings (may include third-party)

## Suppression Equivalents

| Purpose | GCC | Clang | MSVC |
|---------|-----|-------|------|
| Disable specific warning | `-Wno-xxx` | `-Wno-xxx` | `/wdxxxx` |
| Treat as error | `-Werror=xxx` | `-Werror=xxx` | `/WXxxxx` |

## Example: Equivalent Configurations

### MVP Configuration

```makefile
# GCC/Clang
CFLAGS += -Wall -Wextra -Wpedantic

# MSVC
CFLAGS += /W3 /permissive-
```

### Production Configuration

```makefile
# GCC/Clang
CFLAGS += -Wall -Wextra -Wpedantic -Werror -Wconversion

# MSVC
CFLAGS += /W4 /WX /permissive-
```

### Library Configuration

```makefile
# GCC/Clang
CFLAGS += -Wall -Wextra -Wpedantic -Werror -Wconversion

# MSVC
CFLAGS += /W4 /WX /permissive-
```