# Ownership Contract Rules for C

Rules and patterns for managing memory ownership in C.

## Core Principle

**Every allocation must have exactly one owner who is responsible for freeing it.**

## Ownership Patterns

### 1. Transfer Ownership

```c
// GOOD: Ownership transfer
typedef struct {
    char* data;
    size_t size;
} OwnedBuffer;

// Creator allocates and transfers ownership
OwnedBuffer create_buffer(size_t size) {
    OwnedBuffer buf;
    buf.data = malloc(size);
    if (buf.data == NULL) {
        buf.size = 0;
        return buf;
    }
    buf.size = size;
    return buf;  // Ownership transferred to caller
}

// Caller must call destroy to release
void destroy_buffer(OwnedBuffer* buf) {
    if (buf && buf->data) {
        free(buf->data);
        buf->data = NULL;
        buf->size = 0;
    }
}

// Usage
OwnedBuffer buf = create_buffer(1024);
if (buf.data) {
    // use buf.data
}
destroy_buffer(&buf);
```

### 2. Borrowed References (No Ownership)

```c
// GOOD: Borrowed reference - no ownership
#include <stddef.h>

typedef struct {
    const char* name;       // Borrowed, not owned
    const uint8_t* payload; // Borrowed, not owned
    size_t payload_size;
} Message;

// Creator retains ownership
void message_init(Message* msg, const char* name,
                  const uint8_t* payload, size_t size) {
    if (msg == NULL) return;

    msg->name = name;        // Borrowed reference
    msg->payload = payload;  // Borrowed reference
    msg->payload_size = size;
}

// Caller must NOT free name or payload
```

### 3. Opaque Handle (Full Encapsulation)

```c
// GOOD: Opaque handle - caller cannot access internals
typedef struct Impl* Handle;

Handle create_handle(void) {
    struct Impl* impl = malloc(sizeof(struct Impl));
    if (impl == NULL) return NULL;
    impl->refcount = 1;
    impl->data = NULL;
    return impl;
}

void handle_retain(Handle h) {
    if (h == NULL) return;
    h->refcount++;
}

void handle_release(Handle h) {
    if (h == NULL) return;
    h->refcount--;
    if (h->refcount == 0) {
        free(h->data);
        free(h);
    }
}
```

### 4. Reference Counting

```c
// GOOD: Reference counted ownership
#include <stdatomic.h>

typedef struct RefCounted {
    _Atomic int refcount;
    void* data;
} RefCounted;

RefCounted* ref_create(void* data) {
    RefCounted* rc = malloc(sizeof(RefCounted));
    if (rc == NULL) return NULL;
    atomic_init(&rc->refcount, 1);
    rc->data = data;
    return rc;
}

RefCounted* ref_retain(RefCounted* rc) {
    if (rc == NULL) return NULL;
    atomic_fetch_add_explicit(&rc->refcount, 1, memory_order_relaxed);
    return rc;
}

void ref_release(RefCounted* rc) {
    if (rc == NULL) return;
    if (atomic_fetch_sub_explicit(&rc->refcount, 1, memory_order_acq_rel) == 1) {
        free(rc->data);
        free(rc);
    }
}
```

## Bad Patterns

### Double-Free

```c
// BAD: Double free
void double_free_bad(char* ptr) {
    free(ptr);
    // ... some code ...
    free(ptr);  // Double free!
}

// GOOD: Null after free
void safe_free(char** ptr) {
    if (ptr && *ptr) {
        free(*ptr);
        *ptr = NULL;
    }
}
```

### Use-After-Free

```c
// BAD: Use after free
void use_after_free_bad() {
    char* ptr = malloc(100);
    free(ptr);
    strcpy(ptr, "test");  // Use after free!
}

// GOOD: Null guard
void safe_strcpy(char** ptr_ptr, const char* src) {
    if (ptr_ptr == NULL || *ptr_ptr == NULL) return;
    strcpy(*ptr_ptr, src);
}
```

### Missing Free

```c
// BAD: Memory leak
void memory_leak() {
    char* ptr = malloc(100);
    if (some_condition) {
        return;  // Leak!
    }
    free(ptr);
}

// GOOD: Cleanup on all paths
void safe_alloc() {
    char* ptr = malloc(100);
    if (ptr == NULL) return;

    if (some_condition) {
        free(ptr);  // Clean up
        return;
    }

    // ... use ptr ...

    free(ptr);
}
```

### Ownership Confusion

```c
// BAD: Unclear ownership
void unclear_api(char* data, size_t size) {
    // Does caller own data? Does function own it?
}

// GOOD: Clear ownership contract
typedef enum {
    OWNERSHIP_TRANSFER,  // Function takes ownership
    OWNERSHIP_BORROWED,  // Caller retains ownership
} Ownership;

void clear_api__transfer(char** data_ptr, size_t* size_ptr);  // Transfer
void clear_api_borrowed(const char* data, size_t size);        // Borrowed
```

## Static Analysis

### Clang-Tidy

```bash
clang-tidy -checks='cppcoreguidelines-*,bugprone-*,misc-*' src/*.c
```

Detects:
- `cppcoreguidelines-no-malloc` - prefers allocation functions
- `bugprone-use-after-free` - use after free
- `bugprone-double-free` - double free
- `bugprone-undefined-memory-manipulation` - invalid memory ops

### Valgrind

```bash
valgrind --leak-check=full ./program
```

## Best Practices

1. **Choose one pattern** and use it consistently
2. **Document ownership** in function contracts
3. **Use typedefs** for ownership types when helpful
4. **Prefer stack allocation** where possible
5. **Clear pointers after free** to prevent use-after-free
6. **Consider arena allocators** for related allocations

## Audit Checklist

- [ ] All `malloc`/`calloc` have corresponding `free`
- [ ] All ownership transfers are documented
- [ ] Pointers are NULL'd after free
- [ ] No double-free exists
- [ ] No use-after-free exists
- [ ] Memory leak tests pass (valgrind/ASan)