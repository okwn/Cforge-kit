/*
 * safe_buffer.c - Safe buffer implementation
 *
 * Implements the safe buffer API with proper bounds checking
 * and safe alternatives to unsafe string.h functions.
 */

#include "safe_buffer.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* ==========================================================================
 * Buffer Initialization and Cleanup
 * ==========================================================================*/

safe_buffer_result_t safe_buffer_init(
    safe_buffer_t *buf,
    char *data,
    size_t capacity)
{
    if (buf == NULL || data == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (capacity == 0) {
        return SAFE_BUFFER_ERR_INVALID_ARG;
    }

    buf->data = data;
    buf->capacity = capacity;
    buf->size = 0;
    buf->data[0] = '\0';

    return SAFE_BUFFER_OK;
}

safe_buffer_result_t safe_buffer_clear(safe_buffer_t *buf)
{
    if (buf == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    /* Zero the memory using our safe memset */
    if (buf->size > 0 && buf->data != NULL) {
        /* Use volatile to prevent compiler from optimizing away the clear */
        volatile size_t i;
        for (i = 0; i < buf->size; i++) {
            buf->data[i] = '\0';
        }
    }

    buf->size = 0;

    if (buf->data != NULL) {
        buf->data[0] = '\0';
    }

    return SAFE_BUFFER_OK;
}

/* ==========================================================================
 * Buffer Operations
 * ==========================================================================*/

safe_buffer_result_t safe_buffer_append_char(
    safe_buffer_t *buf,
    char c)
{
    if (buf == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (buf->data == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    /* Check if we have room for character + null terminator */
    if (buf->size >= buf->capacity) {
        return SAFE_BUFFER_ERR_CAPACITY;
    }

    /* Append the character */
    buf->data[buf->size] = c;
    buf->size++;
    buf->data[buf->size] = '\0';

    return SAFE_BUFFER_OK;
}

safe_buffer_result_t safe_buffer_append_string(
    safe_buffer_t *buf,
    const char *str,
    size_t *written)
{
    if (buf == NULL || str == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (buf->data == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    size_t chars_copied = 0;
    safe_buffer_result_t result = SAFE_BUFFER_OK;

    while (*str != '\0') {
        /* Check if we have room for this character + null terminator */
        if (buf->size >= buf->capacity) {
            result = SAFE_BUFFER_ERR_CAPACITY;
            break;
        }

        buf->data[buf->size] = *str;
        buf->size++;
        chars_copied++;
        str++;
    }

    /* Always null-terminate */
    if (buf->size < buf->capacity) {
        buf->data[buf->size] = '\0';
    } else if (buf->capacity > 0) {
        buf->data[buf->capacity - 1] = '\0';
        result = SAFE_BUFFER_ERR_TRUNCATED;
    }

    if (written != NULL) {
        *written = chars_copied;
    }

    return result;
}

safe_buffer_result_t safe_buffer_append_format(
    safe_buffer_t *buf,
    size_t *written,
    const char *format,
    ...)
{
    if (buf == NULL || format == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (buf->data == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    /* Calculate space available */
    size_t remaining = buf->capacity - buf->size;

    if (remaining == 0) {
        if (written != NULL) {
            *written = 0;
        }
        return SAFE_BUFFER_ERR_CAPACITY;
    }

    /* Use snprintf - safe bounded formatting */
    va_list args;
    va_start(args, format);

    int written_count = vsnprintf(
        buf->data + buf->size,
        remaining,
        format,
        args
    );

    va_end(args);

    if (written_count < 0) {
        /* Encoding error in format string */
        if (written != NULL) {
            *written = 0;
        }
        return SAFE_BUFFER_ERR_INVALID_ARG;
    }

    /* vsnprintf returns number of characters that WOULD be written
     * if enough space were available (excluding null terminator).
     * If returned value >= remaining, truncation occurred. */
    size_t chars_written = (size_t)written_count;

    if ((size_t)written_count >= remaining) {
        /* Truncation occurred */
        buf->size = buf->capacity - 1;
        if (written != NULL) {
            *written = remaining > 0 ? remaining - 1 : 0;
        }
        return SAFE_BUFFER_ERR_TRUNCATED;
    }

    buf->size += chars_written;

    if (written != NULL) {
        *written = chars_written;
    }

    return SAFE_BUFFER_OK;
}

size_t safe_buffer_length(const safe_buffer_t *buf)
{
    if (buf == NULL) {
        return 0;
    }
    return buf->size;
}

size_t safe_buffer_remaining(const safe_buffer_t *buf)
{
    if (buf == NULL) {
        return 0;
    }

    if (buf->capacity > buf->size) {
        return buf->capacity - buf->size;
    }
    return 0;
}

int safe_buffer_is_empty(const safe_buffer_t *buf)
{
    if (buf == NULL) {
        return 1;
    }
    return (buf->size == 0) ? 1 : 0;
}

int safe_buffer_is_full(const safe_buffer_t *buf)
{
    if (buf == NULL) {
        return 0;
    }
    return (buf->size >= buf->capacity) ? 1 : 0;
}

/* ==========================================================================
 * Safe String Operations
 * ==========================================================================*/

size_t safe_strcpy(char *dest, size_t dest_size, const char *src)
{
    if (dest == NULL || src == NULL || dest_size == 0) {
        return 0;
    }

    size_t i = 0;
    while (i < dest_size - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';

    return i;
}

safe_buffer_result_t safe_strcpy_s(
    char *dest,
    size_t dest_size,
    const char *src,
    int *truncated)
{
    if (dest == NULL || src == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (truncated != NULL) {
        *truncated = 0;
    }

    size_t i = 0;
    int was_truncated = 0;

    while (i < dest_size - 1) {
        dest[i] = src[i];
        if (src[i] == '\0') {
            break;
        }
        i++;
    }

    /* Check if we stopped because of truncation (src didn't fit) */
    if (i >= dest_size - 1 && src[i] != '\0') {
        dest[dest_size - 1] = '\0';
        was_truncated = 1;
    } else if (dest[dest_size - 1] == '\0' && src[i] != '\0') {
        /* Handle edge case where src exactly fills dest */
        was_truncated = 0;
    }

    /* If src was longer than dest_size-1, it was truncated */
    size_t src_len = 0;
    while (src[src_len] != '\0') {
        src_len++;
    }

    if (src_len > dest_size - 1 && dest_size > 0) {
        was_truncated = 1;
    }

    if (truncated != NULL) {
        *truncated = was_truncated;
    }

    return was_truncated ? SAFE_BUFFER_ERR_TRUNCATED : SAFE_BUFFER_OK;
}

size_t safe_strcat(char *dest, size_t dest_size, const char *src)
{
    if (dest == NULL || src == NULL || dest_size == 0) {
        return 0;
    }

    /* Find end of existing string */
    size_t dest_len = 0;
    while (dest[dest_len] != '\0' && dest_len < dest_size) {
        dest_len++;
    }

    /* Append src */
    size_t i = 0;
    while (dest_len + i < dest_size - 1 && src[i] != '\0') {
        dest[dest_len + i] = src[i];
        i++;
    }
    dest[dest_len + i] = '\0';

    return i;
}

safe_buffer_result_t safe_strcat_s(
    char *dest,
    size_t dest_size,
    const char *src,
    int *truncated)
{
    if (dest == NULL || src == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (truncated != NULL) {
        *truncated = 0;
    }

    /* Find end of existing string */
    size_t dest_len = 0;
    while (dest[dest_len] != '\0' && dest_len < dest_size) {
        dest_len++;
    }

    /* Calculate remaining space */
    size_t remaining = dest_size - dest_len;

    if (remaining <= 1) {
        /* No room for anything */
        if (truncated != NULL) {
            *truncated = 1;
        }
        return SAFE_BUFFER_ERR_TRUNCATED;
    }

    /* Copy as much as fits */
    size_t i = 0;
    int was_truncated = 0;
    while (i < remaining - 1) {
        dest[dest_len + i] = src[i];
        if (src[i] == '\0') {
            break;
        }
        i++;
    }

    /* Check if src was truncated */
    if (src[i] != '\0') {
        dest[dest_len + i] = '\0';
        was_truncated = 1;
    }

    if (truncated != NULL) {
        *truncated = was_truncated;
    }

    return was_truncated ? SAFE_BUFFER_ERR_TRUNCATED : SAFE_BUFFER_OK;
}

/* ==========================================================================
 * Safe Memory Operations
 * ==========================================================================*/

safe_buffer_result_t safe_memcpy(
    void *dest,
    size_t dest_size,
    const void *src,
    size_t count)
{
    if (dest == NULL || src == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (count > dest_size) {
        return SAFE_BUFFER_ERR_CAPACITY;
    }

    /* Use memcpy for non-overlapping regions.
     * For overlapping regions, use memmove instead. */
    memcpy(dest, src, count);

    return SAFE_BUFFER_OK;
}

safe_buffer_result_t safe_memset(
    void *dest,
    size_t dest_size,
    uint8_t value,
    size_t count)
{
    if (dest == NULL) {
        return SAFE_BUFFER_ERR_NULL_PTR;
    }

    if (count > dest_size) {
        return SAFE_BUFFER_ERR_CAPACITY;
    }

    memset(dest, value, count);

    return SAFE_BUFFER_OK;
}