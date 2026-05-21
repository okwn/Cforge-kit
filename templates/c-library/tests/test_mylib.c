#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cstdint>

extern "C" {
#include "mylib/mylib.h"
}

TEST_CASE("Version API", "[version]")
{
    SECTION("version numbers are correct")
    {
        REQUIRE(mylib_get_version_major() == 1);
        REQUIRE(mylib_get_version_minor() == 0);
        REQUIRE(mylib_get_version_patch() == 0);
    }

    SECTION("version string is not null")
    {
        const char *version = mylib_get_version_string();
        REQUIRE(version != nullptr);
        REQUIRE(strlen(version) > 0);
    }

    SECTION("version string matches components")
    {
        char expected[32];
        snprintf(expected, sizeof(expected), "%u.%u.%u",
                 mylib_get_version_major(),
                 mylib_get_version_minor(),
                 mylib_get_version_patch());

        REQUIRE(strcmp(mylib_get_version_string(), expected) == 0);
    }
}

TEST_CASE("Library lifecycle", "[init]")
{
    SECTION("library initializes successfully")
    {
        mylib_error result = mylib_init();
        REQUIRE(result == MYLIB_ERROR_NONE);

        mylib_shutdown();
    }
}

TEST_CASE("Context lifecycle", "[context]")
{
    mylib_init();

    SECTION("context creation succeeds")
    {
        mylib_context ctx = NULL;
        mylib_error result = mylib_context_create(&ctx);

        REQUIRE(result == MYLIB_ERROR_NONE);
        REQUIRE(ctx != nullptr);

        mylib_context_destroy(ctx);
    }

    SECTION("context creation with NULL pointer returns error")
    {
        mylib_error result = mylib_context_create(NULL);
        REQUIRE(result == MYLIB_ERROR_INVALID_ARGUMENT);
    }

    SECTION("context destruction with NULL is safe")
    {
        /* Should not crash or return error */
        mylib_context_destroy(NULL);
    }

    SECTION("double destruction is safe for NULL")
    {
        mylib_context ctx = NULL;
        mylib_context_destroy(ctx); /* First call is safe */
        mylib_context_destroy(ctx); /* Second call is also safe (NULL check) */
    }

    SECTION("valid context can be destroyed")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);
        REQUIRE(ctx != nullptr);

        mylib_context_destroy(ctx);
    }

    mylib_shutdown();
}

TEST_CASE("Process function", "[process]")
{
    mylib_init();

    SECTION("process with NULL context returns error")
    {
        uint8_t input[] = {1, 2, 3};
        uint8_t output[3];
        size_t actual = 0;

        mylib_error result = mylib_process(NULL, input, sizeof(input),
                                            output, sizeof(output), &actual);
        REQUIRE(result == MYLIB_ERROR_INVALID_ARGUMENT);
    }

    SECTION("process with NULL input returns error")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);

        uint8_t output[3];
        size_t actual = 0;

        mylib_error result = mylib_process(ctx, NULL, 3,
                                            output, sizeof(output), &actual);
        REQUIRE(result == MYLIB_ERROR_INVALID_ARGUMENT);

        mylib_context_destroy(ctx);
    }

    SECTION("process with NULL output returns error")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);

        uint8_t input[] = {1, 2, 3};
        size_t actual = 0;

        mylib_error result = mylib_process(ctx, input, sizeof(input),
                                            NULL, 0, &actual);
        REQUIRE(result == MYLIB_ERROR_INVALID_ARGUMENT);

        mylib_context_destroy(ctx);
    }

    SECTION("process with buffer too small returns error")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);

        uint8_t input[] = {1, 2, 3, 4, 5};
        uint8_t output[2]; /* Too small */
        size_t actual = 0;

        mylib_error result = mylib_process(ctx, input, sizeof(input),
                                            output, sizeof(output), &actual);
        REQUIRE(result == MYLIB_ERROR_BUFFER_TOO_SMALL);

        mylib_context_destroy(ctx);
    }

    SECTION("process with valid input and output succeeds")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);

        uint8_t input[] = {0x00, 0x01, 0x02}; /* XOR 0x42 = 0x42, 0x43, 0x40 */
        uint8_t output[3];
        size_t actual = 0;

        mylib_error result = mylib_process(ctx, input, sizeof(input),
                                            output, sizeof(output), &actual);

        REQUIRE(result == MYLIB_ERROR_NONE);
        REQUIRE(actual == sizeof(input));
        REQUIRE(output[0] == (uint8_t)(0x00 ^ 0x42));
        REQUIRE(output[1] == (uint8_t)(0x01 ^ 0x42));
        REQUIRE(output[2] == (uint8_t)(0x02 ^ 0x42));

        mylib_context_destroy(ctx);
    }

    SECTION("process with empty input succeeds")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);

        uint8_t input[] = {};
        uint8_t output[10];
        size_t actual = 0;

        mylib_error result = mylib_process(ctx, input, 0,
                                            output, sizeof(output), &actual);

        REQUIRE(result == MYLIB_ERROR_NONE);
        REQUIRE(actual == 0);

        mylib_context_destroy(ctx);
    }

    mylib_shutdown();
}

TEST_CASE("Error handling", "[error]")
{
    mylib_init();

    SECTION("error_string returns non-null for all errors")
    {
        mylib_error errors[] = {
            MYLIB_ERROR_NONE,
            MYLIB_ERROR_INVALID_ARGUMENT,
            MYLIB_ERROR_OUT_OF_MEMORY,
            MYLIB_ERROR_ALREADY_INITIALIZED,
            MYLIB_ERROR_NOT_INITIALIZED,
            MYLIB_ERROR_BUFFER_TOO_SMALL,
            MYLIB_ERROR_INTERNAL
        };

        for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); i++) {
            const char *msg = mylib_error_string(errors[i]);
            REQUIRE(msg != nullptr);
            REQUIRE(strlen(msg) > 0);
        }
    }

    SECTION("get_error with NULL context returns invalid argument")
    {
        mylib_error result = mylib_get_error(NULL);
        REQUIRE(result == MYLIB_ERROR_INVALID_ARGUMENT);
    }

    SECTION("valid context starts with no error")
    {
        mylib_context ctx = NULL;
        mylib_context_create(&ctx);

        REQUIRE(mylib_get_error(ctx) == MYLIB_ERROR_NONE);

        mylib_context_destroy(ctx);
    }

    mylib_shutdown();
}