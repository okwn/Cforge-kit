/*
 * mylib_handle.c - Handle creation and destruction
 *
 * This file implements the opaque handle type for mylib.
 * The context structure is defined here and is NOT exposed in the public header,
 * ensuring ABI stability and information hiding.
 *
 * Ownership model:
 *   - mylib_context_create() creates a new context and transfers ownership to caller
 *   - mylib_context_destroy() releases the context and all its resources
 */

#include "mylib/mylib.h"
#include "mylib/mylib_private.h"

#include <stdlib.h>
#include <string.h>

/* ==========================================================================
 * Handle lifecycle functions
 * ========================================================================== */

/*
 * Create a new library context.
 *
 * @param ctx Output: pointer to store the newly created context
 *
 * @return MYLIB_ERROR_NONE on success
 * @return MYLIB_ERROR_OUT_OF_MEMORY if allocation fails
 * @return MYLIB_ERROR_INVALID_ARGUMENT if ctx is NULL
 *
 * Ownership: On success, *ctx points to newly allocated memory.
 *            Caller must call mylib_context_destroy() to release.
 */
mylib_error mylib_context_create(mylib_context *ctx)
{
    if (ctx == NULL) {
        return MYLIB_ERROR_INVALID_ARGUMENT;
    }

    /* Allocate the context structure */
    mylib_context_t *new_ctx = (mylib_context_t *)malloc(sizeof(mylib_context_t));
    if (new_ctx == NULL) {
        return MYLIB_ERROR_OUT_OF_MEMORY;
    }

    /* Initialize the context */
    memset(new_ctx, 0, sizeof(mylib_context_t));
    new_ctx->magic = MYLIB_MAGIC;
    new_ctx->last_error = MYLIB_ERROR_NONE;
    new_ctx->some_state = 0;

    *ctx = new_ctx;
    return MYLIB_ERROR_NONE;
}

/*
 * Destroy a library context.
 *
 * @param ctx Context to destroy. If NULL, function does nothing.
 *
 * Ownership: Releases all resources held by the context.
 *            After this call, the context pointer is invalid.
 */
void mylib_context_destroy(mylib_context ctx)
{
    if (ctx == NULL) {
        return;
    }

    /* Validate magic number before destroying */
    if (ctx->magic != MYLIB_MAGIC) {
        /* Invalid context - this is a programming error */
        /* In debug builds, we could assert or log */
        return;
    }

    /* Clear sensitive data before freeing */
    ctx->last_error = MYLIB_ERROR_NONE;
    ctx->some_state = 0;
    ctx->magic = 0;

    /* Free the context */
    free(ctx);
}