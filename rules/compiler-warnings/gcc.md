# GCC Warning Configuration

GCC warning flags for C and C++ projects.

## Essential Warnings

### MVP Default (All Platforms)

```makefile
CFLAGS += -Wall -Wextra -Wpedantic -Werror
CXXFLAGS += -Wall -Wextra -Wpedantic -Werror
```

### C-Specific

```makefile
CFLAGS += -Wstrict-prototypes -Wmissing-prototypes
```

## Warning Categories

### Wall - Basic Warnings

```
-Waddress           - non-boolean comparison
-Warray-bounds      - array bounds
-Wbool-compare      - boolean in comparisons
-Wchar-subscripts   - char as array index
-Wcomment           - comment nesting
-Wduplicate-decl-specifier  - duplicate const/volatile
-Wenum-compare      - enum comparison
-Wformat            - printf/scanf format
-Wimplicit-function-declaration - missing prototypes
-Wimplicit-int      - implicit int return
-Winitialize-static - uninitialized static
-Wmain              - suspicious main signature
-Wnonnull           - nonnull passed as null
-Wnoreturn          - function marked noreturn but returns
-Wnot-string-compare - wrong comparison (strncmp without third arg)
-Wold-style-declaration - old-style declaration
-Wreturn-type       - missing return
-Wsequence-point    - undefined order of operations
-Wsign-compare      - signed/unsigned comparison
-Wstrict-prototypes - missing prototype
-Wswitch           - switch without case/default
-Wtrigraphs         - trigraphs
-Wtype-limits       - comparison always true/false
-Wunused            - unused variables/functions
-Wunused-function   - unused static function
-Wunused-label      - unused label
-Wunused-parameter  - unused parameter
-Wunused-value      - unused result
-Wunused-variable  - unused local variable
```

### Wextra - Additional Warnings

```
-Walloc-zero        - allocation with zero size
-Wargument-outside   - argument before variadic
-Warray-bounds      - array bounds (enhanced)
-Wbind-at-load      - _Atomic on variable
-Wbool-operation    - boolean with bitwise
-Wclobbered         - clobbered variables
-Wempty-body        - empty body in if/else/for
-Wenum-compare      - different enums in comparison
-Wformat-overflow   - format overflow
-Wformat-truncation - format truncation
-Wformat-zero-length - zero-length format
-Wignored-qualifiers - ignored qualifiers
-Wimplicit-fallthrough - missing break
-Wint-in-bool-context - int in bool context
-Wint-compare       - pointer vs integer
-Wmemset-elt-size   - memset element size
-Wmemset-transposed-args - memset args transposed
-Wmissing-attribute - missing attribute
-Wmultistatement-macros - multiple statements in macro
-Wnarrowing        - narrowing conversion
-Wnested-externs   - extern in function body
-Wnull-dereference  - potential null dereference
-Wopenmp-simd      - simd directives
-Wordered-compare  - pointer vs integer
-Wplacement-new    - placement new
-Wpmf-conversions  - pointer-to-member conversions
-Wrange-loop-construct - range loop copy
-Wredundant-decls  - redundant declarations
-Wreorder          - constructor order
-Wrestructured      - restructured in for loop
-Wsequence-point    - undefined order
-Wsizeof-array-argument - sizeof on array argument
-Wsizeof-pointer-memaccess - size of pointer/memory
-Wstrict-aliasing  - strict aliasing violations
-Wstringop-overflow - stringop overflow
-Wsuggest-attribute=const/pure - pure/const functions
-Wswitch-default   - switch without default
-Wswitch-enum      - switch on enum without default
-Wtautological-compare - tautological compare
-Wtrampolines      - trampolines for nested functions
-Wtype-limits      - type limited comparison
-Wunion-compare    - union comparison
-Wunused-but-set-parameter - unused but set parameter
-Wunused-but-set-variable - unused but set variable
-Wunused-const-variable - unused const variable
-Wvector-operations Performance - vector operations
-Wvla-parameter     - variable length array
-Wwrite-strings    - string literals const
```

## Production Strict

### Maximum Warnings (GCC)

```makefile
CFLAGS += -Wall -Wextra -Wpedantic -Wconversion -Werror
CXXFLAGS += -Wall -Wextra -Wpedantic -Wconversion -Werror
```

### Additional Security Flags

```makefile
# Stack protection
CFLAGS += -fstack-protector-strong -fstack-clash-protection

# Fortify
CFLAGS += -D_FORTIFY_SOURCE=2 -O2

# Position independent
CFLAGS += -fPIE -pie

# RELRO
LDFLAGS += -Wl,-z,relro,-z,now
```

## C23 / C++20 Features

```makefile
# Enable newest standard warnings
CFLAGS += -std=c17 -Wc23-c2x-compat
CXXFLAGS += -std=c++20 -Wc++20-extensions
```

## Suppressions

```makefile
# Known harmless warnings
CFLAGS += -Wno-unused-function  # Intentionally unused static functions
CFLAGS += -Wno-format-contains-nul  # Format contains embedded NUL
```

## Example Patterns

### Good: Complete Function Declarations

```c
// GOOD: Proper function prototypes
int process_data(const uint8_t* buffer, size_t size, int* result);
void cleanup(void);

// GOOD: Correct main signature
int main(int argc, char* argv[]);
```

### Bad: Missing or Incomplete Declarations

```c
// BAD: Implicit int return
process(data, size);  // Should have prototype

// BAD: Missing void in prototype
int func();  // In C, this means unknown params, not no params
```

## Environment Variables

```bash
# Treat specific warnings as errors
GCC_TREAT_WARNINGS_AS_ERRORS="-Werror"

# Disable specific warnings
GCC_SUPPRESS_WARNINGS="-Wno-unused-but-set-variable"
```

## Clang Compatibility

Most GCC warnings work with Clang. Exceptions:
- `-Wzero-length-bounds` is GCC-only
- `-Wduplicated-bcond` is Clang-only
- `-Wframe-larger-than` syntax differs slightly