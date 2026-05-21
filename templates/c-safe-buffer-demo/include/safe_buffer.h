/*
 * safe_buffer.h - Safe buffer handling API
 *
 * This module provides safe buffer operations that prevent common
 * security vulnerabilities like buffer overflows, truncation, and
 * format string attacks.
 *
 * Key principles:
 * - Every buffer operation requires explicit size
 * - No unsafe string.h functions (strcpy, strcat, sprintf, etc.)
 * - All string operations use bounded alternatives
 * - Ownership is clearly documented
 */

#ifndef SAFE_BUFFER_H
#define SAFE_BUFFER_H

#include <stddef.h>
#include <stdint.h>

/* ==========================================================================
 * Buffer Structure
 * ==========================================================================*/

/**
 * Safe buffer with explicit size tracking.
 *
 * This structure wraps a buffer with its capacity, making it impossible
 * to accidentally overflow. The size field tracks how much data is in
 * the buffer, and the capacity field tracks the maximum.
 *
 * Ownership:
 *   - Caller provides the buffer memory
 *   - Caller retains ownership of the buffer
 *   - safe_buffer_t does not allocate or free memory
 */
typedef struct safe_buffer_t {
    char *data;       /* Pointer to buffer memory */
    size_t capacity;  /* Maximum capacity in bytes */
    size_t size;      /* Current size in bytes (length of content) */
} safe_buffer_t;

/**
 * Result codes for buffer operations.
 */
typedef enum safe_buffer_result_t {
    SAFE_BUFFER_OK = 0,
    SAFE_BUFFER_ERR_NULL_PTR = 1,
    SAFE_BUFFER_ERR_CAPACITY = 2,
    SAFE_BUFFER_ERR_TRUNCATED = 3,
    SAFE_BUFFER_ERR_INVALID_ARG = 4
} safe_buffer_result_t;

/* ==========================================================================
 * Buffer Initialization and Cleanup
 * ==========================================================================*/

/**
 * Initialize a safe buffer with existing memory.
 *
 * @param buf       Buffer structure to initialize
 * @param data      Pointer to caller-owned buffer memory
 * @param capacity  Size of the buffer in bytes
 *
 * @return SAFE_BUFFER_OK on success
 *
 * Note: Does NOT take ownership of data. Caller must ensure data remains
 *       valid for the lifetime of the safe_buffer_t.
 */
safe_buffer_result_t safe_buffer_init(
    safe_buffer_t *buf,
    char *data,
    size_t capacity
);

/**
 * Clear a safe buffer's contents (zero the memory).
 *
 * @param buf  Buffer to clear
 *
 * @return SAFE_BUFFER_OK on success
 *
 * Ownership: Only clears the data, does not free any memory.
 */
safe_buffer_result_t safe_buffer_clear(safe_buffer_t *buf);

/* ==========================================================================
 * Buffer Operations
 * ==========================================================================*/

/**
 * Append a character to a safe buffer.
 *
 * @param buf   Safe buffer
 * @param c     Character to append
 *
 * @return SAFE_BUFFER_OK on success
 * @return SAFE_BUFFER_ERR_CAPACITY if no room
 * @return SAFE_BUFFER_ERR_NULL_PTR if buf is NULL
 */
safe_buffer_result_t safe_buffer_append_char(
    safe_buffer_t *buf,
    char c
);

/**
 * Append a string to a safe buffer.
 *
 * @param buf     Safe buffer
 * @param str     Null-terminated string to append
 * @param written Output: number of characters written (excluding null)
 *
 * @return SAFE_BUFFER_OK on success
 * @return SAFE_BUFFER_ERR_TRUNCATED if string was truncated
 * @return SAFE_BUFFER_ERR_CAPACITY if no room (partial write)
 * @return SAFE_BUFFER_ERR_NULL_PTR if buf or str is NULL
 *
 * Note: Always null-terminates (within capacity), even on truncation.
 */
safe_buffer_result_t safe_buffer_append_string(
    safe_buffer_t *buf,
    const char *str,
    size_t *written
);

/**
 * Append a formatted string to a safe buffer (safe snprintf).
 *
 * @param buf       Safe buffer
 * @param format    Printf-style format string
 * @param written   Output: number of characters written (excluding null)
 * @param ...       Arguments for format string
 *
 * @return SAFE_BUFFER_OK on success
 * @return SAFE_BUFFER_ERR_TRUNCATED if output was truncated
 * @return SAFE_BUFFER_ERR_CAPACITY if no room
 * @return SAFE_BUFFER_ERR_NULL_PTR if buf or format is NULL
 *
 * Safety: Uses snprintf internally, preventing format string attacks.
 *         Never writes beyond buf->capacity.
 */
safe_buffer_result_t safe_buffer_append_format(
    safe_buffer_t *buf,
    size_t *written,
    const char *format,
    ...
);

/**
 * Get the current length of content in the buffer.
 *
 * @param buf  Safe buffer
 *
 * @return Current content length, or 0 if buf is NULL
 */
size_t safe_buffer_length(const safe_buffer_t *buf);

/**
 * Get the remaining capacity (bytes available for writing).
 *
 * @param buf  Safe buffer
 *
 * @return Remaining capacity, or 0 if buf is NULL
 */
size_t safe_buffer_remaining(const safe_buffer_t *buf);

/**
 * Check if the buffer is empty.
 *
 * @param buf  Safe buffer
 *
 * @return Non-zero if empty or buf is NULL, zero otherwise
 */
int safe_buffer_is_empty(const safe_buffer_t *buf);

/**
 * Check if the buffer is full.
 *
 * @param buf  Safe buffer
 *
 * @return Non-zero if full, zero if buf is NULL or has space
 */
int safe_buffer_is_full(const safe_buffer_t *buf);

/* ==========================================================================
 * Safe String Copy (standalone functions)
 * ==========================================================================*/

/**
 * Safe string copy - always null-terminates within dest size.
 *
 * @param dest      Destination buffer
 * @param dest_size Size of destination buffer in bytes
 * @param src       Source string to copy
 *
 * @return Number of characters copied (excluding null)
 *
 * Note: If src is too long, copies dest_size-1 characters and null-terminates.
 *       Use strncpy_s() for a version that returns error on truncation.
 */
size_t safe_strcpy(char *dest, size_t dest_size, const char *src);

/**
 * Safe string copy with truncation detection.
 *
 * @param dest          Destination buffer
 * @param dest_size     Size of destination buffer in bytes
 * @param src           Source string to copy
 * @param truncated     Output: set to non-zero if truncation occurred
 *
 * @return SAFE_BUFFER_OK if fully copied, SAFE_BUFFER_ERR_TRUNCATED if truncated
 */
safe_buffer_result_t safe_strcpy_s(
    char *dest,
    size_t dest_size,
    const char *src,
    int *truncated
);

/**
 * Safe string concatenate - appends src to dest within dest_size.
 *
 * @param dest      Destination buffer (must already contain a string)
 * @param dest_size Size of destination buffer in bytes
 * @param src       Source string to append
 *
 * @return Number of characters appended (excluding null)
 *
 * Note: If combined length exceeds dest_size, dest is truncated to fit.
 */
size_t safe_strcat(char *dest, size_t dest_size, const char *src);

/**
 * Safe string concatenate with truncation detection.
 *
 * @param dest          Destination buffer
 * @param dest_size     Size of destination buffer in bytes
 * @param src           Source string to append
 * @param truncated     Output: set to non-zero if truncation occurred
 *
 * @return SAFE_BUFFER_OK if fully copied, SAFE_BUFFER_ERR_TRUNCATED if truncated
 */
safe_buffer_result_t safe_strcat_s(
    char *dest,
    size_t dest_size,
    const char *src,
    int *truncated
);

/**
 * Safe memory copy - copies count bytes, handles overlapping regions.
 *
 * @param dest    Destination buffer
 * @param dest_size Size of destination buffer in bytes
 * @param src     Source buffer
 * @param count   Number of bytes to copy
 *
 * @return SAFE_BUFFER_OK on success
 * @return SAFE_BUFFER_ERR_CAPACITY if count exceeds dest_size
 * @return SAFE_BUFFER_ERR_NULL_PTR if dest or src is NULL
 */
safe_buffer_result_t safe_memcpy(
    void *dest,
    size_t dest_size,
    const void *src,
    size_t count
);

/**
 * Safe memory set - sets count bytes to a value.
 *
 * @param dest    Destination buffer
 * @param dest_size Size of destination buffer in bytes
 * @param value   Value to set (0-255)
 * @param count   Number of bytes to set
 *
 * @return SAFE_BUFFER_OK on success
 * @return SAFE_BUFFER_ERR_CAPACITY if count exceeds dest_size
 * @return SAFE_BUFFER_ERR_NULL_PTR if dest is NULL
 */
safe_buffer_result_t safe_memset(
    void *dest,
    size_t dest_size,
    uint8_t value,
    size_t count
);

#endif /* SAFE_BUFFER_H */