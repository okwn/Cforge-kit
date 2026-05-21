# Clang Warning Configuration

Clang warning flags for C and C++ projects.

## Essential Warnings

### MVP Default

```makefile
CFLAGS += -Wall -Wextra -Wpedantic -Werror
CXXFLAGS += -Wall -Wextra -Wpedantic -Werror
```

### Clang-Specific

```makefile
# More aggressive warnings
CFLAGS += -Weverything -Werror
CXXFLAGS += -Weverything -Werror

# Disable noisy ones
CFLAGS += -Wno-documentation -Wno-weak-vtables -Wno-old-style-cast
CXXFLAGS += -Wno-documentation -Wno-weak-vtables -Wno-old-style-cast
```

## Warning Categories

### Wall Equivalent

```
-Waddress
-Warray-bounds
-Warray-bounds-pointer
-Wbinary-literal
-Wbool-compare
-Wbuiltin-macro-redefined
-Wc++-compat           # C in C++ mode warnings
-Wchar-subscripts
-Wcomment
-Wconditional-uninitialized
-Wconstant-logical-operand
-Wconversion
-Wdelete-incomplete
-Wdiv-by-zero
-Wduplicate-decl-specifier
-Wduplicate-method-ivars
-Wempty-body
-Wenum-compare
-Wexit-time-destructors
-Wformat
-Wformat-contains-nul
-Wformat-extra-args
-Wformat-insufficient-args
-Wformat-non-iso
-Wformat-security
-Wformat-y2k
-Wfree-nonheap-object
-Wglobal-constructors
-Wgnu-designator
-Widiomatic-parentheses
-Wif-select
-Wimplicit-atomic-properties
-Wimplicit-conversion
-Wimplicit-fallthrough
-Winfinite-recursion
-Winit-self
-Winline
-Wint-conversion
-Wint-to-pointer-cast
-Wint-to-void-pointer-cast
-Wmissing-field-initializers
-Wmissing-noreturn
-Wmissing-prototypes
-Wmissing-selector
-Wmissing-template-args
-Wmulti-level-pointers
-Wnarrowing
-Wnested-externs
-Wnon-literal-null-conversion
-Wnull-character
-Wnullable-to-nonnull-conversion
-Wordered-compare-function-pointers
-Wout-of-line-declaration
-Woverflow
-Wpadded
-Wparentheses
-Wpointer-arith
-Wpointer-bool-conversion
-Wpointer-compare
-Wpointer-to-int-cast
-Wpointer-to-int-conversion
-Wpragmas
-Wprotocol
-Wreadonly-setter-pattern
-Wreturn-type
-Wselector
-Wself-assign
-Wself-assign-field
-Wsemicolon-before-method-body
-Wsequence-point
-Wsentinel
-Wshorten-64-to-32
-Wsign-compare
-Wsign-conversion
-Wsizeof-array-argument
-Wsizeof-pointer-memaccess
-Wstatic-in-inline
-Wstrict-prototypes
-Strict-prototypes
-Wswitch
-Wsync-nand
-Wtautological-bitwise-compare
-Wtrigraphs
-Wtype-limits
-Wunannotated-frame
-Wuninitialized
-Wunknown-pragmas
-Wunreachable-code
-Wunused-comma
-Wunused-function
-Wunused-label
-Wunused-parameter
-Wunused-property-ivar
-Wunused-result
-Wunused-value
-Wunused-variable
-Wunused-volatile-bits
-Wvarargs
-Wvarargs
-Wvariable-length
-Wvisibility
-Wvla
-Wvoluntary-git-move
-Wweak-vtables
-Wwrite-strings
```

### Wextra (Clang-specific)

```
-Wambiguous-member-template
-Wbind-at-load
-Wc99-designator
-Wc++20-extensions
-Wc11-designator
-Wcall-to-std-move
-Wcannot-config-fpmath
-Wcomma
-Wcomplex-component-init
-Wconsumed
-Wctad-maybe-unsupported
-Wcustom-atomic-properties
-Wcxx20-extensions
-Wdefaulted-function-not-iterable
-Wdeprecated-copy-dtor
-Wdeprecated-within-declaration-scope
-Wdirect-ivar-access
-Wdistributed-macros
-Wdivision-by-zero
-Wempty-translation-unit
-Wexit-time-destructors
-Wexplicit-ownership-type
-Wextra-qualification
-Wflexible-array-extensions
-Wfor-loop-analysis
-Wfor-loop-conversion
-Wformat-insufficient-args
-Wformat-non-iso
-Wfour-char-constants
-Wframe-larger-than
-Wglobal-constructors
-Wgnu-case-range
-Wgnu-complex-binary-expressions
-Wheader-hygiene
-Widiomatic-parentheses
-Wignored-qualifiers
-Wimplicit-fallthrough
-Wincompatible-pointer-types-discards-qualifiers
-Winherited-variadic-ctor
-Winitializer-overrides
-Wint-in-bool-context
-Wint-to-pointer-cast
-Winvalid-partial specialization
-Winvalid-pp-token
-Winvalid-source-encoding
-Winvalid-token-paste
-Wlarge-by-value-copy
-Wloop-analysis
-Wmessaging-disallowed-in-non-objc-method
-Wmethod-signatures
-Wmisspelled-message
-Wmulti-level-pointer-access
-Wnarrowing
-Wnested-variadic-types
-Wnon-pod-varargs
-Wnonfragile-abi
-Wover-aligned
-Woverlength-strings
-Woverriding-method-mismatch
-Wpacked
-Wparentheses-equality
-Wpre-c++20-class-move
-Wprotocol-diamond
-Wrange-loop-analysis
-Wrange-loop-bind-temporary
-Wredeclared-as-class
-Wredundant-parens
-Wreorder-init-list
-Wreturn-stack-address
-Wsection
-Wselector
-Wself-assign
-Wself-init
-Wsemicolon-method-interaction
-Wsentinel
-Wsequential-pointers
-Wshorten-64-to-32
-Wsign-conversion
-Wsign-compare
-Wsign-empty-dtor
-Wspecial-members
-Wstatic-float-init
-Wstrict-selector
-Wstring-plus-int
-Wsubobject-flag
-Wsuperclass-method-mismatch
-Wtautological-compare
-Wtautological-constant-binary-shift
-Wtautological-constant-compare
-Wtentative-definition-incomplete-typedef
-Wthread-safety
-Wthread-safety-verbose
-Wtrampolines
-Wtype-safety
-Wtypedef-redefinition
-Wunaligned-access
-Wunavailable-declarations
-Wconditional-uninitialized
-Wundefined-bool-conversion
-Wundefined-func-template
-Wuninitialized
-Wunknown-pragmas
-Wunnecessary-qualification
-Wunreachable-code
-Wunused-comma
-Wunused-const-variable
-Wunused-lambda-capture
-Wunused-private-field
-Wunused-template
-Wuser-defined-warnings
-Wvarargs
-Wvariable-length-array
-Wvarargs
-Wvector-conversion
-Wvexing-parse
-Wvla
-Wweak-import
-Wweak-template-args
-Wwrong-absolute-value
```

## Production Strict

### Everything Mode

```makefile
# Enable all warnings
CFLAGS += -Weverything -Werror
CXXFLAGS += -Weverything -Werror

# Disable noisy ones for C++
CXXFLAGS += -Wno-c++98-compat
CXXFLAGS += -Wno-c++98-compat-bindings
CXXFLAGS += -Wno-c++11-compat
CXXFLAGS += -Wno-c++14-compat
CXXFLAGS += -Wno-c++17-compat
CXXFLAGS += -Wno-documentation
CXXFLAGS += -Wno-exit-time-destructors
CXXFLAGS += -Wno-global-constructors
CXXFLAGS += -Wno-old-style-cast
CXXFLAGS += -Wno-padded
CXXFLAGS += -Wno-weak-vtables
```

## Clang-Tidy Integration

```bash
# Generate .clang-tidy from warnings
clang-tidy -checks='-*,clang-diagnostic-*' src/*.cpp --dump-config > .clang-tidy
```

## C++ Specific

```makefile
CXXFLAGS += -Wnon-virtual-dtor      # Non-virtual destructor warning
CXXFLAGS += -Woverloaded-virtual    # Virtual function overload
CXXFLAGS += -Wreorder               # Constructor order warning
CXXFLAGS += -Wnoexcept              # Non-noexcept declarations
```

## Objective-C/Objective-C++

```makefile
# Objective-C specific
OBJCFLAGS += -Wno-selector
OBJCFLAGS += -Wno-strict-selector-match
OBJCFLAGS += -Wprotocol
OBJCFLAGS += -Wundeclared-selector
```