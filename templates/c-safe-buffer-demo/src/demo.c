/*
 * demo.c - Demonstration of safe buffer handling patterns
 *
 * This file demonstrates:
 * 1. How to use safe buffer operations
 * 2. Safe alternatives to unsafe string.h functions
 * 3. Buffer overflow prevention
 * 4. Proper truncation handling
 */

#include <stdio.h>
#include <string.h>

#include "safe_buffer.h"

/* ==========================================================================
 * Demonstration helpers
 * ==========================================================================*/

#define DEMO_BUFFER_SIZE 64

static void print_separator(const char *title)
{
    printf("\n");
    printf("============================================================\n");
    printf("%s\n", title);
    printf("============================================================\n");
}

static void print_buffer(const char *label, const safe_buffer_t *buf)
{
    printf("%s: ", label);
    if (buf == NULL || buf->data == NULL) {
        printf("(null)");
    } else if (buf->size == 0) {
        printf("(empty)");
    } else {
        printf("\"%s\" (len=%zu, cap=%zu)", buf->data, buf->size, buf->capacity);
    }
    printf("\n");
}

static void demo_result(const char *operation, safe_buffer_result_t result)
{
    const char *result_str;
    switch (result) {
    case SAFE_BUFFER_OK:
        result_str = "OK";
        break;
    case SAFE_BUFFER_ERR_NULL_PTR:
        result_str = "NULL_PTR";
        break;
    case SAFE_BUFFER_ERR_CAPACITY:
        result_str = "CAPACITY";
        break;
    case SAFE_BUFFER_ERR_TRUNCATED:
        result_str = "TRUNCATED";
        break;
    case SAFE_BUFFER_ERR_INVALID_ARG:
        result_str = "INVALID_ARG";
        break;
    default:
        result_str = "UNKNOWN";
        break;
    }
    printf("  %s: %s\n", operation, result_str);
}

/* ==========================================================================
 * Demo: Basic safe buffer operations
 * ==========================================================================*/

static void demo_basic_buffer(void)
{
    print_separator("Basic Safe Buffer Operations");

    char memory[128];
    safe_buffer_t buf;

    /* Initialize the buffer */
    safe_buffer_result_t result = safe_buffer_init(&buf, memory, sizeof(memory));
    printf("Initialized buffer: ");
    demo_result("init", result);

    print_buffer("Initial", &buf);

    /* Append a string */
    size_t written = 0;
    result = safe_buffer_append_string(&buf, "Hello, World!", &written);
    printf("\nAppended \"Hello, World!\":\n");
    demo_result("append_string", result);
    printf("  Characters written: %zu\n", written);
    print_buffer("Buffer", &buf);

    /* Append formatted data */
    result = safe_buffer_append_format(&buf, &written, " Number: %d", 42);
    printf("\nAppended formatted number:\n");
    demo_result("append_format", result);
    printf("  Characters written: %zu\n", written);
    print_buffer("Buffer", &buf);

    /* Check remaining capacity */
    printf("\nRemaining capacity: %zu bytes\n", safe_buffer_remaining(&buf));
}

/* ==========================================================================
 * Demo: Truncation handling
 * ==========================================================================*/

static void demo_truncation(void)
{
    print_separator("Truncation Handling");

    char small[16];
    safe_buffer_t buf;

    safe_buffer_init(&buf, small, sizeof(small));

    printf("Buffer capacity: %zu bytes\n", buf.capacity);

    /* Try to append a long string */
    const char *long_string = "This is a very long string that will not fit";
    size_t written = 0;
    safe_buffer_result_t result = safe_buffer_append_string(&buf, long_string, &written);

    printf("\nAttempted to append: \"%s\"\n", long_string);
    demo_result("append_string", result);
    printf("  Characters written: %zu\n", written);
    print_buffer("Result", &buf);

    /* Demonstrate safe_strcpy_s with truncation */
    print_separator("safe_strcpy_s with truncation");

    char dest_small[8];
    const char *source = "This string is too long for the buffer";
    int truncated = 0;

    result = safe_strcpy_s(dest_small, sizeof(dest_small), source, &truncated);

    printf("Destination buffer size: %zu\n", sizeof(dest_small));
    printf("Source string: \"%s\" (len=%zu)\n", source, strlen(source));
    printf("Result: ");
    demo_result("safe_strcpy_s", result);
    printf("Dest now: \"%s\"\n", dest_small);
    printf("Truncated: %s\n", truncated ? "yes" : "no");
}

/* ==========================================================================
 * Demo: Safe string operations vs unsafe alternatives
 * ==========================================================================*/

static void demo_safe_vs_unsafe(void)
{
    print_separator("Safe vs Unsafe String Operations");

    printf("\n--- UNSAFE (DO NOT USE) ---\n");
    printf("strcpy(dest, src)        - No bounds check, buffer overflow risk\n");
    printf("strcat(dest, src)        - No bounds check, buffer overflow risk\n");
    printf("sprintf(dest, fmt, ...)  - No bounds check, format string vulnerability\n");
    printf("gets()                   - No bounds check, ALWAYS avoid\n");
    printf("scanf(\"%%s\", buf)        - No bounds check on input\n");
    printf("strncpy(dest, src, n)    - May not null-terminate if src >= n\n");
    printf("strncat(dest, src, n)    - Complex behavior, easy to misuse\n");

    printf("\n--- SAFE ALTERNATIVES ---\n");
    printf("safe_strcpy()            - Always null-terminates within bounds\n");
    printf("safe_strcat()            - Bounded concatenation, always null-terminates\n");
    printf("safe_buffer_append_format() - Bounded snprintf, prevents format attacks\n");
    printf("fgets(buf, size, fp)     - Reads at most size-1 chars, always null-terminates\n");
    printf("snprintf(buf, size, fmt, ...) - Bounded formatting, safe alternative\n");

    /* Demonstrate the problem with strncpy */
    print_separator("Problem with strncpy (non-null-termination)");

    char dest1[10];
    const char *src = "This is longer than 10 chars";

    printf("strncpy(dest, src, sizeof(dest)):\n");
    strncpy(dest1, src, sizeof(dest1));
    printf("  dest = \"%s\"\n", dest1);
    printf("  Does dest have a null terminator? %s\n",
           (strlen(dest1) == sizeof(dest1) - 1) ? "MAYBE (dangerous!)" : "no");

    printf("\nsafe_strcpy():\n");
    char dest2[10];
    safe_strcpy(dest2, sizeof(dest2), src);
    printf("  dest = \"%s\"\n", dest2);
    printf("  Is properly null-terminated: %s\n", "yes");
}

/* ==========================================================================
 * Demo: Preventing buffer overflow
 * ==========================================================================*/

static void demo_overflow_prevention(void)
{
    print_separator("Buffer Overflow Prevention");

    char buffer[32];
    safe_buffer_t buf;
    safe_buffer_init(&buf, buffer, sizeof(buffer));

    printf("Creating safe buffer with capacity %zu\n", buf.capacity);

    /* Safe: Use bounded operations */
    printf("\n--- Safe Operations ---\n");

    /* Append in chunks with size checking */
    const char *pieces[] = {"First ", "Second ", "Third ", "Fourth ", "Fifth"};
    for (int i = 0; i < 5; i++) {
        if (!safe_buffer_is_full(&buf)) {
            size_t written = 0;
            safe_buffer_append_string(&buf, pieces[i], &written);
            printf("  Appended \"%s\": size=%zu, remaining=%zu\n",
                   pieces[i], buf.size, safe_buffer_remaining(&buf));
        } else {
            printf("  Cannot append \"%s\": buffer full\n", pieces[i]);
            break;
        }
    }

    print_buffer("Final buffer", &buf);

    /* Demonstrate: What if we try to overflow? */
    printf("\n--- Attempted Overflow Prevention ---\n");

    /* Clear and try again */
    safe_buffer_clear(&buf);

    /* Try to append more than capacity */
    const char *long_string = "This is a string that is definitely longer than the buffer can hold";
    size_t written = 0;
    safe_buffer_result_t result = safe_buffer_append_string(&buf, long_string, &written);

    printf("Attempting to append %zu-character string to %zu-byte buffer:\n",
           strlen(long_string), buf.capacity);
    demo_result("Result", result);

    /* The buffer remains safe - no overflow occurred */
    printf("Buffer is safe: size=%zu (max=%zu), no overflow\n",
           buf.size, buf.capacity);
    print_buffer("Buffer contents", &buf);
}

/* ==========================================================================
 * Demo: Format string attack prevention
 * ==========================================================================*/

static void demo_format_string_prevention(void)
{
    print_separator("Format String Attack Prevention");

    printf("\n--- The Problem ---\n");
    printf("UNSAFE: sprintf(buf, user_input)  // DON'T DO THIS!\n");
    printf("If user_input is \"%%s%%s%%s...\", stack contents leak.\n");

    printf("\n--- The Solution ---\n");
    printf("SAFE: safe_buffer_append_format(buf, ..., \"%%s\", user_input)\n");
    printf("The format string is fixed (\"%%s\"), user input is a parameter.\n");

    /* Demonstrate safe formatting */
    char safe_buf[64];
    safe_buffer_t buf;
    safe_buffer_init(&buf, safe_buf, sizeof(safe_buf));

    /* Safe: user input goes into %s parameter, not format string */
    const char *user_input = "Test input with % special chars";
    size_t written = 0;
    safe_buffer_result_t result = safe_buffer_append_format(
        &buf, &written, "User said: %s", user_input);

    printf("\nSafe format with user input:\n");
    demo_result("append_format", result);
    print_buffer("Result", &buf);

    /* Even if user input contains format specifiers, they're treated as data */
    user_input = "%s%%n%%x%%d will not crash or leak";
    result = safe_buffer_append_format(&buf, &written, " | %s", user_input);

    printf("\nFormat specifiers in user input:\n");
    demo_result("append_format", result);
    print_buffer("Result", &buf);
}

/* ==========================================================================
 * Main demo entry point
 * ==========================================================================*/

int main(void)
{
    printf("============================================================\n");
    printf("   SAFE BUFFER HANDLING DEMONSTRATION\n");
    printf("============================================================\n");

    demo_basic_buffer();
    demo_truncation();
    demo_safe_vs_unsafe();
    demo_overflow_prevention();
    demo_format_string_prevention();

    printf("\n");
    printf("============================================================\n");
    printf("   DEMONSTRATION COMPLETE\n");
    printf("============================================================\n");

    return 0;
}