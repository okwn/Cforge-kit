# Library Guide — ABI-Stable Library Design in C

## Purpose

This file defines conventions for creating C libraries with stable ABIs (Application Binary Interfaces). It covers opaque types, symbol visibility, versioning strategy, prefix conventions, deprecation patterns, and header organization. Agents must follow these conventions when creating distributable C libraries.

## Stable ABI Goals

### Rule: The public API must never break across versions

```c
/**
 * ABI Stability Principles:
 *
 * 1. Opaque types — users see handle, not struct contents
 * 2. No struct embedding — use pointers, not embedded structs
 * 3. Const-correctness — mark output parameters
 * 4. Version macros — users select which API version to use
 * 5. Symbol visibility — only export necessary symbols
 */

/**
 * @file library.h
 * @brief Public header for libexample.
 *
 * This header is installed as part of the library.
 * It defines the stable, ABI-compatible public API.
 */

/* Prevent multiple inclusion */
#pragma once

/* Version information for ABI compatibility */
#include <library_name/version.h>

/* Opaque handle type — users cannot see inside */
typedef struct LibraryHandle* LibraryHandle;

/**
 * Create a library context.
 *
 * @param config Configuration (must not be NULL)
 * @return New library handle or NULL on failure
 *
 * @note Caller owns the returned handle
 * @note Handle is thread-safe after creation (library-defined)
 */
LibraryHandle library_create(const LibraryConfig* config);

/**
 * Destroy a library context.
 *
 * @param handle Handle from library_create() (no-op if NULL)
 */
void library_destroy(LibraryHandle handle);

/* Do NOT expose internal types in public headers */
#if 0
/* WRONG: This breaks ABI when LibraryInternals changes */
typedef struct {
    InternalState* state;  /* Exposes internals */
    int version;          /* Users can modify */
} LibraryHandle;
#endif
```

### Handle-Based API Pattern

```c
/**
 * Handle-based API — internal state is opaque.
 *
 * Users receive a handle (pointer) and use it for all operations.
 * The actual struct definition is in the .c file, not the .h.
 */

/* In library.h — public */
typedef struct LibraryContext LibraryContext;  /* Opaque forward declaration */

/* In library.c — private, not visible to users */
struct LibraryContext {
    int magic;           /* Validation check */
    State* state;
    Config* config;
    Arena* arena;        /* Memory management */
    LogLevel log_level;
};

/**
 * Create a new library context.
 *
 * @param cfg Configuration (never NULL)
 * @return New context or NULL
 * @post Caller owns context; must call library_destroy()
 */
LibraryContext* library_create(const Config* cfg);

/**
 * Get a property from the context.
 *
 * @param ctx Valid context
 * @param key Property key
 * @param[out] value Output buffer
 * @param[in,out] value_size On input, size of value buffer.
 *                           On output, bytes written or bytes needed.
 * @return 0 on success, error code on failure
 */
int library_get_property(LibraryContext* ctx, const char* key,
                         void* value, size_t* value_size);
```

## Symbol Visibility

### Rule: Minimize symbol visibility — default to hidden

```c
/**
 * @file visibility.h
 * @brief Symbol visibility control.
 *
 * Use visibility attributes to control which symbols are exported.
 * Only export symbols that are part of the public API.
 */

/* GCC/Clang visibility support */
#if defined(__GNUC__) && (__GNUC__ >= 4)
    #define EXPORTED __attribute__((visibility("default")))
    #define HIDDEN   __attribute__((visibility("hidden")))
#else
    #define EXPORTED
    #define HIDDEN
#endif

/**
 * Mark a function as exported from the shared library.
 * Use in the header before function declarations.
 */
#define PUBLIC_API EXPORTED

/**
 * Mark a function as internal — not exported.
 * Use in the .c file for internal functions.
 */
#define PRIVATE_API HIDDEN
```

### Header Organization for Libraries

```c
/* include/library_name/library_name.h — PUBLIC header */

/* Version check — ensure we're building against compatible headers */
#if defined(LIBRARY_NAME_VERSION) && LIBRARY_NAME_VERSION < 200
    #error "This library requires version 2.0 or later"
#endif

#pragma once

/* Minimal dependencies */
#include <stddef.h>  /* size_t */
#include <stdint.h>  /* uint32_t, etc. */

/* Public types — opaque, forward declared */
typedef struct LibraryContext LibraryContext;

/* Public enums */
typedef enum {
    LIBRARY_OK = 0,
    LIBRARY_ERR_INVALID_ARG = -1,
    LIBRARY_ERR_NO_MEMORY = -2,
    LIBRARY_ERR_NOT_FOUND = -3,
} LibraryResult;

/* Public API — exported symbols */
PUBLIC_API LibraryContext* library_create(void);
PUBLIC_API void library_destroy(LibraryContext* ctx);
PUBLIC_API LibraryResult library_process(LibraryContext* ctx,
                                         const char* input,
                                         char* output,
                                         size_t output_size);

#include <library_name/export.h>  /* Endianness macros, etc. */
```

### Implementation File with Hidden Symbols

```c
/* src/library.c */

#include "library_name/library_name.h"
#include "library_name/private.h"  /* Internal header — not installed */

#include <stdlib.h>
#include <string.h>

/* Internal helper — not exported */
PRIVATE_API
int internal_validate(const LibraryContext* ctx) {
    if (ctx == NULL || ctx->magic != LIBRARY_MAGIC) {
        return LIBRARY_ERR_INVALID_ARG;
    }
    return LIBRARY_OK;
}

/* Internal state — hidden, not in public header */
struct LibraryContext {
    uint32_t magic;
    Arena* arena;
    Config config;
    /* ... internal fields ... */
};

/* Public API implementation */
PUBLIC_API
LibraryContext* library_create(void) {
    LibraryContext* ctx = malloc(sizeof(LibraryContext));
    if (ctx == NULL) return NULL;

    ctx->magic = LIBRARY_MAGIC;
    ctx->arena = arena_create(4096);
    if (ctx->arena == NULL) {
        free(ctx);
        return NULL;
    }

    return ctx;
}

PUBLIC_API
void library_destroy(LibraryContext* ctx) {
    if (ctx == NULL) return;

    if (ctx->magic == LIBRARY_MAGIC) {
        arena_destroy(ctx->arena);
        ctx->magic = 0;  /* Invalidate */
    }
    free(ctx);
}
```

## Versioning Strategy

### API Versioning with Macros

```c
/**
 * @file version.h
 * @brief Version information for the library.
 *
 * Version format: MAJOR.MINOR.PATCH
 * - MAJOR: Incompatible API changes
 * - MINOR: New functionality, backward compatible
 * - PATCH: Bug fixes, backward compatible
 */

/* Version as a single integer for comparisons */
#define LIBRARY_NAME_VERSION_RAW ((1 << 16) | (2 << 8) | (0))  /* v1.2.0 */

/* String versions for display */
#define LIBRARY_NAME_VERSION_STRING "1.2.0"
#define LIBRARY_NAME_VERSION_MAJOR 1
#define LIBRARY_NAME_VERSION_MINOR 2
#define LIBRARY_NAME_VERSION_PATCH 0

/* Compatibility check macro */
#define LIBRARY_NAME_VERSION_CHECK(major, minor) \
    (LIBRARY_NAME_VERSION_MAJOR > (major) || \
     (LIBRARY_NAME_VERSION_MAJOR == (major) && LIBRARY_NAME_VERSION_MINOR >= (minor)))

/* Feature detection */
#if LIBRARY_NAME_VERSION_CHECK(1, 3)
    #define HAS_NEW_FEATURE 1
#endif
```

### SONAME and ABI Versioning

```c
/**
 * SONAME versioning for shared libraries.
 *
 * Linux: libfoo.so.1.2.3
 * - libfoo.so — link name (symlink)
 * - libfoo.so.1 — SONAME (embedded in executable)
 * - libfoo.so.1.2.3 — actual library file
 *
 * macOS: libfoo.1.2.3.dylib
 * - libfoo.dylib — link name
 * - libfoo.1.dylib — current version
 * - libfoo.1.2.3.dylib — actual library
 */

/* In CMakeLists.txt */
set_target_properties(library_name PROPERTIES
    VERSION ${PROJECT_VERSION}      # Actual version: 1.2.3
    SOVERSION 1                     # SONAME: 1
    PUBLIC_HEADER "include/library_name/library_name.h"
)
```

### Backward Compatibility Strategy

```c
/**
 * Add new functions without breaking old ones.
 *
 * @code
 * // Version 1.0: Original function
 * int library_process(LibraryContext* ctx, const char* in, char* out, size_t n);
 *
 * // Version 1.1: New function with extra parameter
 * int library_process_v2(LibraryContext* ctx, const char* in, size_t in_size,
 *                        char* out, size_t out_size, LibraryOptions* opts);
 *
 * // Keep old function, mark as deprecated
 * #define library_process(ctx, in, out, n) \
 *     library_process_deprecated(ctx, in, out, n)
 *
 * // Version 2.0: Remove old function, keep only new
 * @endcode
 */

/**
 * Deprecation wrapper — maps old name to new name.
 *
 * @deprecated Use library_process_v2() instead
 */
static inline int __attribute__((deprecated))
library_process_deprecated(LibraryContext* ctx, const char* in,
                          char* out, size_t out_size) {
    return library_process_v2(ctx, in, strlen(in), out, out_size, NULL);
}
```

## Prefix Conventions

### Rule: All public symbols use the module prefix

```c
/**
 * Naming convention for library symbols:
 *
 * All public functions, types, enums, and macros use a common prefix.
 * This prevents symbol collisions when linking multiple libraries.
 *
 * Prefix: library_name_ or lname_
 * Examples:
 *   library_name_create()
 *   library_name_destroy()
 *   LIBRARY_NAME_VERSION
 *   LibraryNameContext (type)
 *   library_name_result (enum)
 */

/* GOOD: Proper prefix */
LibraryHandle json_create(ParseConfig* cfg);
void json_destroy(LibraryHandle h);
int json_parse(LibraryHandle h, const char* input, JsonValue* out);
typedef enum JsonError JsonError;

/* BAD: No prefix, risks collision */
handle create(parseconfig* cfg);  /* Collides with other libraries */
void destroy(handle h);

/* BAD: Generic prefix */
ln_create();  /* What does "ln" mean? */
ln_parse();   /* Better to use full "library_name_" */
```

### Macro Naming

```c
/**
 * Macro naming conventions.
 *
 * Type-like macros (capitalized): LIBRARY_NAME_OPTION_A
 * Function-like macros (camelCase or lowercase_with_underscores)
 */
#define LIBRARY_NAME_OPTION_VERBOSE (1 << 0)
#define LIBRARY_NAME_OPTION_STRICT  (1 << 1)

#define LIBRARY_NAME_MAX_INPUT_SIZE (1024 * 1024)
#define LIBRARY_NAME_DEFAULT_TIMEOUT_MS 5000

/* Use enum for related constants when possible */
typedef enum {
    LIBRARY_NAME_OPTION_VERBOSE = (1 << 0),
    LIBRARY_NAME_OPTION_STRICT  = (1 << 1),
} LibraryNameOption;

/* Function-like macros — parenthesize all arguments */
#define LIBRARY_NAME_CLAMP(x, min, max) \
    ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
```

## Deprecation Pattern

```c
/**
 * @file deprecation.h
 * @brief Deprecation macros and patterns.
 *
 * Use deprecation to:
 * 1. Mark functions that will be removed in a future version
 * 2. Give users time to migrate
 * 3. Provide backward-compatible alternatives
 */

/* GCC/Clang deprecation */
#if defined(__GNUC__) || defined(__clang__)
    #define DEPRECATED __attribute__((deprecated))
    #define DEPRECATED_MSG(msg) __attribute__((deprecated(msg)))
#elif defined(_MSC_VER)
    #define DEPRECATED __declspec(deprecated)
    #define DEPRECATED_MSG(msg) __declspec(deprecated(msg))
#else
    #define DEPRECATED
    #define DEPRECATED_MSG(msg)
#endif

/**
 * Mark a function as deprecated.
 *
 * @deprecated Use library_name_new_function() instead.
 *             This function will be removed in version 3.0.
 */
DEPRECATED_MSG("Use library_name_new_function() instead")
int library_name_old_function(LibraryHandle h, int arg);
```

### Deprecation with Compatibility

```c
/**
 * Provide a compatibility layer for deprecated functions.
 *
 * This allows old code to continue working while
 * warning users that they should migrate.
 */

/* Define ALPHA_DEPRECATED to enable compatibility layer */
#ifdef ALPHA_DEPRECATED
    #define old_api_should_use_new_one 1

    /* Redirect old function to new function */
    #define old_api_function new_api_function
#endif

/**
 * For a transitional period, provide inline wrapper that warns.
 */
static inline int
old_api_function(LibraryHandle h, int arg) {
#if defined(__GNUC__) || defined(__clang__)
    #pragma GCC warning "old_api_function is deprecated, use new_api_function"
#endif
    return new_api_function(h, arg, NULL);  /* NULL = default options */
}
```

## Header Organization

### Public vs Private Headers

```
library_name/
├── include/
│   └── library_name/
│       ├── library_name.h        # Main public header
│       ├── types.h               # Public types
│       ├── errors.h              # Error codes
│       ├── version.h             # Version info
│       └── export.h              # Platform-specific macros
├── src/
│   ├── library.c                 # Implementation
│   ├── private.h                 # Private header (NOT INSTALLED)
│   ├── private_util.c
│   └── internal/
│       ├── types.h               # Internal types (NOT INSTALLED)
│       └── impl.c                # Implementation details (NOT INSTALLED)
├── tests/
└── docs/
```

### Private Header Example

```c
/**
 * @file private.h
 * @brief Private definitions — NOT part of public API.
 *
 * This header is NOT installed. It contains implementation details
 * that may change between versions without notice.
 */

#pragma once

#include "library_name.h"  /* Include public header first */

/* Internal struct definition — not visible in public headers */
struct LibraryContext {
    uint32_t magic;           /* Magic number for validation */
    void* internal_state;     /* Opaque internal pointer */
    Arena* arena;              /* Memory arena */
    LogLevel log_level;

    /* Internal-only fields */
    struct {
        bool trace_enabled;
        size_t allocation_count;
    } debug;
};

/* Internal functions — not exported */
Private_API void* library_alloc_internal(LibraryContext* ctx, size_t size);
Private_API void library_free_internal(LibraryContext* ctx, void* ptr);

/* Assert that handle is valid */
#define LIBRARY_ASSERT_VALID(ctx) \
    assert((ctx) != NULL && (ctx)->magic == LIBRARY_MAGIC)
```

### Installable vs Non-Installable Headers

```c
/* In CMakeLists.txt — separate public and private headers */

# Public headers — installed to include/
set(PUBLIC_HEADERS
    include/library_name/library_name.h
    include/library_name/types.h
    include/library_name/errors.h
    include/library_name/version.h
)

# Private headers — NOT installed, only for building
set(PRIVATE_HEADERS
    src/private.h
    src/internal.h
    src/config_parse.h
)

# Install public headers
install(FILES ${PUBLIC_HEADERS}
        DESTINATION include/library_name)

# Private headers stay in build directory
# (may be used by tests that compile against library source)
```

## Checklist

- [ ] Opaque handle types used for all public references
- [ ] Struct definitions hidden from public headers
- [ ] Symbol visibility set to hidden by default
- [ ] Only public API functions marked for export
- [ ] All public symbols use consistent prefix
- [ ] Version information available at compile and runtime
- [ ] SONAME set correctly for shared libraries
- [ ] Deprecated functions have compatibility layer or clear migration path
- [ ] Private headers clearly marked as not installed
- [ ] Internal implementation details not leaked in public headers
- [ ] Backward compatibility maintained across minor versions
- [ ] Changes to struct layout tested for ABI compatibility

## Example Prompt Snippets

**Creating a library from existing code:**
```
Create a library from /projects/mycode/ with:
- ABI-stable public API with opaque handles
- Symbol visibility set to hidden by default
- All public functions use "mycode_" prefix
- Version macros in version.h
- SONAME versioning for shared library
- Installable public headers in include/mycode/
- Private headers in src/ (not installed)
```

**Adding deprecation:**
```
Add deprecation to /projects/libfoo/
- Mark foo_old_function() as deprecated
- Provide foo_new_function() as replacement
- Add compatibility wrapper that calls new function
- Document migration path in header comments
- Remove compatibility layer in v3.0
```

**Verifying ABI stability:**
```
Check ABI stability of /projects/libbar/
- Verify no struct definitions in public headers
- Check that only public API symbols are exported
- Verify SONAME is set correctly
- Test linking against older version
- Document any ABI guarantees
```