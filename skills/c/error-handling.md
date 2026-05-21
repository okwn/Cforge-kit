# Error Handling — Error Handling Patterns in C

## Purpose

This file defines error handling conventions for C projects. It establishes patterns for error codes, errno usage, error propagation, recovery, assertions, and logging. Agents must follow these conventions when generating C code.

## Error Codes (enum-based)

### Rule: Use prefixed enum error codes per module

```c
/**
 * @file error_codes.h
 * @brief Standard error codes for the project.
 */

#ifndef ERROR_CODES_H
#define ERROR_CODES_H

#include <stdint.h>

/**
 * Success — no error occurred.
 * Use 0 for success to match POSIX convention.
 */
#define ERR_OK 0

/**
 * General error — unspecified failure.
 * Use only when no more specific error code applies.
 */
#define ERR_GENERAL (-1)

/**
 * Invalid argument passed to function.
 */
#define ERR_INVALID_ARG (-2)

/**
 * Resource not found.
 */
#define ERR_NOT_FOUND (-3)

/**
 * Operation would block (non-blocking I/O).
 */
#define ERR_WOULD_BLOCK (-4)

/**
 * Operation timed out.
 */
#define ERR_TIMED_OUT (-5)

/**
 * Out of memory.
 */
#define ERR_NO_MEMORY (-6)

/**
 * Buffer too small to hold result.
 */
#define ERR_BUFFER_TOO_SMALL (-7)

/**
 * I/O error occurred.
 */
#define ERR_IO (-8)

/**
 * Operation not supported.
 */
#define ERR_NOT_SUPPORTED (-9)

/**
 * Permission denied.
 */
#define ERR_PERMISSION (-10)

#endif /* ERROR_CODES_H */
```

### Module-Specific Error Codes

```c
/**
 * @file parser_errors.h
 * @brief Error codes specific to the parser module.
 *
 * Error codes are negative integers starting at -1000 to avoid
 * collision with common error codes.
 */

#ifndef PARSER_ERRORS_H
#define PARSER_ERRORS_H

/* Parser errors start at -1000 */
#define ERR_PARSER_BASE (-1000)

enum ParserError {
    PARSE_OK = 0,

    /* Lexer errors */
    PARSE_ERR_LEX_EOF = -1001,           /* Unexpected end of input */
    PARSE_ERR_LEX_INVALID_TOKEN = -1002, /* Invalid token character */
    PARSE_ERR_LEX_STRING_EOF = -1003,     /* Unterminated string */

    /* Syntax errors */
    PARSE_ERR_SYNTAX = -1010,            /* Generic syntax error */
    PARSE_ERR_SYNTAX_UNEXPECTED = -1011, /* Unexpected token */
    PARSE_ERR_SYNTAX_MISSING = -1012,    /* Expected token not found */

    /* Semantic errors */
    PARSE_ERR_SEMANTIC_OVERFLOW = -1020, /* Integer overflow in constant */
    PARSE_ERR_SEMANTIC_DIV_ZERO = -1021, /* Division by zero */
    PARSE_ERR_SEMANTIC_TYPE_MISMATCH = -1022,

    /* Size limits */
    PARSE_ERR_NESTING_TOO_DEEP = -1030,
    PARSE_ERR_IDENT_TOO_LONG = -1031,
    PARSE_ERR_NUM_TOO_LARGE = -1032,
};

/**
 * Get a human-readable message for a parser error code.
 * @param err Error code
 * @return Static string (never NULL, never freed)
 */
const char* parser_error_message(int err);

#endif /* PARSER_ERRORS_H */
```

### Error Code Return Pattern

```c
/**
 * Parse a JSON value from a buffer.
 *
 * @param buf Input buffer (must not be NULL)
 * @param buf_size Size of buffer in bytes
 * @param[out] result Parsed result (must not be NULL)
 * @return 0 on success, error code on failure
 *
 * Error codes:
 *   ERR_INVALID_ARG    — buf or result is NULL, or buf_size is 0
 *   PARSE_ERR_*       — Parse failure (see parser_errors.h)
 */
int json_parse(const char* buf, size_t buf_size, JsonValue* result);

/**
 * Parse implementation with consistent error code return.
 */
int json_parse(const char* buf, size_t buf_size, JsonValue* result) {
    if (buf == NULL || result == NULL || buf_size == 0) {
        return ERR_INVALID_ARG;
    }

    Parser parser;
    int err = parser_init(&parser, buf, buf_size);
    if (err != 0) {
        return err;  // Propagate initialization error
    }

    err = parse_value(&parser, result);
    if (err != 0) {
        parser_cleanup(&parser);
        return err;
    }

    parser_cleanup(&parser);
    return 0;
}
```

## errno Policy

### When to Use errno vs Return Codes

| Scenario | Approach |
|----------|----------|
| Library function that calls system functions | Set errno on failure, return -1 or NULL |
| Pure library function (no system calls) | Return error code directly, do not set errno |
| Wrapper around POSIX function | Preserve and propagate errno |
| Multi-threaded code | Use return codes; errno is thread-local but noisy |

### errno Usage Rules

```c
/**
 * @file errno_rules.h
 * @brief Guidelines for errno usage.
 *
 * # When to Use errno
 *
 * errno is appropriate when wrapping POSIX/system calls or when
 * the underlying OS APIs use errno.
 *
 * errno is NOT appropriate for pure C library code that doesn't
 * make system calls.
 *
 * # Thread Safety
 *
 * errno is thread-local, but accessing it after a function call
 * that might have modified it requires careful ordering:
 *
 * @code
 * // WRONG: errno might be changed by fprintf
 * if (fopen(path, "r") == NULL) {
 *     fprintf(stderr, "Failed: %s\n", strerror(errno));
 * }
 *
 * // RIGHT: Save errno before any other function calls
 * FILE* f = fopen(path, "r");
 * int saved_errno = errno;
 * if (f == NULL) {
 *     fprintf(stderr, "Failed: %s\n", strerror(saved_errno));
 * }
 * @endcode
 */

/**
 * Save errno immediately after a failing operation.
 * Use this pattern for any code that calls functions after the failure.
 */
#define SAVE_ERRNO int saved_errno = errno

/**
 * Example: Safe errno usage
 */
int safe_file_operation(const char* path) {
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        int saved_errno = errno;  // Save immediately
        fprintf(stderr, "Failed to open %s: %s\n", path, strerror(saved_errno));
        // ... more code that might modify errno ...
        return -1;
    }
    // ... use f ...
    fclose(f);
    return 0;
}
```

### Custom errno-Free Error Handling

For libraries that don't use system calls:

```c
/**
 * Custom error handling — no errno.
 *
 * Functions return error codes directly. No global state is modified.
 * This is preferred for thread-safe library code.
 */
typedef enum {
    HASH_OK = 0,
    HASH_ERR_NULL_PTR = -1,
    HASH_ERR_INVALID_SIZE = -2,
    HASH_ERR_OUT_OF_MEMORY = -3,
    HASH_ERR_KEY_NOT_FOUND = -4,
} HashError;

/**
 * Look up a key in the hash table.
 *
 * @param table Valid hash table handle
 * @param key Key string (must not be NULL)
 * @param[out] value Output buffer for value
 * @param[in,out] value_size On input, size of value buffer.
 *                           On output, size needed or bytes written.
 * @return HASH_OK on success, error code on failure
 *
 * @note Does not use or modify errno
 */
HashError hash_get(HashTable* table, const char* key,
                   void* value, size_t* value_size);
```

## Error Propagation

### Return -1/0/NULL vs Error Codes

| Return Type | Error Indication | Notes |
|-------------|------------------|-------|
| `int` | Return negative error code, 0 for success | Prefer negative codes |
| `void*` | Return NULL on error | Use with errno or out-param |
| `size_t` | Return (size_t)-1 on error | Only for sizes, risky |
| `bool` | Return false on error, true on success | Use with errno or out-param |

### Propagate-on-Failure Pattern

```c
/**
 * Propagate error codes through call chain.
 *
 * This function calls sub_function() which returns 0 on success,
 * negative on error. We propagate the error up unchanged.
 */
int outer_function(OuterParams* params) {
    int err;

    err = sub_function_a(params);
    if (err != 0) {
        return err;  // Propagate
    }

    err = sub_function_b(params);
    if (err != 0) {
        return err;  // Propagate
    }

    return 0;  // All succeeded
}

/**
 * Transform error codes through call chain.
 *
 * When calling a sub-function that returns different error codes,
 * transform them to your module's error codes.
 */
int my_module_operation(Params* p) {
    int err = subsystem_operation(p->subsystem_data);
    if (err < 0) {
        switch (err) {
        case SUBSYSTEM_ERR_NOT_READY:
            return ERR_EAGAIN;  // Transform to our error
        case SUBSYSTEM_ERR_NO_MEMORY:
            return ERR_NO_MEMORY;
        default:
            return ERR_GENERAL;
        }
    }
    return 0;
}
```

### Out-Parameter Pattern for Multiple Returns

```c
/**
 * Operation that can return multiple values.
 *
 * @param[out] result Primary result (may be NULL if result_ptr is set)
 * @param[out] result_ptr Secondary result (may be NULL)
 * @param[out] error_code Detailed error (may be NULL)
 * @return 0 on success, error code on failure
 *
 * @note Callers must provide at least result or result_ptr, not both NULL
 */
int complex_operation(char** result, void** result_ptr, int* error_code);

/**
 * Use pattern for complex_operation.
 */
int caller_code(void) {
    int err;
    int code;

    err = complex_operation(&result, NULL, &code);
    if (err != 0) {
        fprintf(stderr, "Operation failed with code %d: %s\n",
                code, explain_error(code));
        return err;
    }

    // Use result...
    free(result);
    return 0;
}
```

## Recovery Patterns

### Graceful Degradation

```c
/**
 * Attempt operation with fallback.
 *
 * Strategy: Try fast path first, fall back to slow path on failure.
 */
int process_with_fallback(const uint8_t* data, size_t size,
                          ProcessResult* out) {
    // Try fast SIMD path
    int err = process_simd(data, size, out);
    if (err == 0) {
        out->method = "simd";
        return 0;
    }

    // Fall back to scalar path
    err = process_scalar(data, size, out);
    if (err == 0) {
        out->method = "scalar";
        return 0;
    }

    return err;
}

/**
 * Operation with default value fallback.
 */
int get_config_value(const Config* cfg, const char* key,
                     int default_value, int* out) {
    assert(cfg != NULL);
    assert(key != NULL);
    assert(out != NULL);

    int err = config_lookup(cfg, key, out);
    if (err == CONFIG_ERR_NOT_FOUND) {
        *out = default_value;  // Use default
        return 0;  // Not an error — default was used
    }
    return err;  // Actual error
}
```

### Fallback Values

```c
/**
 * Return safe fallback on error.
 *
 * Use this pattern when the operation can fail but the caller
 * can continue with a safe default.
 */
const char* get_env_or_default(const char* key, const char* default_value) {
    const char* value = getenv(key);
    if (value != NULL && value[0] != '\0') {
        return value;
    }
    return default_value;
}

/**
 * Use sentinel value to indicate error in non-error case.
 *
 * @return Pointer to string, or empty_string() if error
 *
 * @note empty_string() returns a static "" — never NULL
 */
const char* safe_get_string(StringBuffer* sb) {
    if (sb == NULL || sb->len == 0) {
        return "";  // Empty string, not NULL
    }
    return sb->data;
}
```

## Assertions

### assert() for Invariants

```c
/**
 * Use assert() for internal invariants — never for user input.
 *
 * assert() is for programmer errors. If a user can trigger it,
 * it's not an assertion — it's a validation failure.
 */

// GOOD: Internal invariant
static void sort_array(int* arr, size_t n) {
    assert(arr != NULL);
    assert(n > 0);

    // ... sorting logic ...
    assert(is_sorted(arr, n));  // Postcondition
}

// BAD: User input validation with assert
void process_user_input(char* input) {
    assert(input != NULL);  // User can pass NULL — use error return
    // ...
}
```

### static_assert() for Compile-Time Checks

```c
/**
 * Compile-time assertions for type sizes and alignment.
 */
#include <stddef.h>
#include <stdint.h>

_Static_assert(sizeof(int) >= 4, "int must be at least 32 bits");
_Static_assert(sizeof(void*) >= 4, "Pointers must be at least 32 bits");
_Static_assert(sizeof(size_t) >= sizeof(uintptr_t), "size_t must hold pointers");

/**
 * Compile-time assertion for struct layout.
 */
_Static_assert(offsetof(struct Header, magic) == 0, "Magic must be first field");
_Static_assert(offsetof(struct Header, size) == 4, "Size must be at offset 4");

/**
 * Compile-time assertion for API compatibility.
 */
_Static_assert((ERR_OK == 0), "ERR_OK must be zero for bool conversion");

/**
 * Compile-time check enum values.
 */
typedef enum {
    FEATURE_A = 0,
    FEATURE_B = 1,
    FEATURE_C = 2,
    FEATURE_COUNT = 3,
} Feature;

_Static_assert(FEATURE_COUNT == 3, "FEATURE_COUNT must match enum");
```

### Debug vs Release Assertion Behavior

```c
/**
 * Assertion macro that can be disabled in release builds.
 */
#ifdef NDEBUG
    #define ASSERT(cond, msg) ((void)0)
    #define DEBUG_ONLY(code) ((void)0)
#else
    #define ASSERT(cond, msg) \
        ((void)((cond) || (assert_fail(#cond, msg, __FILE__, __LINE__), 0)))
    #define DEBUG_ONLY(code) code
#endif

/**
 * Log assertion failure without aborting (release mode).
 */
void assert_fail(const char* condition, const char* message,
                 const char* file, int line) {
    log_error("Assertion failed: %s (%s:%d)", condition, message, file, line);
    #ifdef NDEBUG
        // In release, continue execution but log the failure
    #else
        abort();
    #endif
}
```

## Logging

### Structured Logging Guidelines

```c
/**
 * @file logging.h
 * @brief Structured logging interface.
 *
 * # Log Levels
 *
 * | Level | When to use |
 * |-------|-------------|
 * | ERROR | Operation failed, cannot continue |
 * | WARN  | Operation failed but can continue with degraded functionality |
 * | INFO  | Significant events in normal operation |
 * | DEBUG | Detailed information for debugging |
 * | TRACE | Entry/exit of every function (high volume) |
 */

#include <stdarg.h>
#include <stdbool.h>

typedef enum {
    LOG_ERROR = 0,
    LOG_WARN = 1,
    LOG_INFO = 2,
    LOG_DEBUG = 3,
    LOG_TRACE = 4,
} LogLevel;

/**
 * Log a message with structured fields.
 *
 * @param level Log level
 * @param format Printf-style format string
 * @param ... Arguments for format string
 *
 * @note This is async-signal-safe (does not allocate memory, does not use malloc)
 */
void log_message(LogLevel level, const char* format, ...);

/**
 * Log with additional context fields.
 *
 * @param level Log level
 * @param msg Primary message
 * @param ... Key-value pairs: const char* key, value (ends with NULL)
 */
void log_with_fields(LogLevel level, const char* msg, ...);

// Example structured log calls
void example_usage(void) {
    log_message(LOG_INFO, "Connection established: remote=%s port=%d",
                "192.168.1.1", 8080);

    log_with_fields(LOG_ERROR, "Request failed",
                    "request_id", "abc123",
                    "error_code", 500,
                    "duration_ms", 150,
                    NULL);

    log_message(LOG_DEBUG, "Cache hit: key=%s value_size=%zu",
                "user:12345", (size_t)1024);
}
```

### What NOT to Log

```c
/**
 * NEVER log these:
 *
 * - Passwords, API keys, tokens, secrets
 * - Full credit card numbers (only last 4 digits)
 * - Social security numbers
 * - User data beyond what's necessary for debugging
 * - Stack traces in production (leak information)
 */

/**
 * WRONG: Logs sensitive data
 */
void bad_authenticate(const char* password) {
    log_message(LOG_ERROR, "Authentication failed for user %s, password=%s",
                username, password);  // DANGEROUS
}

/**
 * RIGHT: Log only non-sensitive information
 */
void good_authenticate(const char* password) {
    if (!verify_password(username, password)) {
        log_message(LOG_ERROR, "Authentication failed: user=%s reason=invalid_password",
                    username);
        return;
    }
}

/**
 * Sanitize data for logging.
 */
const char* sanitize_for_log(const char* str) {
    if (str == NULL) return "(null)";
    // Truncate long strings
    if (strlen(str) > 32) {
        return "(truncated)";
    }
    // Remove potentially dangerous characters
    return str;
}
```

### Log Level Control

```c
/**
 * Set minimum log level at runtime.
 */
void log_set_level(LogLevel min_level);

/**
 * Compile-time log level filtering (removes check at runtime).
 */
#ifdef LOG_LEVEL
    #if LOG_LEVEL >= LOG_DEBUG
        #define LOG_DEBUG_ENABLED 1
    #else
        #define LOG_DEBUG_ENABLED 0
    #endif
#else
    #define LOG_DEBUG_ENABLED 1  // Enabled by default in debug builds
#endif

#define LOG_DEBUG(fmt, ...) \
    do { if (LOG_DEBUG_ENABLED) log_message(LOG_DEBUG, fmt, ##__VA_ARGS__); } while(0)
```

## Checklist

- [ ] Error codes are enum-based with module-specific prefixes
- [ ] ERR_OK == 0 for direct boolean use
- [ ] Error codes documented in function headers
- [ ] errno is not used in pure library code without system calls
- [ ] errno is saved before any other function calls after a failure
- [ ] Error codes propagate unchanged or are explicitly transformed
- [ ] Assertions are used for internal invariants, not user input
- [ ] static_assert() used for compile-time checks
- [ ] Sensitive data never appears in log output
- [ ] Log levels are documented and consistently used
- [ ] Logging is async-signal-safe or documented as not

## Example Prompt Snippets

**Designing error codes for a module:**
```
Design error codes for a HTTP client library in /projects/httpclient/
- Use enum-based error codes with HTTP_ prefix
- Document each error code
- Provide error_message() function
- Include common HTTP error mappings
- Follow POSIX conventions (0 = success)
```

**Adding error propagation:**
```
Refactor /projects/parser/ to use consistent error propagation
- All public functions return int error code
- Internal functions may use assert() for invariants
- Replace all direct return -1 with proper error codes
- Add error_message() for user-friendly errors
- Test error propagation through call chain
```

**Adding structured logging:**
```
Add structured logging to /projects/network/
- Implement log levels (ERROR, WARN, INFO, DEBUG, TRACE)
- Async-signal-safe implementation
- Compile-time log level filtering
- No sensitive data in logs
- Provide log_set_level() runtime control
```
