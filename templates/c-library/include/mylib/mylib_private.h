/*
 * mylib_private.h - Internal implementation details
 *
 * This header exposes the internal structure of mylib_context_t to
 * implementation files. It is NOT part of the public API and should
 * NOT be included by library users.
 *
 * This file ensures ABI stability: users of the library only see
 * the opaque mylib_context type (a pointer to an incomplete struct),
 * while implementation files can access the full structure.
 */

#ifndef MYLIB_PRIVATE_H
#define MYLIB_PRIVATE_H

#include <stdint.h>

#include "mylib/mylib.h"

/* Magic number for context validation */
#define MYLIB_MAGIC 0xDEADBEEF

/*
 * Internal context structure.
 * Defined here so that multiple implementation files can access it,
 * but users of the library only see the opaque mylib_context type.
 */
typedef struct mylib_context_t {
    uint32_t magic;
    mylib_error last_error;
    int some_state;
} mylib_context_t;

/*
 * Internal validation: check if context is valid.
 * Returns 1 if valid, 0 if invalid.
 */
static inline int _mylib_context_is_valid(mylib_context ctx)
{
    return ctx != NULL && ctx->magic == MYLIB_MAGIC;
}

#endif /* MYLIB_PRIVATE_H */
