# C Project Patterns — Structural Conventions for C Projects

## Purpose

This file defines structural patterns for organizing C projects at different scales. It establishes conventions for module layout, memory ownership, and code organization that agents must follow when working on C projects.

## Single-Module Layout

Use when the project is a single executable with one logical concern.

### File Structure

```
project/
├── main.c          # Entry point, main()
├── main.h          # Public API (if any)
├── types.h         # Project-specific types
├── config.h        # Configuration structs
├── Makefile        # Build rules
└── README.md       # Build and run instructions
```

### Example: Simple CLI Tool

```c
// main.h
#pragma once

#include <stddef.h>

typedef struct AppConfig {
    const char* input_file;
    const char* output_file;
    bool verbose;
    int num_threads;
} AppConfig;

int app_run(const AppConfig* config);
void app_usage(const char* program_name);
```

```c
// main.c
#include "main.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

static AppConfig default_config(void) {
    return (AppConfig){
        .input_file = NULL,
        .output_file = NULL,
        .verbose = false,
        .num_threads = 1,
    };
}

int main(int argc, char** argv) {
    AppConfig config = default_config();

    int opt;
    while ((opt = getopt(argc, argv, "hi:o:v")) != -1) {
        switch (opt) {
        case 'h':
            app_usage(argv[0]);
            return 0;
        case 'i':
            config.input_file = optarg;
            break;
        case 'o':
            config.output_file = optarg;
            break;
        case 'v':
            config.verbose = true;
            break;
        default:
            app_usage(argv[0]);
            return 1;
        }
    }

    int result = app_run(&config);
    return result;
}
```

## Multi-Module Layout

Use when the project has multiple logical components that should be separated.

### File Structure

```
project/
├── src/
│   ├── module_a.c
│   ├── module_b.c
│   └── main.c
├── include/
│   ├── module_a.h
│   ├── module_b.h
│   └── common_types.h
├── obj/              # Compiled objects
├── lib/              # Static libraries
├── tests/
│   ├── test_module_a.c
│   └── test_module_b.c
├── Makefile
└── README.md
```

### Module Template

**module_name.h:**
```c
#pragma once

#include <stddef.h>  // size_t
#include <stdbool.h> // bool

// Opaque handle type — users cannot see inside the struct
typedef struct ModuleName* ModuleHandle;

/**
 * Create a new module instance.
 * 
 * @param config Module configuration (never NULL)
 * @return Handle to module instance, or NULL on failure
 * @post Caller owns the returned handle; call module_destroy() to release
 */
ModuleHandle module_create(const ModuleConfig* config);

/**
 * Destroy a module instance.
 * 
 * @param handle Module handle (may be NULL, no-op if NULL)
 * @pre Handle was obtained from module_create()
 * @post Handle is invalid; pointer is not nullified in caller
 */
void module_destroy(ModuleHandle handle);

/**
 * Process data through the module.
 * 
 * @param handle Valid module handle
 * @param input Input buffer (never NULL)
 * @param input_size Size of input in bytes
 * @param output Output buffer (never NULL)
 * @param output_size Size of output buffer
 * @return Number of bytes written, or -1 on error
 */
int module_process(ModuleHandle handle, const char* input, size_t input_size,
                   char* output, size_t output_size);
```

**module_name.c:**
```c
#include "module_name.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

// Private: full definition not exposed in header
struct ModuleName {
    ModuleConfig config;
    InternalState* state;
    unsigned int flags;
};

/**
 * Ownership: module_create() allocates, module_destroy() frees.
 * No other function transfers ownership.
 */
ModuleHandle module_create(const ModuleConfig* config) {
    if (config == NULL) {
        return NULL;
    }

    ModuleHandle handle = malloc(sizeof(struct ModuleName));
    if (handle == NULL) {
        return NULL;
    }

    handle->config = *config;  // Copy — caller retains ownership of config
    handle->state = internal_state_create();
    if (handle->state == NULL) {
        free(handle);
        return NULL;
    }

    return handle;
}

void module_destroy(ModuleHandle handle) {
    if (handle == NULL) {
        return;
    }
    internal_state_destroy(handle->state);
    free(handle);  // Do not free handle->config — it's a copy
}
```

## Library Layout

Use when creating a distributable library with public and private components.

### File Structure

```
library_name/
├── include/
│   └── library_name/
│       ├── library_name.h     # Main public header
│       ├── types.h            # Public types
│       ├── errors.h           # Error codes
│       └── version.h          # Version info
├── src/
│   ├── library_name.c         # Core implementation
│   ├── module_a.c             # Internal module
│   ├── module_b.c
│   └── private/
│       ├── private_module.h   # Private header (not installed)
│       └── module_a_impl.c    # Implementation details
├── tests/
├── docs/
├── CMakeLists.txt
└── README.md
```

### Public API Header Template

```c
// include/library_name/library_name.h
#pragma once

/**
 * @file library_name.h
 * @brief Library brief description.
 *
 * Full description of what the library does.
 *
 * # Example
 *
 * @code
 * LibraryHandle lib = library_init();
 * library_do_something(lib, data);
 * library_shutdown(lib);
 * @endcode
 *
 * # Thread Safety
 *
 * This library is thread-safe for independent handles.
 * Sharing a single handle across threads requires external synchronization.
 */

#include <library_name/types.h>
#include <library_name/errors.h>
#include <library_name/version.h>

// Opaque handle — implementation detail
typedef struct LibraryHandle* LibraryHandle;

/**
 * Initialize the library.
 *
 * @param config Configuration (may be NULL for defaults)
 * @return Initialized handle or NULL on failure
 * @post Caller owns handle; call library_shutdown() to release
 */
LibraryHandle library_init(const LibraryConfig* config);

/**
 * Shutdown the library and release all resources.
 *
 * @param handle Handle from library_init() (no-op if NULL)
 * @post Handle is invalid
 */
void library_shutdown(LibraryHandle handle);

// ... more public API functions
```

## Opaque Struct Pattern

Opaque structs provide data hiding while maintaining ABI stability.

### Rule: Opaque structs for all public handles

```c
// PUBLIC HEADER (library.h) — users only see this:
typedef struct LibraryContext LibraryContext;  // Opaque

LibraryContext* library_create(void);
void library_destroy(LibraryContext* ctx);
int library_do_op(LibraryContext* ctx, int arg);

// PRIVATE HEADER (library_private.h) — internal use only:
#include "library.h"

// Full definition — internal code can access fields
struct LibraryContext {
    int state;
    void* user_data;
    Logger* logger;
    Arena* arena;  // Memory arena for this context
};
```

### Accessor/Setter Pattern

```c
// library.h
typedef struct Vector2D* VectorHandle;

VectorHandle vector_create(double x, double y);
void vector_destroy(VectorHandle v);

/* Getters — const-correct */
double vector_get_x(const VectorHandle v);
double vector_get_y(const VectorHandle v);

/* Setters — return old value for chaining */
double vector_set_x(VectorHandle v, double x);
double vector_set_y(VectorHandle v, double y);

/* Operations — may return new handle or modify in-place */
double vector_magnitude(const VectorHandle v);
VectorHandle vector_normalize(VectorHandle v);
double vector_dot(const VectorHandle a, const VectorHandle b);

// library.c
struct Vector2D {
    double x;
    double y;
};

VectorHandle vector_create(double x, double y) {
    VectorHandle v = malloc(sizeof(struct Vector2D));
    if (v) {
        v->x = x;
        v->y = y;
    }
    return v;
}

double vector_get_x(const VectorHandle v) {
    assert(v != NULL);
    return v->x;
}
```

## Ownership Contracts

Every function must document its ownership semantics.

### Ownership Tags

| Tag | Meaning |
|-----|---------|
| `caller_owns` | Caller must free the returned memory |
| `callee_owns` | Callee will free the memory (return value) |
| `shared` | Reference-counted or borrow-checked |
| `transfer` | Ownership moves from caller to callee or vice versa |
| `borrow` | Non-owning pointer, valid only during function call |

### Ownership Examples

**Callee-allocates, Caller-owns:**
```c
/**
 * Create a string representation.
 *
 * @return Newly allocated string
 * @post Caller owns returned string; must be freed with free()
 */
char* object_to_string(const Object* obj);
```

**Caller-allocates, Callee-fills:**
```c
/**
 * Serialize object to provided buffer.
 *
 * @param obj Object to serialize (must not be NULL)
 * @param buf Output buffer (must not be NULL)
 * @param buf_size Size of buffer in bytes
 * @return Number of bytes written, or -1 on error
 * @pre Caller owns buffer; function writes at most buf_size bytes
 */
int object_serialize(const Object* obj, char* buf, size_t buf_size);
```

**Transfer of ownership:**
```c
/**
 * Wrap a foreign object.
 *
 * @param foreign Pointer from external library
 * @param deleter Cleanup function to call on destroy (must not be NULL)
 * @return New handle wrapping the foreign pointer
 * @post Ownership of foreign pointer is transferred to wrapper;
 *       calling wrapper_destroy() will invoke deleter
 */
WrapperHandle wrapper_wrap_foreign(void* foreign, void (*deleter)(void*));
```

**Borrowed reference (no ownership):**
```c
/**
 * Get the error message for an error code.
 *
 * @param code Error code
 * @return Static string literal, never NULL
 * @pre Return value is borrowed; do not free or modify
 */
const char* error_message_for_code(int code);
```

## Memory Management Per Module

Each module must document its memory management policy.

### Module Memory Contract Template

```c
/**
 * @file memory.h
 * @brief Memory management policy for this module.
 *
 * # Ownership Model
 *
 * | Function | Returns | Ownership |
 * |----------|---------|-----------|
 * | mem_pool_create() | Pool handle | Caller-owns, must call mem_pool_destroy() |
 * | mem_pool_alloc() | Pointer into pool | Callee-owns pool memory, valid until pool destroyed |
 * | mem_pool_clear() | void | Resets pool, invalidates all pointers from alloc() |
 * | mem_pool_destroy() | void | Frees all memory |
 *
 * # Thread Safety
 *
 * Pools are NOT thread-safe. Use one pool per thread or add external synchronization.
 *
 * # Constraints
 *
 * - No malloc()/free() within pool functions
 * - Allocations never fail (oom_abort enabled)
 * - Maximum allocation size: 64KB
 */
```

### Documentation Example

```c
/**
 * StringBuffer — a growable string buffer.
 *
 * # Memory Management
 *
 * - StringBuffer is allocated by caller (stack or heap)
 * - stringbuf_init() must be called before first use
 * - stringbuf_free() releases internal heap storage
 * - After stringbuf_free(), the StringBuffer struct itself is still valid
 *   but operations will re-initialize it
 *
 * # Example
 *
 * @code
 * StringBuffer buf;
 * stringbuf_init(&buf);
 * stringbuf_append(&buf, "Hello, ");
 * stringbuf_append(&buf, "world!");
 * printf("%s\\n", stringbuf_cstr(&buf));  // "Hello, world!"
 * stringbuf_free(&buf);
 * @endcode
 */
typedef struct {
    char* data;       // Heap-allocated, NULL when empty
    size_t len;       // Current length excluding null terminator
    size_t capacity;  // Allocated capacity
} StringBuffer;

void stringbuf_init(StringBuffer* sb);
void stringbuf_append(StringBuffer* sb, const char* str);
const char* stringbuf_cstr(const StringBuffer* sb);
void stringbuf_free(StringBuffer* sb);
```

## Checklist

- [ ] Single-module layout for simple projects (< 5 source files)
- [ ] Multi-module layout with src/, include/, tests/ for larger projects
- [ ] Library layout with public include/ directory for distributable libraries
- [ ] Opaque structs for all public handles
- [ ] Accessor/setter functions for struct fields
- [ ] Ownership contract documented in every function header
- [ ] Memory management policy documented per module
- [ ] malloc/free pairs tracked and documented
- [ ] Thread safety constraints documented for each module

## Example Prompt Snippets

**Creating a multi-module project:**
```
Create a C project at /projects/jsonparser/ with:
- Modules: lexer, parser, validator, emitter
- Each module has .h and .c files
- Public API in include/jsonparser/
- Private implementation in src/
- Unit tests for each module
- CMake build system
```

**Adding an opaque struct:**
```
Add opaque struct pattern to /projects/network/
- Create a NetworkHandle type that wraps internal state
- Provide network_create(), network_destroy(), network_connect()
- Hide struct NetworkContext definition in .c file
- Write getter functions for connection state
```

**Documenting ownership:**
```
Review /projects/cache/cache.c and fix ownership documentation:
- Every function that returns memory must document who owns it
- Every function that takes ownership must document it
- Add memory management section to the module header
- Verify malloc/free pairing is complete
```
