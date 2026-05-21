# Memory Model — Memory Management in C

## Purpose

This file establishes memory management conventions for C projects. It defines decision rules for stack vs heap allocation, allocation patterns, buffer safety, and leak detection. Agents must follow these rules when generating C code.

## Stack vs Heap Decision Rules

### Decision Tree

```
Is the size known at compile time?
    YES → Stack allocation (unless size > 1KB)
    NO  → Heap allocation

Is the object lifetime tied to a function scope?
    YES → Stack allocation
    NO  → Heap allocation (with clear ownership)

Is the object shared across threads?
    YES → Heap allocation with explicit synchronization
    NO  → Consider stack for simple cases

Is deterministic allocation timing required (embedded/real-time)?
    YES → Stack only, no malloc()
    NO  → Heap acceptable
```

### Size Thresholds

| Size | Default | Exception |
|------|---------|-----------|
| < 256 bytes | Stack | Complex nested structs |
| 256B – 1KB | Stack (with justification) | Arrays of moderate size |
| > 1KB | Heap | Static allocation allowed |
| > 1MB | Heap with justification | Thread stacks are limited |

### Stack Allocation Examples

```c
// GOOD: Fixed-size local variable
void process_data(void) {
    char buffer[256];  // On stack, automatic cleanup
    size_t n = read(STDIN_FILENO, buffer, sizeof(buffer));
    // buffer automatically freed on function return
}

// GOOD: Small struct passed by value (not pointer)
typedef struct {
    int x;
    int y;
    int z;
} Point3D;

double distance(Point3D a, Point3D b) {
    double dx = (double)(b.x - a.x);
    double dy = (double)(b.y - a.y);
    double dz = (double)(b.z - a.z);
    return sqrt(dx*dx + dy*dy + dz*dz);
}

// BAD: Large array on stack
void process_large(void) {
    char buffer[65536];  // May exceed default stack size (8MB typical but varies)
    // ...
}

// GOOD: Large buffer on heap
void process_large_safe(void) {
    char* buffer = malloc(65536);
    if (buffer == NULL) {
        return ENOMEM;
    }
    // ... use buffer ...
    free(buffer);
}
```

### Heap Allocation Examples

```c
// GOOD: Dynamic size based on runtime input
typedef struct {
    char* name;
    int* values;
    size_t count;
} DataSeries;

DataSeries* dataseries_create(size_t initial_capacity) {
    DataSeries* ds = malloc(sizeof(DataSeries));
    if (ds == NULL) return NULL;

    ds->values = malloc(sizeof(int) * initial_capacity);
    if (ds->values == NULL) {
        free(ds);
        return NULL;
    }

    ds->name = NULL;
    ds->count = 0;
    ds->capacity = initial_capacity;
    return ds;
}

void dataseries_destroy(DataSeries* ds) {
    if (ds == NULL) return;
    free(ds->name);      // May be NULL
    free(ds->values);
    free(ds);
}

// Pattern: Allocate and initialize in one step
typedef struct {
    char* path;
    size_t size;
} FileMapping;

FileMapping* map_file(const char* filepath) {
    FILE* f = fopen(filepath, "rb");
    if (f == NULL) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char* data = malloc(size);
    if (data == NULL) {
        fclose(f);
        return NULL;
    }

    if (fread(data, 1, size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return NULL;
    }
    fclose(f);

    FileMapping* map = malloc(sizeof(FileMapping));
    if (map == NULL) {
        free(data);
        return NULL;
    }
    map->path = strdup(filepath);  // Duplicate for ownership
    map->size = size;
    map->data = data;  // Embedded pointer

    return map;
}
```

## Allocation Patterns

### Pool Allocator

Pool allocators pre-allocate a fixed number of objects and hand them out.

```c
/**
 * Fixed-size pool allocator.
 *
 * # Memory Management
 * - pool_create() allocates pool memory; caller owns result
 * - pool_alloc() returns pointer from pool (no individual free)
 * - pool_destroy() frees entire pool
 * - All allocations from pool are same size (no sizeof in alloc)
 */
#define POOL_CAPACITY 128

typedef struct {
    void* objects[POOL_CAPACITY];
    int top;  // Stack pointer
} ObjectPool;

ObjectPool* pool_create(void) {
    ObjectPool* pool = malloc(sizeof(ObjectPool));
    if (pool == NULL) return NULL;
    pool->top = 0;
    return pool;
}

void* pool_alloc(ObjectPool* pool) {
    if (pool->top >= POOL_CAPACITY) {
        return NULL;  // Pool exhausted
    }
    // Note: caller must call pool_free(pool, ptr) to return
    // This is a simple bump allocator
    return &pool->objects[pool->top++];
}

void pool_free(ObjectPool* pool, void* ptr) {
    // For simple bump allocator, free is no-op until pool_clear()
    (void)pool;
    (void)ptr;
    // A real pool would maintain a free list
}

void pool_destroy(ObjectPool* pool) {
    free(pool);  // Only pool itself was malloc'd
}
```

### Arena Allocator (Bump Allocator)

Arena allocators allocate memory in large chunks and free all at once.

```c
/**
 * Memory arena for bulk allocations.
 *
 * # Usage
 * Arena allocates large blocks and subdivides them.
 * All memory is freed at once with arena_destroy().
 *
 * # Thread Safety
 * Not thread-safe. Use one arena per thread.
 */
#define ARENA_DEFAULT_SIZE (64 * 1024)  // 64KB

typedef struct ArenaBlock {
    char* base;
    size_t size;
    size_t used;
    struct ArenaBlock* next;
} ArenaBlock;

typedef struct {
    ArenaBlock* head;
    size_t block_size;
} Arena;

Arena* arena_create(size_t block_size) {
    block_size = block_size > 0 ? block_size : ARENA_DEFAULT_SIZE;
    Arena* arena = malloc(sizeof(Arena));
    if (arena == NULL) return NULL;

    ArenaBlock* first = malloc(block_size + sizeof(ArenaBlock));
    if (first == NULL) {
        free(arena);
        return NULL;
    }

    first->base = (char*)(first + 1);
    first->size = block_size;
    first->used = 0;
    first->next = NULL;

    arena->head = first;
    arena->block_size = block_size;
    return arena;
}

void* arena_alloc(Arena* arena, size_t size) {
    // Align to 8 bytes
    size = (size + 7) & ~7;

    ArenaBlock* block = arena->head;
    if (block->used + size > block->size) {
        // Need new block
        size_t new_size = size > arena->block_size ? size : arena->block_size;
        ArenaBlock* new_block = malloc(new_size + sizeof(ArenaBlock));
        if (new_block == NULL) return NULL;

        new_block->base = (char*)(new_block + 1);
        new_block->size = new_size;
        new_block->used = 0;
        new_block->next = block;
        arena->head = new_block;
        block = new_block;
    }

    void* ptr = block->base + block->used;
    block->used += size;
    return ptr;
}

void arena_destroy(Arena* arena) {
    if (arena == NULL) return;

    ArenaBlock* block = arena->head;
    while (block != NULL) {
        ArenaBlock* next = block->next;
        free(block);
        block = next;
    }
    free(arena);
}

// Convenience macro
#define ARENA_ALLOC(arena, type, count) \
    ((type*)arena_alloc((arena), sizeof(type) * (count)))
```

### Reference Counting

```c
/**
 * Reference-counted string.
 *
 * # Ownership
 * - rc_string_create(): caller-owns, refcount=1
 * - rc_string_clone(): returns handle with refcount+1
 * - rc_string_release(): decrements refcount, frees if 0
 */
typedef struct {
    char* data;
    int refcount;
} RCString;

RCString* rc_string_create(const char* str) {
    RCString* s = malloc(sizeof(RCString));
    if (s == NULL) return NULL;

    size_t len = strlen(str);
    s->data = malloc(len + 1);
    if (s->data == NULL) {
        free(s);
        return NULL;
    }

    memcpy(s->data, str, len + 1);
    s->refcount = 1;
    return s;
}

RCString* rc_string_clone(RCString* s) {
    if (s == NULL) return NULL;
    __atomic_add_fetch(&s->refcount, 1, __ATOMIC_SEQ_CST);
    return s;
}

void rc_string_release(RCString* s) {
    if (s == NULL) return;
    if (__atomic_sub_fetch(&s->refcount, 1, __ATOMIC_SEQ_CST) == 0) {
        free(s->data);
        free(s);
    }
}
```

## Buffer Safety

### Unsafe Functions to Avoid

| Unsafe | Safe Alternative | Notes |
|--------|------------------|-------|
| `gets()` | `fgets()` | Never exists in C11 |
| `strcpy()` | `strncpy()`, `memcpy()` | Check null termination |
| `strcat()` | `strncat()` | Specify remaining space |
| `sprintf()` | `snprintf()` | Always specify size |
| `scanf("%s")` | `scanf("%31s")` | Always limit width |
| `malloc(n*sizeof(T))` without overflow check | `malloc(n * sizeof(T))` with overflow check | Use size_add() |

### Safe String Operations

```c
// BAD: No bounds checking
void unsafe_copy(char* dest, const char* src) {
    strcpy(dest, src);  // May overflow dest
    strcat(dest, src);  // May overflow dest
}

// GOOD: Explicit bounds checking
#define DEST_SIZE 256

void safe_copy(char* dest, size_t dest_size, const char* src) {
    if (dest_size == 0) return;
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }

    size_t src_len = strlen(src);
    size_t copy_len = src_len < dest_size - 1 ? src_len : dest_size - 1;

    memcpy(dest, src, copy_len);
    dest[copy_len] = '\0';
}

void safe_concat(char* dest, size_t dest_size, const char* src) {
    if (dest_size == 0) return;

    size_t dest_len = strnlen(dest, dest_size);
    size_t remaining = dest_size - dest_len;

    if (remaining > 1 && src != NULL) {
        size_t src_len = strlen(src);
        size_t copy_len = src_len < remaining - 1 ? src_len : remaining - 1;
        memcpy(dest + dest_len, src, copy_len);
        dest[dest_len + copy_len] = '\0';
    }
}
```

### Overflow-Safe Size Calculations

```c
// Check for integer overflow before multiplication
#include <stdckdint.h>  // C23, or manual check

bool size_mul_safe(size_t a, size_t b, size_t* result) {
#if __STDC_VERSION__ >= 202311L
    return ckd_mul(result, a, b);
#else
    if (b != 0 && a > SIZE_MAX / b) {
        return false;  // Would overflow
    }
    *result = a * b;
    return true;
#endif
}

// Usage
size_t array_size;
if (!size_mul_safe(count, sizeof(Element), &array_size)) {
    return EFBIG;  // Overflow
}
Element* arr = malloc(array_size);
```

### Buffer Access Validation

```c
/**
 * Safe buffer read — validates offset and size before access.
 *
 * @param buf Buffer to read from
 * @param buf_size Total buffer size
 * @param offset Read offset from start
 * @param size Number of bytes to read
 * @param out Output buffer
 * @return 0 on success, error code on failure
 */
int buffer_read(const void* buf, size_t buf_size, size_t offset, size_t size, void* out) {
    if (buf == NULL || out == NULL) {
        return EINVAL;
    }

    // Check overflow of offset + size
    if (offset > buf_size) {
        return EINVAL;
    }
    if (size > buf_size - offset) {
        return EINVAL;  // Read would exceed buffer
    }

    memcpy(out, (const char*)buf + offset, size);
    return 0;
}

/**
 * Safe buffer write — validates offset and size before access.
 *
 * @param buf Buffer to write to
 * @param buf_size Total buffer size
 * @param offset Write offset from start
 * @param size Number of bytes to write
 * @param in Input buffer
 * @return 0 on success, error code on failure
 */
int buffer_write(void* buf, size_t buf_size, size_t offset, size_t size, const void* in) {
    if (buf == NULL || in == NULL) {
        return EINVAL;
    }

    if (offset > buf_size) {
        return EINVAL;
    }
    if (size > buf_size - offset) {
        return EINVAL;
    }

    memcpy((char*)buf + offset, in, size);
    return 0;
}
```

## Pointer Validation Rules

### Null Pointer Checks

```c
// Rule: Validate inputs at API boundary, not internally
/**
 * Process user data.
 *
 * @param data User-provided data (must not be NULL)
 * @param size Size of data in bytes (must be > 0)
 * @return 0 on success
 * @pre data must not be NULL
 * @pre size must be > 0
 */
int process_data(const uint8_t* data, size_t size) {
    if (data == NULL) {
        return EINVAL;
    }
    if (size == 0) {
        return EINVAL;
    }
    // ... process ...
    return 0;
}

// Rule: Internal helpers may assert, but public APIs return errors
static void internal_helper(Data* d) {
    assert(d != NULL);  // Internal: caller guarantees
    // ...
}
```

### Invalidated Pointers

```c
// Rule: Always nullify pointers after free
void object_close(Object* obj) {
    if (obj == NULL) return;

    if (obj->file_handle != NULL) {
        fclose(obj->file_handle);
        obj->file_handle = NULL;  // Prevent double-close
    }

    if (obj->mmap != NULL) {
        munmap(obj->mmap, obj->mmap_size);
        obj->mmap = NULL;  // Invalidate after munmap
    }
}

// Double-free prevention
void object_destroy(Object* obj) {
    if (obj == NULL) return;

    // Check and set flag to prevent double-free
    if (obj->destroyed) {
        return;  // Already destroyed
    }
    obj->destroyed = true;

    // ... release resources ...
    free(obj->name);
    free(obj);
}
```

## Memory Leak Detection

### AddressSanitizer Integration

```makefile
# Makefile with ASan
CC = gcc
CFLAGS = -fsanitize=address -g -O1 -Wall -Wextra
LDFLAGS = -fsanitize=address

# Run with leak check at exit
# ./program  # ASan reports leaks on exit
```

### Valgrind Integration

```bash
# Basic leak check
valgrind --leak-check=full --show-leak-kinds=all ./program

# Leak summary
valgrind --leak-check=summary ./program

# Track all allocations
valgrind --track-origins=yes ./program
```

### Leak Detection Patterns in Code

```c
/**
 * Track allocations for debugging.
 * Enable with TRACK_ALLOCATIONS preprocessor macro.
 */
#ifdef TRACK_ALLOCATIONS

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static size_t total_allocations = 0;
static size_t total_frees = 0;
static size_t current_allocated = 0;

void* tracked_malloc(size_t size, const char* file, int line) {
    void* ptr = malloc(size);
    if (ptr) {
        total_allocations++;
        current_allocated += size;
        fprintf(stderr, "[ALLOC] %zu bytes at %p (%s:%d) total: %zu\n",
                size, ptr, file, line, current_allocated);
    }
    return ptr;
}

void tracked_free(void* ptr, const char* file, int line) {
    if (ptr) {
        total_frees++;
        fprintf(stderr, "[FREE]  %p (%s:%d) total: %zu\n",
                ptr, file, line, current_allocated);
    }
    free(ptr);
}

#define malloc(size) tracked_malloc(size, __FILE__, __LINE__)
#define free(ptr) tracked_free(ptr, __FILE__, __LINE__)

void dump_allocation_stats(void) {
    fprintf(stderr, "=== Allocation Stats ===\n");
    fprintf(stderr, "Total allocations: %zu\n", total_allocations);
    fprintf(stderr, "Total frees: %zu\n", total_frees);
    fprintf(stderr, "Current allocated: %zu bytes\n", current_allocated);
}

#endif
```

## Alignment Requirements

### Aligned Allocation for SIMD

```c
// C17 aligned allocation
#include <stdlib.h>

// For SIMD types (16-byte alignment for SSE, 32-byte for AVX)
void* aligned_malloc(size_t size, size_t alignment) {
    void* ptr = NULL;
    if (alignment > sizeof(void*)) {
        if (posix_memalign(&ptr, alignment, size) != 0) {
            return NULL;
        }
    } else {
        ptr = malloc(size);
        if (ptr == NULL) return NULL;
    }
    return ptr;
}

// C11+ aligned_alloc (alignment must be power of 2)
void* aligned_alloc_c11(size_t size, size_t alignment) {
    // aligned_alloc requires alignment to be a power of 2
    if ((alignment & (alignment - 1)) != 0) {
        return NULL;
    }
    return aligned_alloc(alignment, size);
}

// C23
void* aligned_alloc_c23(size_t alignment, size_t size) {
    return aligned_alloc(alignment, size);
}

// Free any aligned allocation
void aligned_free(void* ptr) {
    free(ptr);  // free() works for all alignment levels
}

// Usage with SIMD types
#include <stdalign.h>

typedef struct {
    alignas(32) float data[8];  // 32-byte aligned for AVX
} Vector8;

Vector8* vector8_create(void) {
    Vector8* v = aligned_alloc(32, sizeof(Vector8));
    if (v == NULL) return NULL;
    for (int i = 0; i < 8; i++) {
        v->data[i] = 0.0f;
    }
    return v;
}

void vector8_destroy(Vector8* v) {
    aligned_free(v);  // Use free() for aligned_alloc
}
```

### `_Alignas` for Struct Alignment

```c
// Ensure struct has minimum alignment
struct CacheLine {
    _Alignas(64) char data[64];  // 64-byte cache line
};

// Combine with typedef
typedef struct {
    _Alignas(16) int32_t values[4];  // For SSE
} SimdVector4;

_Static_assert(sizeof(SimdVector4) == 16, "SimdVector4 must be 16 bytes");
_Static_assert(alignof(SimdVector4) == 16, "SimdVector4 must be 16-byte aligned");
```

## Checklist

- [ ] Stack vs heap decision documented in module header
- [ ] No unbounded stack allocations (> 1KB justified)
- [ ] All malloc() calls paired with free() in ownership contract
- [ ] Buffer operations always check bounds before access
- [ ] Unsafe string functions (strcpy, gets, sprintf) replaced with safe alternatives
- [ ] Integer overflow checked before allocation size calculation
- [ ] Pointers nullified after free to prevent double-free
- [ ] Memory alignment considered for SIMD/peripheral access
- [ ] ASan or valgrind used for leak detection during development
- [ ] Pool/arena allocators used for frequent small allocations

## Example Prompt Snippets

**Adding leak detection:**
```
Add AddressSanitizer support to the Makefile in /projects/myproject/
- Add ASan flags to CFLAGS
- Add .asan directory to .gitignore
- Verify with a known leaky function
```

**Creating a memory arena:**
```
Implement a memory arena allocator in /projects/common/arena.c and arena.h
- Block-based allocation
- O(1) allocation
- Single-call destruction
- Thread-unsafe (document this)
- Add unit tests for basic operations
```

**Fixing unsafe string operations:**
```
Audit and fix all string operations in /projects/network/
- Replace strcpy with strncpy or safe_copy
- Replace sprintf with snprintf
- Replace gets with fgets
- Add bounds checking to all buffer writes
- Run valgrind to verify fixes
```
