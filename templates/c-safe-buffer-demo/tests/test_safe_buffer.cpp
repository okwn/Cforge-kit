#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "safe_buffer.h"
}

TEST_CASE("Buffer initialization", "[safe_buffer]")
{
    char memory[100];
    safe_buffer_t buf;

    SECTION("valid initialization succeeds")
    {
        safe_buffer_result_t result = safe_buffer_init(&buf, memory, sizeof(memory));
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(buf.data == memory);
        REQUIRE(buf.capacity == sizeof(memory));
        REQUIRE(buf.size == 0);
    }

    SECTION("NULL buffer fails")
    {
        safe_buffer_result_t result = safe_buffer_init(NULL, memory, sizeof(memory));
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }

    SECTION("NULL data fails")
    {
        safe_buffer_result_t result = safe_buffer_init(&buf, NULL, sizeof(memory));
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }

    SECTION("zero capacity fails")
    {
        safe_buffer_result_t result = safe_buffer_init(&buf, memory, 0);
        REQUIRE(result == SAFE_BUFFER_ERR_INVALID_ARG);
    }
}

TEST_CASE("Buffer clear", "[safe_buffer]")
{
    char memory[64];
    safe_buffer_t buf;
    safe_buffer_init(&buf, memory, sizeof(memory));

    SECTION("clear empty buffer succeeds")
    {
        safe_buffer_result_t result = safe_buffer_clear(&buf);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(buf.size == 0);
    }

    SECTION("clear buffer with content succeeds")
    {
        safe_buffer_append_string(&buf, "test", NULL);
        REQUIRE(buf.size > 0);

        safe_buffer_result_t result = safe_buffer_clear(&buf);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(buf.size == 0);
    }

    SECTION("clear NULL buffer fails")
    {
        safe_buffer_result_t result = safe_buffer_clear(NULL);
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("Append character", "[safe_buffer]")
{
    char memory[10];
    safe_buffer_t buf;
    safe_buffer_init(&buf, memory, sizeof(memory));

    SECTION("append single character succeeds")
    {
        safe_buffer_result_t result = safe_buffer_append_char(&buf, 'A');
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(buf.size == 1);
        REQUIRE(buf.data[0] == 'A');
    }

    SECTION("append fills buffer correctly")
    {
        for (int i = 0; i < 9; i++) {
            safe_buffer_result_t result = safe_buffer_append_char(&buf, 'X');
            REQUIRE(result == SAFE_BUFFER_OK);
        }
        REQUIRE(buf.size == 9);
        REQUIRE(!safe_buffer_is_full(&buf));
    }

    SECTION("append when full fails")
    {
        /* Fill the buffer */
        for (size_t i = 0; i < sizeof(memory); i++) {
            safe_buffer_append_char(&buf, 'X');
        }
        REQUIRE(safe_buffer_is_full(&buf));

        safe_buffer_result_t result = safe_buffer_append_char(&buf, 'Y');
        REQUIRE(result == SAFE_BUFFER_ERR_CAPACITY);
    }

    SECTION("append to NULL buffer fails")
    {
        safe_buffer_result_t result = safe_buffer_append_char(NULL, 'A');
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("Append string", "[safe_buffer]")
{
    char memory[32];
    safe_buffer_t buf;
    safe_buffer_init(&buf, memory, sizeof(memory));

    SECTION("append normal string succeeds")
    {
        size_t written = 999;
        safe_buffer_result_t result = safe_buffer_append_string(&buf, "Hello", &written);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(buf.size == 5);
        REQUIRE(written == 5);
        REQUIRE(strcmp(buf.data, "Hello") == 0);
    }

    SECTION("append empty string succeeds with zero written")
    {
        size_t written = 999;
        safe_buffer_result_t result = safe_buffer_append_string(&buf, "", &written);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(written == 0);
    }

    SECTION("append truncation reports correctly")
    {
        size_t written = 0;
        const char *long_string = "This is a very long string that will not fit";
        safe_buffer_result_t result = safe_buffer_append_string(&buf, long_string, &written);
        REQUIRE(result == SAFE_BUFFER_ERR_CAPACITY || result == SAFE_BUFFER_ERR_TRUNCATED);
        REQUIRE(written < strlen(long_string));
    }

    SECTION("append NULL string fails")
    {
        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_string(&buf, NULL, &written);
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }

    SECTION("append to NULL buffer fails")
    {
        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_string(NULL, "test", &written);
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("Append format", "[safe_buffer]")
{
    char memory[64];
    safe_buffer_t buf;
    safe_buffer_init(&buf, memory, sizeof(memory));

    SECTION("append simple format succeeds")
    {
        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_format(&buf, &written, "Test %d", 42);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(written > 0);
        REQUIRE(strstr(buf.data, "42") != nullptr);
    }

    SECTION("append format with truncation")
    {
        /* Use a small buffer */
        safe_buffer_t small_buf;
        char small_mem[8];
        safe_buffer_init(&small_buf, small_mem, sizeof(small_mem));

        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_format(&small_buf, &written,
                                                                    "Number is %d", 123456);
        /* Either truncated or capacity error */
        REQUIRE(result == SAFE_BUFFER_ERR_TRUNCATED || result == SAFE_BUFFER_ERR_CAPACITY);
    }

    SECTION("append NULL format fails")
    {
        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_format(&buf, &written, NULL);
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }

    SECTION("append to NULL buffer fails")
    {
        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_format(NULL, &written, "Test");
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("Buffer query functions", "[safe_buffer]")
{
    char memory[32];
    safe_buffer_t buf;
    safe_buffer_init(&buf, memory, sizeof(memory));

    SECTION("empty buffer reports correctly")
    {
        REQUIRE(safe_buffer_is_empty(&buf) == 1);
        REQUIRE(safe_buffer_length(&buf) == 0);
        REQUIRE(safe_buffer_remaining(&buf) == sizeof(memory));

        safe_buffer_append_string(&buf, "content", NULL);
        REQUIRE(safe_buffer_is_empty(&buf) == 0);
        REQUIRE(safe_buffer_length(&buf) == 7);
        REQUIRE(safe_buffer_remaining(&buf) == sizeof(memory) - 7);
    }

    SECTION("full buffer reports correctly")
    {
        while (!safe_buffer_is_full(&buf)) {
            safe_buffer_append_char(&buf, 'X');
        }
        REQUIRE(safe_buffer_is_full(&buf) == 1);
        REQUIRE(safe_buffer_remaining(&buf) == 0);
    }

    SECTION("NULL buffer returns safe defaults")
    {
        REQUIRE(safe_buffer_length(NULL) == 0);
        REQUIRE(safe_buffer_remaining(NULL) == 0);
        REQUIRE(safe_buffer_is_empty(NULL) == 1);
        REQUIRE(safe_buffer_is_full(NULL) == 0);
    }
}

TEST_CASE("safe_strcpy", "[safe_buffer]")
{
    char dest[16];
    size_t written;

    SECTION("normal copy succeeds")
    {
        written = safe_strcpy(dest, sizeof(dest), "Hello");
        REQUIRE(written == 5);
        REQUIRE(strcmp(dest, "Hello") == 0);
    }

    SECTION("empty string copy succeeds")
    {
        written = safe_strcpy(dest, sizeof(dest), "");
        REQUIRE(written == 0);
        REQUIRE(strcmp(dest, "") == 0);
    }

    SECTION("truncation works correctly")
    {
        written = safe_strcpy(dest, sizeof(dest), "This is a long string");
        REQUIRE(written == 15); /* sizeof(dest) - 1 */
        REQUIRE(dest[sizeof(dest) - 1] == '\0'); /* Still null-terminated */
    }

    SECTION("NULL handling")
    {
        written = safe_strcpy(NULL, 10, "test");
        REQUIRE(written == 0);

        written = safe_strcpy(dest, 0, "test");
        REQUIRE(written == 0);

        written = safe_strcpy(dest, sizeof(dest), NULL);
        REQUIRE(written == 0);
    }
}

TEST_CASE("safe_strcpy_s", "[safe_buffer]")
{
    char dest[16];
    int truncated;

    SECTION("normal copy succeeds without truncation")
    {
        safe_buffer_result_t result = safe_strcpy_s(dest, sizeof(dest), "Hello", &truncated);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(truncated == 0);
        REQUIRE(strcmp(dest, "Hello") == 0);
    }

    SECTION("truncation detected correctly")
    {
        safe_buffer_result_t result = safe_strcpy_s(dest, sizeof(dest),
                                                      "This string is longer than 16 chars", &truncated);
        REQUIRE(result == SAFE_BUFFER_ERR_TRUNCATED);
        REQUIRE(truncated == 1);
        REQUIRE(dest[sizeof(dest) - 1] == '\0'); /* Still null-terminated */
    }

    SECTION("NULL dest fails")
    {
        int t;
        safe_buffer_result_t result = safe_strcpy_s(NULL, sizeof(dest), "test", &t);
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }

    SECTION("NULL src fails")
    {
        int t;
        safe_buffer_result_t result = safe_strcpy_s(dest, sizeof(dest), NULL, &t);
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("safe_strcat", "[safe_buffer]")
{
    char dest[32] = "Hello";

    SECTION("normal concatenation succeeds")
    {
        size_t written = safe_strcat(dest, sizeof(dest), " World");
        REQUIRE(written == 6);
        REQUIRE(strcmp(dest, "Hello World") == 0);
    }

    SECTION("concatenation with truncation")
    {
        size_t written = safe_strcat(dest, sizeof(dest), " - This is a very long string");
        /* Returns number of chars actually appended */
        REQUIRE(written < strlen(" - This is a very long string"));
        /* But dest is properly null-terminated and fits */
        REQUIRE(dest[sizeof(dest) - 1] == '\0');
    }

    SECTION("NULL handling")
    {
        size_t written = safe_strcat(NULL, sizeof(dest), "test");
        REQUIRE(written == 0);

        written = safe_strcat(dest, sizeof(dest), NULL);
        REQUIRE(written == 0);
    }
}

TEST_CASE("safe_strcat_s", "[safe_buffer]")
{
    char dest[32] = "Hello";
    int truncated;

    SECTION("normal concatenation succeeds")
    {
        safe_buffer_result_t result = safe_strcat_s(dest, sizeof(dest), " World", &truncated);
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(truncated == 0);
        REQUIRE(strcmp(dest, "Hello World") == 0);
    }

    SECTION("truncation detected")
    {
        safe_buffer_result_t result = safe_strcat_s(dest, sizeof(dest),
                                                      " - This is a very long string that will overflow", &truncated);
        REQUIRE(result == SAFE_BUFFER_ERR_TRUNCATED);
        REQUIRE(truncated == 1);
    }
}

TEST_CASE("safe_memcpy", "[safe_buffer]")
{
    uint8_t dest[32] = {0};
    const uint8_t src[] = {1, 2, 3, 4, 5};

    SECTION("normal copy succeeds")
    {
        safe_buffer_result_t result = safe_memcpy(dest, sizeof(dest), src, sizeof(src));
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(memcmp(dest, src, sizeof(src)) == 0);
    }

    SECTION("count exceeding dest_size fails")
    {
        safe_buffer_result_t result = safe_memcpy(dest, 3, src, sizeof(src));
        REQUIRE(result == SAFE_BUFFER_ERR_CAPACITY);
    }

    SECTION("NULL handling")
    {
        safe_buffer_result_t result = safe_memcpy(NULL, sizeof(dest), src, sizeof(src));
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);

        result = safe_memcpy(dest, sizeof(dest), NULL, sizeof(src));
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("safe_memset", "[safe_buffer]")
{
    uint8_t dest[16] = {0};

    SECTION("normal set succeeds")
    {
        safe_buffer_result_t result = safe_memset(dest, sizeof(dest), 0xAA, 8);
        REQUIRE(result == SAFE_BUFFER_OK);
        for (int i = 0; i < 8; i++) {
            REQUIRE(dest[i] == 0xAA);
        }
    }

    SECTION("count exceeding dest_size fails")
    {
        safe_buffer_result_t result = safe_memset(dest, 8, 0xBB, 16);
        REQUIRE(result == SAFE_BUFFER_ERR_CAPACITY);
    }

    SECTION("NULL dest fails")
    {
        safe_buffer_result_t result = safe_memset(NULL, sizeof(dest), 0xCC, sizeof(dest));
        REQUIRE(result == SAFE_BUFFER_ERR_NULL_PTR);
    }
}

TEST_CASE("Boundary conditions", "[safe_buffer]")
{
    char tiny[4];
    safe_buffer_t buf;
    safe_buffer_init(&buf, tiny, sizeof(tiny));

    SECTION("single character buffer")
    {
        safe_buffer_t single;
        char one_byte[1];
        safe_buffer_init(&single, one_byte, sizeof(one_byte));

        safe_buffer_result_t result = safe_buffer_append_char(&single, 'A');
        REQUIRE(result == SAFE_BUFFER_OK);
        REQUIRE(single.size == 1);
        REQUIRE(single.data[0] == 'A');

        /* Adding another should fail (no room for char + null) */
        result = safe_buffer_append_char(&single, 'B');
        REQUIRE(result == SAFE_BUFFER_ERR_CAPACITY);
    }

    SECTION("very small string truncation")
    {
        safe_buffer_t small;
        char small_mem[4];
        safe_buffer_init(&small, small_mem, sizeof(small_mem));

        size_t written = 0;
        safe_buffer_result_t result = safe_buffer_append_string(&small, "Hello", &written);
        /* Should be truncated */
        REQUIRE(result == SAFE_BUFFER_ERR_CAPACITY || result == SAFE_BUFFER_ERR_TRUNCATED);
    }
}