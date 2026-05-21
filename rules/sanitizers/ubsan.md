# UndefinedBehaviorSanitizer (UBSan) Configuration

UBSan detects undefined behavior at runtime:
- Signed integer overflow
- Null pointer dereference
- Invalid bitwise shift
- Unaligned memory access
- Invalid type conversions

## Compiler Flags

### GCC/Clang

```bash
# Basic undefined behavior sanitizer
gcc -fsanitize=undefined -g -O2 program.c -o program

# With alignment checks
gcc -fsanitize=undefined -fsanitize=alignment -g -O2 program.c -o program

# All unsigned-integer-sanitizer checks
gcc -fsanitize=unsigned-integer-sanitize -g -O2 program.c -o program
```

### MSVC

```bash
cl /fsanitize=undefined /Zi /Od program.c
```

## CMake Integration

```cmake
# Basic UBSan
add_compile_options(
    -fsanitize=undefined
    -fno-omit-frame-pointer
    -g
)
add_link_options(-fsanitize=undefined)

# Optional: additional checks
# -fsanitize=alignment
# -fsanitize=pointer-overflow
# -fsanitize=integer
```

## Detection Capabilities

### Signed Integer Overflow

```c
// DETECTED: Signed overflow is undefined behavior
void signed_overflow() {
    int x = INT_MAX;
    x = x + 1;  // UB: signed overflow!
}

// DETECTED: Multiplication overflow
void signed_mul() {
    int x = 46340;
    x = x * x;  // UB: 46340^2 > INT_MAX!
}
```

### Null Pointer Dereference

```c
// DETECTED: Dereferencing null pointer
void null_dereference() {
    int* ptr = NULL;
    *ptr = 42;  // UB: null pointer dereference!
}

// DETECTED: Member access on null
struct S { int x; };
void null_member() {
    struct S* s = NULL;
    s->x = 42;  // UB: null pointer member access!
}
```

### Invalid Shift

```c
// DETECTED: Shift by negative amount
void shift_negative() {
    int x = 1;
    x = x << -1;  // UB: negative shift!
}

// DETECTED: Shift by too many bits
void shift_overflow() {
    int x = 1;
    x = x << 32;  // UB: shift >= width!
}

// DETECTED: Shift of negative value
void shift_negative_value() {
    int x = -1;
    x = x << 1;  // UB: shift of negative value!
}
```

### Invalid Type Conversions

```c
// DETECTED: Float to unsigned integer overflow
void float_to_int() {
    unsigned int x = (unsigned int)(double)1e20;  // UB: overflow!
}

// DETECTED: Invalid bitcast
void invalid_bitcast() {
    double d = 1.0;
    int* p = (int*)&d;
    int x = *p;  // May be UB depending on alignment
}
```

### Misaligned Access

```c
// DETECTED: Unaligned access on strict-alignment platform
void unaligned_access() {
    char buffer[16];
    long* p = (long*)(buffer + 1);  // UB: unaligned!
    *p = 42;
}
```

## Good Patterns

```c
// GOOD: Unsigned arithmetic where overflow is expected
void unsigned_arith() {
    unsigned int x = UINT_MAX;
    x = x + 1;  // Well-defined: wraps to 0
    printf("Overflow: %u\n", x);  // Prints: 0
}

// GOOD: Checked signed arithmetic
#include <stdckdint.h>
bool safe_add(int a, int b, int* result) {
    if (ckd_add(result, a, b)) {
        return false;  // Overflow detected
    }
    return true;
}

// GOOD: Bounds check before shift
uint32_t safe_shift(uint32_t value, uint32_t shift) {
    if (shift >= 32) return 0;  // Well-defined
    return value << shift;
}

// GOOD: Saturating arithmetic
int saturating_add(int a, int b) {
    if (a > 0 && b > INT_MAX - a) return INT_MAX;
    if (a < 0 && b < INT_MIN - a) return INT_MIN;
    return a + b;
}
```

## Environment Variables

```bash
# Print all errors (don't stop on first)
UBSAN_OPTIONS=halt_on_error=0:print_stacktrace=1

# Abort on error
UBSAN_OPTIONS=halt_on_error=1:abort_on_error=1

# Custom error handler
UBSAN_OPTIONS=halt_on_error=0:handle_sigfpe=1
```

## Suppressions

```bash
# ubsan.supp
# Suppress specific checks
signed-integer-overflow:src/legacy/arith.c
null:src/legacy/compat.c

# Suppress by source file
src:third_party/*.c
```

## Common UBSan Checks

| Check | Flag | Description |
|-------|------|-------------|
| all | `-fsanitize=undefined` | All checks |
| shift | `-fsanitize=shift` | Shift operations |
| shift-exponent | `-fsanitize=shift-exponent` | Shift exponent bounds |
| divide | `-fsanitize=divide` | Division by zero |
| unreachable | `-fsanitize=unreachable` | Unreachable code |
| vla-bound | `-fsanitize=vla-bound` | VLA bounds |
| null | `-fsanitize=null` | Null dereference |
| alignment | `-fsanitize=alignment` | Alignment issues |
| pointer-overflow | `-fsanitize=pointer-overflow` | Pointer arithmetic overflow |
| float-cast-overflow | `-fsanitize=float-cast-overflow` | Float to int overflow |
| bounds | `-fsanitize=bounds` | Array bounds (C++20) |
| enum | `-fsanitize=enum` | Enum out of range |