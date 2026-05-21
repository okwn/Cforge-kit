# Safety Checklist — Safety Verification for C Code

## Purpose

This file provides safety checklists for C code review and verification. It defines common vulnerability patterns for buffer overflows, integer overflows, null pointers, use-after-free, thread safety, and undefined behavior. Agents must verify code against these checklists before declaring implementation complete.

## Buffer Overflow Checklist

### Rule: All string operations use safe functions

**Forbidden Functions (never use without size limit):**
- `strcpy()`, `strcat()`, `sprintf()` — Use `strncpy()`, `strncat()`, `snprintf()`
- `gets()` — Removed in C11, never exists
- `scanf("%s")` without width — Use `scanf("%31s")` for 32-byte buffer

**Verification Pattern:**
```c
// UNSAFE: No bounds checking
void unsafe_copy(char* dest, const char* src) {
    strcpy(dest, src);  // Buffer overflow if src > dest
    strcat(dest, src);  // Buffer overflow if combined > dest
}

// SAFE: Explicit bounds checking
void safe_copy(char* dest, size_t dest_size, const char* src) {
    if (dest_size == 0) return;
    
    size_t src_len = strlen(src);
    size_t copy_len = (src_len < dest_size - 1) ? src_len : dest_size - 1;
    
    memcpy(dest, src, copy_len);
    dest[copy_len] = '\0';
}

void safe_concat(char* dest, size_t dest_size, const char* src) {
    if (dest_size == 0) return;
    
    size_t dest_len = strnlen(dest, dest_size);
    size_t remaining = dest_size - dest_len;
    
    if (remaining > 1) {
        size_t src_len = strlen(src);
        size_t copy_len = (src_len < remaining - 1) ? src_len : remaining - 1;
        memcpy(dest + dest_len, src, copy_len);
        dest[dest_len + copy_len] = '\0';
    }
}
```

### Rule: Buffer sizes are validated before access

```c
// UNSAFE: No size validation
int process_buffer(uint8_t* buf, size_t offset, size_t count) {
    // No check if offset + count exceeds buffer bounds
    for (size_t i = offset; i < offset + count; i++) {
        buf[i] = process_byte(buf[i]);
    }
    return 0;
}

// SAFE: Validated before access
int process_buffer(uint8_t* buf, size_t buf_size, size_t offset, size_t count) {
    // Validate: no overflow, and offset + count within bounds
    if (buf == NULL) return ERR_INVALID_ARG;
    if (offset > buf_size) return ERR_INVALID_ARG;
    if (count > buf_size - offset) return ERR_BUFFER_TOO_SMALL;
    
    for (size_t i = offset; i < offset + count; i++) {
        buf[i] = process_byte(buf[i]);
    }
    return 0;
}
```

### Buffer Overflow Checklist

- [ ] All `strcpy`/`strcat` replaced with bounded alternatives
- [ ] All `sprintf` replaced with `snprintf` with explicit size
- [ ] Buffer size passed as parameter to all buffer functions
- [ ] Size validation occurs before first memory access
- [ ] Null terminator position is always set after copy operations
- [ ] Width specifiers used in scanf: `scanf("%31s", buf)` for 32-byte buffer
- [ ] `memcpy`/`memmove` used correctly (memmove if overlap possible)
- [ ] Buffer overflow in one function does not affect another

## Integer Overflow Checklist

### Rule: Check for overflow before arithmetic operations

```c
// UNSAFE: Overflow possible
size_t compute_size(unsigned int count, unsigned int item_size) {
    return count * item_size;  // Overflow if count * item_size > SIZE_MAX
}

// SAFE: Checked multiplication
size_t compute_size(unsigned int count, unsigned int item_size) {
    if (count == 0 || item_size == 0) return 0;
    if (count > SIZE_MAX / item_size) return 0;  // Would overflow
    return count * item_size;
}

// C23 overflow checked arithmetic
#include <stdckdint.h>

bool compute_size_safe(unsigned int count, unsigned int item_size, size_t* out) {
    return ckd_mul(out, (size_t)count, (size_t)item_size);
}
```

### Integer Overflow Patterns

| Operation | Overflow Condition | Safe Alternative |
|-----------|-------------------|-------------------|
| `a + b` | `a > SIZE_MAX - b` | `ckd_add()` / manual check |
| `a - b` | `a < b` (for unsigned) | `ckd_sub()` / check `a >= b` |
| `a * b` | `a != 0 && b > SIZE_MAX / a` | `ckd_mul()` / manual check |
| `a << b` | `b >= bit_width(a)` | Check `b < 64 && a < (1ULL << (64 - b))` |
| `(size_t)a` | Truncation if a > SIZE_MAX | Check range before cast |

### Signed Integer Overflow

```c
// UNSAFE: Signed integer overflow is undefined behavior
int triple(int x) {
    return x * 3;  // Undefined if x > INT_MAX/3 or x < INT_MIN/3
}

// SAFE: Use unsigned for arithmetic, check bounds
int triple_safe(int x) {
    if (x > INT_MAX / 3) return 0;  // Would overflow
    if (x < INT_MIN / 3) return 0;  // Would underflow
    return x * 3;
}

// Or use signed overflow semantics with GCC
// -fwrapv flag makes signed overflow defined (wraps)
```

### Integer Overflow Checklist

- [ ] Multiplication checked for overflow before executing
- [ ] Addition checked for overflow before executing
- [ ] Size calculations use `size_t` (unsigned) for memory sizes
- [ ] Downcasting from larger to smaller type validated for range
- [ ] Left shift by >= bit width avoided
- [ ] Signed arithmetic overflow cases documented (implementation-defined in C)
- [ ] C23 `stdckdint.h` used when available for guaranteed-safe arithmetic

## Null Pointer Checklist

### Rule: Validate pointers at API boundary, assert internally

```c
/**
 * API boundary — validate all inputs
 */
int public_api_function(Data* input, Buffer* output) {
    if (input == NULL) {
        return ERR_INVALID_ARG;  // Never assume input is valid
    }
    if (output == NULL) {
        return ERR_INVALID_ARG;
    }
    // ... use input and output ...
    return 0;
}

/**
 * Internal function — caller guarantees non-NULL
 */
static void internal_helper(Data* input) {
    assert(input != NULL);  // Contract: caller ensures validity
    assert(input->buffer != NULL);
    assert(input->size > 0);
    // ... no null checks needed ...
}
```

### Null Pointer Checklist

- [ ] All public API functions check pointer arguments for NULL
- [ ] NULL checks occur before any dereference
- [ ] NULL returned to indicate error (not -1 or 0 where pointer expected)
- [ ] NULL propagated correctly through call chain
- [ ] Function pointer checked before invocation
- [ ] Callback/visitor function pointers validated before use
- [ ] Opaque handle checked before dereference

### Defensive NULL Practices

```c
// Return NULL explicitly when allocation fails
Data* create_data(size_t size) {
    if (size == 0) size = 1;  // Handle degenerate case
    if (size > MAX_ALLOWED) return NULL;
    
    Data* d = malloc(sizeof(Data));
    if (d == NULL) return NULL;
    
    d->items = malloc(size * sizeof(Item));
    if (d->items == NULL) {
        free(d);
        return NULL;
    }
    
    d->size = size;
    return d;
}

// Check return value at every allocation
char* duplicate_string(const char* str) {
    if (str == NULL) {
        return NULL;  // Handle NULL input gracefully
    }
    
    size_t len = strlen(str);
    char* copy = malloc(len + 1);
    if (copy == NULL) {
        return NULL;
    }
    
    memcpy(copy, str, len + 1);
    return copy;
}
```

## Use-After-Free Checklist

### Rule: Invalidate pointers after free

```c
// BAD: Use after free possible
void object_close(Object* obj) {
    if (obj->resource != NULL) {
        close_resource(obj->resource);
        free(obj->resource);
        obj->resource = NULL;  // Good: nullify
    }
    // But obj itself is still valid here
}

// GOOD: Track state to prevent double-free
void object_destroy(Object* obj) {
    if (obj == NULL) return;
    
    if (obj->destroyed) {
        return;  // Already destroyed — prevent double-free
    }
    obj->destroyed = true;
    
    close_resource(obj->resource);
    free(obj->resource);
    obj->resource = NULL;
    free(obj->name);
    free(obj);
}

// Pattern: Use-after-free detection in debug builds
#ifdef DEBUG
    #define SAFE_FREE(ptr) do { \
        free(ptr); \
        (ptr) = (void*)0xDEADBEEF;  /* Poison the pointer */ \
    } while(0)
#else
    #define SAFE_FREE(ptr) do { free(ptr); (ptr) = NULL; } while(0)
#endif
```

### Use-After-Free Checklist

- [ ] Pointers set to NULL immediately after free
- [ ] Double-free prevented with flags or NULL check
- [ ] Pointer validity checked before use after external modification
- [ ] Container removal NULLs internal pointers
- [ ] Callback does not hold reference to freed object
- [ ] Async operations canceled before freeing associated data
- [ ] use-after-free detected in debug builds with poisoning

### Ownership Transfer Validation

```c
/**
 * Transfer ownership pattern.
 */
typedef struct {
    char* data;      // Owned buffer
    size_t size;     // Size of data
} OwnedBuffer;

/**
 * Take ownership of provided buffer.
 *
 * @param data Buffer to take ownership of (must be malloc'd)
 * @param size Size of buffer
 * @return OwnedBuffer wrapping the data
 * @post Caller no longer owns data; must not free it
 */
OwnedBuffer buffer_take_ownership(char* data, size_t size) {
    return (OwnedBuffer){ .data = data, .size = size };
}

/**
 * Release ownership and free buffer.
 *
 * @param buf OwnedBuffer to release
 * @post Buffer is freed, ownership void
 */
void buffer_release(OwnedBuffer* buf) {
    if (buf == NULL) return;
    free(buf->data);
    buf->data = NULL;
    buf->size = 0;
}
```

## Thread Safety Checklist

### Rule: Document thread safety guarantees per function

```c
/**
 * Thread safety annotations:
 *
 * - THREAD_SAFE: Function is safe to call concurrently
 * - NOT_THREAD_SAFE: Function must not be called concurrently
 * - REQUIRES_SYNC: Caller must provide external synchronization
 * - REENTRANT: Function is safe to call from signal handler
 */

/**
 * @brief Thread-safe counter increment.
 *
 * THREAD_SAFE: Uses atomic operations.
 */
void atomic_increment(atomic_int* counter) {
    atomic_fetch_add(counter, 1);
}

/**
 * @brief NOT_THREAD_SAFE: Modifies internal state.
 *
 * Caller must hold the lock returned by get_lock().
 */
void append_to_buffer(Buffer* buf, const char* data, size_t len);
```

### Thread Safety Checklist

- [ ] Global variables protected by mutex/spinlock or made thread-local
- [ ] Shared state accessed through atomic operations or locks
- [ ] Function re-entrancy verified for signal handlers
- [ ] Lock ordering consistent to prevent deadlocks
- [ ] Lock-free algorithms use proper memory ordering
- [ ] Thread creation and joining documented in ownership model
- [ ]errno, strtok use thread-local storage (or replaced with safe alternatives)

### Common Thread-Unsafe Functions

| Function | Thread-Safe Alternative | Notes |
|----------|------------------------|-------|
| `strtok()` | `strtok_r()` | POSIX reentrant |
| `strtok_s()` | Windows `strtok_s()` | MSVC equivalent |
| `rand()` | `rand_r()` | Reentrant, but still poor quality |
| `asctime()` | `asctime_r()` | POSIX reentrant |
| `localtime()` | `localtime_r()` | POSIX reentrant |
| `getenv()` | No safe alternative | Cache if needed |
| `printf()` | Per-stream locks | Generally safe if each thread uses different FILE* |

## Undefined Behavior Checklist

### Common Undefined Behavior Patterns in C

```c
// UB1: Dereferencing NULL pointer
int* ptr = NULL;
*ptr = 42;  // Undefined

// UB2: Out-of-bounds array access
int arr[10];
arr[10] = 0;  // Undefined (index 10 is out of bounds)

// UB3: Signed integer overflow
int x = INT_MAX;
x++;  // Undefined (overflow)

// UB4: Null pointer dereference
void func(int* p) {
    return p[0];  // UB if p == NULL
}

// UB5: Use of uninitialized variable
int x;
printf("%d", x);  // Undefined

// UB6: Freeing non-heap memory
int arr[10];
free(arr);  // Undefined

// UB7: Double free
free(ptr);
free(ptr);  // Undefined

// UB8: Invalid pointer arithmetic
int* p = NULL;
p = p + 1;  // Undefined (cannot do arithmetic on NULL)

// UB9: Dereferencing past-the-end pointer
int arr[10];
int* end = arr + 10;
*end = 0;  // Undefined (one past end)

// UB10: Shifting by >= bit width or negative
int x = 1;
x << 32;  // UB if int is 32 bits

// UB11: Misaligned access
char* p = ...;
int* ip = (int*)(p + 1);
*ip = 42;  // UB on some platforms (requires aligned access)

// UB12: Accessing member of union as wrong type
union { int i; float f; } u;
u.f = 1.0;
int x = u.i;  // Implementation-defined, not UB (but fragile)
```

### Undefined Behavior Checklist

- [ ] All pointers dereferenced only when confirmed non-NULL
- [ ] Array indices checked against bounds before access
- [ ] Signed integer overflow cases explicitly handled (or use unsigned)
- [ ] All variables initialized before use
- [ ] Only heap-allocated pointers passed to free()
- [ ] free() called exactly once per allocation
- [ ] Pointer arithmetic only on valid pointers (not NULL unless permitted)
- [ ] Shift amount less than bit width and non-negative
- [ ] Memory access properly aligned for type
- [ ] Function arguments validated at API boundary

### Detecting UB with Tools

```bash
# AddressSanitizer — detects memory errors
gcc -fsanitize=address -g -O1 program.c -o program
./program  # Reports leaks, use-after-free, buffer overflow

# UndefinedBehaviorSanitizer
gcc -fsanitize=undefined -g -O1 program.c -o program
./program  # Reports signed overflow, invalid shift, etc.

# Valgrind memcheck
valgrind --track-origins=yes ./program

# GCC static analysis
gcc -fanalyzer program.c -o program
```

## Comprehensive Safety Checklist

Before declaring C code complete, verify ALL of the following:

### Memory Safety
- [ ] All malloc have matching free
- [ ] No buffer overflows in any string or memory operation
- [ ] No integer overflow in size calculations
- [ ] No null pointer dereference in public APIs
- [ ] No use-after-free (pointers nulled after free)
- [ ] No double-free

### Type Safety
- [ ] No implicit conversions that lose precision
- [ ] No signed/unsigned comparison issues
- [ ] No truncation of pointer to integer and back
- [ ] `sizeof` used correctly (for types, not just values)

### Concurrency Safety
- [ ] Shared state protected by locks or atomics
- [ ] No race conditions in multi-threaded code
- [ ] Thread-unsafe functions not used across threads
- [ ] Deadlock-free lock ordering

### API Safety
- [ ] All pointer arguments validated at boundary
- [ ] Error codes returned on all failure paths
- [ ] Resources released on all error paths
- [ ] No path where function returns without initializing output parameter

## Example Prompt Snippets

**Auditing code for safety issues:**
```
Audit /projects/network/net.c for all safety issues:
- Buffer overflow: scan all strcpy, strcat, sprintf, memcpy
- Integer overflow: check all arithmetic with size_t
- Null pointer: verify all public function inputs
- Use-after-free: check all free() calls
- Thread safety: check all global state access
Report each issue with file:line and severity.
```

**Fixing a buffer overflow:**
```
Fix buffer overflow in /projects/parser/tokenizer.c:145
- The strcpy call overflows when token > buffer size
- Replace with snprintf with proper size limit
- Add test case for max-length token
- Verify with ASan
```

**Adding thread safety:**
```
Add thread safety to /projects/cache/lru.c
- The cache is currently not thread-safe
- Add a pthread_mutex_t to protect internal state
- Document which functions require external synchronization
- Add thread-safe variants where useful
```
