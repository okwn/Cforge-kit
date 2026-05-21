/*
 * assert.h - Lightweight assert for embedded systems (no stdio)
 *
 * Unlike standard assert.h, this:
 * - Does NOT use stdio.h (not available in freestanding)
 * - Uses a minimal implementation suitable for bare-metal
 * - Can be disabled with NDEBUG (like standard C assert)
 *
 * For fatal asserts that cannot be disabled, use EMBEDDED_ASSERT_FATAL.
 */

#ifndef EMBEDDED_ASSERT_H
#define EMBEDDED_ASSERT_H

/*
 * Disable assertions if NDEBUG is defined (like standard C)
 */
#ifdef NDEBUG

#define EMBEDDED_ASSERT(expr, msg)
#define EMBEDDED_ASSERT_FATAL(expr, msg) ((void)(expr))

#else

/*
 * Minimal assertion failure handler
 * In a real embedded system, this would:
 * - Flash an LED pattern
 * - Write to a debug UART
 * - Log to a trace buffer
 * - Trigger a breakpoint
 *
 * @param expr_str  String representation of the failed expression
 * @param msg       Optional user message
 * @param file      Source file name
 * @param line      Line number
 */
void __assert_fail(
    const char *expr_str,
    const char *msg,
    const char *file,
    int line
) __attribute__((noreturn));

/*
 * Main assert macro
 *
 * @param expr  Expression to evaluate
 * @param msg   Message to display if assertion fails
 *
 * Usage:
 *   EMBEDDED_ASSERT(ptr != NULL, "Pointer must not be NULL");
 *   EMBEDDED_ASSERT(count < MAX_COUNT, "Buffer overflow prevented");
 */
#define EMBEDDED_ASSERT(expr, msg) \
    ((expr) ? (void)0 : __assert_fail(#expr, msg, __FILE__, __LINE__))

/*
 * Fatal assertion that cannot be disabled
 *
 * Use this for critical checks that must always be enforced.
 *
 * @param expr  Expression to evaluate
 * @param msg   Message to display if assertion fails
 *
 * After triggering, enters infinite loop to prevent further execution.
 */
#define EMBEDDED_ASSERT_FATAL(expr, msg) \
    do { \
        if (!(expr)) { \
            __assert_fail(#expr, msg, __FILE__, __LINE__); \
            while (1) { __asm__ volatile ("wfi"); } \
        } \
    } while (0)

#endif /* NDEBUG */

/*
 * Static assertion (compile-time)
 *
 * Use this to validate conditions at compile time that cannot be checked
 * at runtime in a freestanding environment.
 *
 * Usage:
 *   EMBEDDED_STATIC_ASSERT(sizeof(int) == 4, "int must be 32 bits");
 *   EMBEDDED_STATIC_ASSERT(sizeof(void*) == 8, "Only 64-bit pointers supported");
 */
#define EMBEDDED_STATIC_ASSERT(expr, msg) \
    _Static_assert(expr, msg)

#endif /* EMBEDDED_ASSERT_H */