# Buffer Safety Rules for C

Rules and patterns for preventing buffer overflows and memory access violations.

## Core Rule

**Every buffer access must be validated before use.**

## Good Patterns

### 1. Bounds-Checked String Copy

```c
// GOOD: Safe string copy with bounds checking
#include <string.h>

errno_t safe_strcpy(char* dest, size_t dest_size, const char* src) {
    if (dest == NULL || src == NULL || dest_size == 0) {
        return EINVAL;
    }

    size_t src_len = strlen(src);
    size_t copy_len = (src_len < dest_size - 1) ? src_len : dest_size - 1;

    memcpy(dest, src, copy_len);
    dest[copy_len] = '\0';

    if (src_len >= dest_size) {
        return ERANGE;  // Truncation occurred
    }
    return 0;
}
```

### 2. Safe String Concatenation

```c
// GOOD: Safe string concatenation
errno_t safe_strcat(char* dest, size_t dest_size, const char* src) {
    if (dest == NULL || src == NULL) {
        return EINVAL;
    }

    size_t dest_len = strnlen(dest, dest_size);
    if (dest_len >= dest_size) {
        return ERANGE;  // dest not null-terminated
    }

    size_t remaining = dest_size - dest_len;
    size_t src_len = strnlen(src, remaining - 1);

    memcpy(dest + dest_len, src, src_len);
    dest[dest_len + src_len] = '\0';

    return 0;
}
```

### 3. Safe Memory Copy

```c
// GOOD: Safe memcpy with explicit size
void safe_memcpy(void* dest, size_t dest_size, const void* src, size_t src_size) {
    if (dest == NULL || src == NULL) {
        return;
    }

    size_t copy_size = (src_size < dest_size) ? src_size : dest_size;
    memcpy(dest, src, copy_size);
}

// GOOD: Check before copy
errno_t copy_buffer(uint8_t* dest, size_t dest_size,
                    const uint8_t* src, size_t src_size) {
    if (dest == NULL || src == NULL) {
        return EINVAL;
    }

    if (src_size > dest_size) {
        return ERANGE;  // Would overflow
    }

    memcpy(dest, src, src_size);
    return 0;
}
```

### 4. Input Validation

```c
// GOOD: Validate all inputs
#include <stddef.h>

typedef struct {
    uint8_t* data;
    size_t size;
} Buffer;

errno_t buffer_create(Buffer* buf, size_t initial_size) {
    if (buf == NULL) {
        return EINVAL;
    }

    if (initial_size == 0 || initial_size > 1024 * 1024) {
        return ERANGE;  // Invalid size
    }

    buf->data = malloc(initial_size);
    if (buf->data == NULL) {
        return ENOMEM;
    }

    buf->size = initial_size;
    return 0;
}
```

## Bad Patterns (Detected by Tools)

### Buffer Overflow

```c
// BAD: No bounds check
void unsafe_copy(char* dest, const char* src) {
    strcpy(dest, src);  // No bounds checking!
}

// BAD: Partial bounds check
void partial_check(char* buf, size_t size, const char* input) {
    if (size > 0) {
        strcpy(buf, input);  // Still may overflow if input > size
    }
}

// BAD: Off-by-one
void off_by_one(char* buffer, size_t buf_size, const char* data) {
    size_t data_len = strlen(data);
    if (data_len <= buf_size) {  // Should be < buf_size
        memcpy(buffer, data, data_len + 1);  // Off by one
    }
}
```

### Unsafe sprintf

```c
// BAD: Unsafe format
void unsafe_format(char* buf, const char* user_input) {
    sprintf(buf, user_input);  // Format string vulnerability!
}

// GOOD: Safe format
void safe_format(char* buf, size_t buf_size, const char* user_input) {
    snprintf(buf, buf_size, "%s", user_input);
}
```

### Integer Overflow in Size

```c
// BAD: Overflow in size calculation
size_t unsafe_size(size_t count, size_t item_size) {
    return count * item_size;  // May overflow!
}

// GOOD: Checked size calculation
bool safe_size(size_t count, size_t item_size, size_t* result) {
    if (count == 0 || item_size == 0) {
        *result = 0;
        return true;
    }

    if (count > SIZE_MAX / item_size) {
        return false;  // Would overflow
    }

    *result = count * item_size;
    return true;
}
```

## Static Analysis Checks

### Clang-Tidy (c-safe.yml)

```bash
# Enable buffer safety checks
clang-tidy -checks='cppcoreguidelines-*,bugprone-*,cert-*,misc-*' src/*.c
```

### Cppcheck

```bash
cppcheck --enable=all --std=c17 src/
```

## Runtime Detection

### AddressSanitizer

```bash
gcc -fsanitize=address -g -O1 program.c -o program
./program  # Will detect buffer overflows at runtime
```

## FORTIFY_SOURCE

Enable compile-time buffer overflow detection:

```makefile
CFLAGS += -D_FORTIFY_SOURCE=2 -O2
```

This upgrades functions like `strcpy`, `memcpy`, `sprintf` to safer versions that check bounds.

## Constant Size Buffers

Prefer fixed-size buffers where possible:

```c
// GOOD: Fixed-size buffer
#define BUFFER_SIZE 256
void process_data(uint8_t buffer[BUFFER_SIZE], size_t data_size) {
    if (data_size > BUFFER_SIZE) {
        return;  // Validate
    }
    // ...
}
```

## Audit Checklist

- [ ] All `strcpy` calls replaced with bounds-checked versions
- [ ] All `sprintf` calls use `snprintf`
- [ ] All buffer accesses have bounds validation
- [ ] Size calculations checked for overflow
- [ ] FORTIFY_SOURCE enabled in production builds
- [ ] ASan tests pass without errors