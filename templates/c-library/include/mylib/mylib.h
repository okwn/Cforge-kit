/*
 * mylib.h - Public API for mylib
 *
 * This is an ABI-stable C library interface using opaque handle types.
 * The internal structure is hidden from users of the library.
 *
 * Version: 1.0.0
 */

#ifndef MYLIB_H
#define MYLIB_H

#include <stddef.h>
#include <stdint.h>

#include "mylib/export.h"

/*
 * Opaque handle type - users of the library only see this as a pointer.
 * The actual structure is defined in the implementation file (mylib_handle.c)
 * and is not exposed in the public header.
 */
typedef struct mylib_context_t *mylib_context;

/*
 * Error codes returned by library functions.
 */
typedef enum mylib_error_t {
    MYLIB_ERROR_NONE = 0,
    MYLIB_ERROR_INVALID_ARGUMENT = 1,
    MYLIB_ERROR_OUT_OF_MEMORY = 2,
    MYLIB_ERROR_ALREADY_INITIALIZED = 3,
    MYLIB_ERROR_NOT_INITIALIZED = 4,
    MYLIB_ERROR_BUFFER_TOO_SMALL = 5,
    MYLIB_ERROR_INTERNAL = 99
} mylib_error;

/*
 * Library version information
 */
MYLIB_API uint32_t mylib_get_version_major(void);
MYLIB_API uint32_t mylib_get_version_minor(void);
MYLIB_API uint32_t mylib_get_version_patch(void);

/*
 * Get a version string.
 * Returns a statically allocated string.
 * Ownership: The string is owned by the library and must not be freed.
 */
MYLIB_API const char *mylib_get_version_string(void);

/*
 * Initialize the library.
 * Must be called before any other library functions.
 *
 * Returns: MYLIB_ERROR_NONE on success, or an error code on failure.
 *
 * Ownership: This function does not transfer ownership of any resources.
 */
MYLIB_API mylib_error mylib_init(void);

/*
 * Shutdown the library.
 * Must be called when done using the library to clean up resources.
 *
 * Ownership: This function releases all resources held by the library.
 * After calling this, no other library functions should be called except mylib_init().
 */
MYLIB_API void mylib_shutdown(void);

/*
 * Create a new library context.
 *
 * @param ctx Output: pointer to store the newly created context.
 *
 * @return MYLIB_ERROR_NONE on success
 * @return MYLIB_ERROR_OUT_OF_MEMORY if allocation fails
 * @return MYLIB_ERROR_INVALID_ARGUMENT if ctx is NULL
 *
 * Ownership: On success, *ctx holds a reference to a newly allocated context.
 *            The caller must release it with mylib_context_destroy().
 */
MYLIB_API mylib_error mylib_context_create(mylib_context *ctx);

/*
 * Destroy a library context.
 *
 * @param ctx Context to destroy. If NULL, this function does nothing.
 *
 * Ownership: Releases all resources held by the context.
 *            After this call, the context pointer is invalid.
 */
MYLIB_API void mylib_context_destroy(mylib_context ctx);

/*
 * Process data using the context.
 *
 * @param ctx     Valid library context
 * @param input   Input data buffer
 * @param input_len Length of input data in bytes
 * @param output  Output buffer
 * @param output_len Size of output buffer in bytes
 * @param actual_output_len Output: actual number of bytes written to output
 *
 * @return MYLIB_ERROR_NONE on success
 * @return MYLIB_ERROR_INVALID_ARGUMENT if ctx or input is NULL
 * @return MYLIB_ERROR_NOT_INITIALIZED if ctx is not valid
 * @return MYLIB_ERROR_BUFFER_TOO_SMALL if output buffer is too small
 *
 * Ownership: No ownership transfer. The output buffer is owned by the caller.
 */
MYLIB_API mylib_error mylib_process(
    mylib_context ctx,
    const uint8_t *input,
    size_t input_len,
    uint8_t *output,
    size_t output_len,
    size_t *actual_output_len
);

/*
 * Get the last error code for a context.
 *
 * @param ctx Valid library context
 *
 * @return The last error code, or MYLIB_ERROR_INVALID_ARGUMENT if ctx is NULL
 *
 * Ownership: This function does not transfer ownership.
 */
MYLIB_API mylib_error mylib_get_error(mylib_context ctx);

/*
 * Get a human-readable error message.
 *
 * @param error Error code
 *
 * @return Static string describing the error. Never NULL.
 *
 * Ownership: The returned string is statically allocated and must not be freed.
 */
MYLIB_API const char *mylib_error_string(mylib_error error);

#endif /* MYLIB_H */