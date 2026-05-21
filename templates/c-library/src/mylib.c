/*
 * mylib.c - Core library implementation
 *
 * Internal functions are prefixed with _mylib_ and are not exported.
 * They handle the core functionality of the library.
 */

#include "mylib/mylib.h"
#include "mylib/mylib_private.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ==========================================================================
 * Internal (private) functions - prefixed with _mylib_
 * These functions are NOT exported from the shared library.
 * ========================================================================== */

/*
 * Internal state: whether the library has been initialized.
 * Not thread-safe without external synchronization.
 */
static int g_initialized = 0;

/*
 * Internal: update context state to reflect an error.
 * This is a private helper that sets the last error.
 */
static void _mylib_set_error(mylib_context ctx, mylib_error error)
{
    if (ctx != NULL) {
        ctx->last_error = error;
    }
}

/* ==========================================================================
 * Public API implementation
 * ==========================================================================*/

/*
 * Get the library version - major component.
 */
uint32_t mylib_get_version_major(void)
{
    return 1;
}

/*
 * Get the library version - minor component.
 */
uint32_t mylib_get_version_minor(void)
{
    return 0;
}

/*
 * Get the library version - patch component.
 */
uint32_t mylib_get_version_patch(void)
{
    return 0;
}

/*
 * Get the library version string.
 */
const char *mylib_get_version_string(void)
{
    static const char version[] = "1.0.0";
    return version;
}

/*
 * Initialize the library.
 */
mylib_error mylib_init(void)
{
    if (g_initialized) {
        return MYLIB_ERROR_ALREADY_INITIALIZED;
    }

    /* Perform any global initialization here */
    g_initialized = 1;
    return MYLIB_ERROR_NONE;
}

/*
 * Shutdown the library.
 */
void mylib_shutdown(void)
{
    g_initialized = 0;
}

/*
 * Process data using the library context.
 *
 * This is a simple demonstration that copies input to output with
 * a trivial transformation (XOR with 0x42 for non-empty input).
 *
 * The actual implementation should be replaced with meaningful processing.
 */
mylib_error mylib_process(
    mylib_context ctx,
    const uint8_t *input,
    size_t input_len,
    uint8_t *output,
    size_t output_len,
    size_t *actual_output_len)
{
    /* Validate arguments */
    if (input == NULL || output == NULL || actual_output_len == NULL) {
        return MYLIB_ERROR_INVALID_ARGUMENT;
    }

    /* Validate context */
    if (!_mylib_context_is_valid(ctx)) {
        return MYLIB_ERROR_INVALID_ARGUMENT;
    }

    /* Check output buffer size */
    if (output_len < input_len) {
        _mylib_set_error(ctx, MYLIB_ERROR_BUFFER_TOO_SMALL);
        return MYLIB_ERROR_BUFFER_TOO_SMALL;
    }

    /* Copy and transform data */
    for (size_t i = 0; i < input_len; i++) {
        /* Simple XOR transform - demonstration only */
        output[i] = input[i] ^ 0x42;
    }

    *actual_output_len = input_len;
    ctx->last_error = MYLIB_ERROR_NONE;

    return MYLIB_ERROR_NONE;
}

/*
 * Get the last error for a context.
 */
mylib_error mylib_get_error(mylib_context ctx)
{
    if (ctx == NULL) {
        return MYLIB_ERROR_INVALID_ARGUMENT;
    }
    return ctx->last_error;
}

/*
 * Get a human-readable error message.
 */
const char *mylib_error_string(mylib_error error)
{
    switch (error) {
    case MYLIB_ERROR_NONE:
        return "Success";
    case MYLIB_ERROR_INVALID_ARGUMENT:
        return "Invalid argument";
    case MYLIB_ERROR_OUT_OF_MEMORY:
        return "Out of memory";
    case MYLIB_ERROR_ALREADY_INITIALIZED:
        return "Already initialized";
    case MYLIB_ERROR_NOT_INITIALIZED:
        return "Not initialized";
    case MYLIB_ERROR_BUFFER_TOO_SMALL:
        return "Buffer too small";
    case MYLIB_ERROR_INTERNAL:
        return "Internal error";
    default:
        return "Unknown error";
    }
}