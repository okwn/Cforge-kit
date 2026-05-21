# Integer Safety Rules for C

Rules and patterns for preventing integer overflow, underflow, and truncation.

## Core Rule

**Every integer operation that could overflow must be validated or use checked arithmetic.**

## Good Patterns

### 1. Checked Addition

```c
// GOOD: Safe integer addition
#include <stdckdint.h>  // C23

bool safe_add(size_t* result, size_t a, size_t b) {
    if (ckd_add(result, a, b)) {
        return false;  // Overflow occurred
    }
    return true;
}

// GOOD: Manual overflow check
bool safe_add_manual(size_t* result, size_t a, size_t b) {
    if (a > SIZE_MAX - b) {
        return false;  // Would overflow
    }
    *result = a + b;
    return true;
}
```

### 2. Checked Multiplication

```c
// GOOD: Safe multiplication
bool safe_multiply(size_t* result, size_t a, size_t b) {
    if (a == 0 || b == 0) {
        *result = 0;
        return true;
    }

    if (a > SIZE_MAX / b) {
        return false;  // Would overflow
    }

    *result = a * b;
    return true;
}
```

### 3. Checked Subtraction

```c
// GOOD: Safe subtraction (underflow check)
bool safe_subtract(size_t* result, size_t a, size_t b) {
    if (b > a) {
        return false;  // Would underflow
    }
    *result = a - b;
    return true;
}
```

### 4. Range Validation

```c
// GOOD: Validate integer range
#include <stdint.h>
#include <stdbool.h>

bool validate_int32_range(int64_t value, int32_t* out) {
    if (value < INT32_MIN || value > INT32_MAX) {
        return false;  // Would truncate or overflow
    }
    *out = (int32_t)value;
    return true;
}

// GOOD: Unsigned range validation
bool validate_size_range(size_t value, size_t min, size_t max) {
    return (value >= min && value <= max);
}
```

### 5. Array Index Validation

```c
// GOOD: Safe array indexing
#include <stddef.h>

bool safe_array_get(const int* array, size_t array_size,
                    size_t index, int* out_value) {
    if (array == NULL || out_value == NULL) {
        return false;
    }

    if (index >= array_size) {
        return false;  // Out of bounds
    }

    *out_value = array[index];
    return true;
}
```

## Bad Patterns (Detected by Tools)

### Unchecked Overflow

```c
// BAD: Overflow in addition
size_t unsafe_add(size_t a, size_t b) {
    return a + b;  // May overflow!
}

// BAD: Overflow in multiplication
size_t unsafe_size(size_t count, size_t item_size) {
    return count * item_size;  // Classic overflow!
}

// BAD: Unchecked subtraction
size_t unsafe_sub(size_t a, size_t b) {
    return a - b;  // May underflow if b > a!
}
```

### Signed Overflow

```c
// BAD: Signed overflow is undefined behavior
int unsafe_signed_op(int a, int b) {
    return a + b;  // UB if result exceeds INT_MAX!
}

// BAD: Signed multiplication
int unsafe_signed_mul(int a, int b) {
    return a * b;  // UB if overflow!
}
```

### Truncation

```c
// BAD: Implicit truncation
void process(size_t big_value) {
    uint32_t small_value = big_value;  // May truncate!
}

// BAD: Implicit narrowing
void store_pointer(uint32_t* field, void* ptr) {
    *field = (uint32_t)ptr;  // Truncation on 64-bit systems!
}
```

## C23 Checked Integer Arithmetic

```c
// C23 provides checked arithmetic
#include <stdckdint.h>

// All return true if overflow would occur
bool ckd_add(size_t* result, size_t a, size_t b);
bool ckd_sub(size_t* result, size_t a, size_t b);
bool ckd_mul(size_t* result, size_t a, size_t b);
bool ckd_div(size_t* result, size_t a, size_t b);

// Also available for signed types
bool ckd_add_sig(int* result, int a, int b);
bool ckd_mul_sig(int* result, int a, int b);
```

## Pre-C23 Portable Implementations

```c
// Portable checked addition (pre-C23)
static inline bool ckd_add(size_t* result, size_t a, size_t b) {
#if defined(__has_builtin)
    #if __has_builtin(__builtin_add_overflow)
        return __builtin_add_overflow(a, b, result);
    #endif
#endif
    if (a > SIZE_MAX - b) return true;
    *result = a + b;
    return false;
}

// Portable checked multiplication
static inline bool ckd_mul(size_t* result, size_t a, size_t b) {
#if defined(__has_builtin)
    #if __has_builtin(__builtin_mul_overflow)
        return __builtin_mul_overflow(a, b, result);
    #endif
#endif
    if (a == 0 || b == 0) {
        *result = 0;
        return false;
    }
    if (a > SIZE_MAX / b) return true;
    *result = a * b;
    return false;
}
```

## GCC/Clang Builtins

```c
// Available in GCC and Clang
bool try_add(size_t* result, size_t a, size_t b) {
    return __builtin_add_overflow(a, b, result);
}

bool try_mul(size_t* result, size_t a, size_t b) {
    return __builtin_mul_overflow(a, b, result);
}
```

## UBSan Checks

```bash
# Enable unsigned integer overflow checks
gcc -fsanitize=unsigned-integer-sanitize -g -O2 program.c -o program
```

## Static Analysis

### Clang-Tidy

```bash
# Check for integer safety
clang-tidy -checks='cert-int*,bugprone-*,cppcoreguidelines-*' src/*.c
```

### Cppcheck

```bash
cppcheck --enable=all --std=c17 src/
```

## Common Vulnerabilities

| Pattern | Risk | Mitigation |
|---------|------|------------|
| `count * size` | Integer overflow | Check before multiply |
| `ptr + offset` | Pointer overflow | Validate offset range |
| `a - b` (unsigned) | Underflow | Check b <= a |
| `int + int` | Signed overflow | Use checked arithmetic |
| `(uint32_t)ptr` | Truncation | Validate pointer range |

## Audit Checklist

- [ ] All size calculations checked for overflow
- [ ] Array indices validated against bounds
- [ ] Pointer arithmetic validated
- [ ] Integer conversions checked for truncation
- [ ] Signed overflow handled (or avoided)
- [ ] UBSan tests pass without errors