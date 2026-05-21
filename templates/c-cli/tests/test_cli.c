#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include <cstdlib>
#include <cstdio>

extern "C" {
#include "cli.h"
#include "version.h"
}

TEST_CASE("CLI argument parsing basics", "[cli]")
{
    int argc = 1;
    const char *argv0 = "test_program";
    char *argv1 = const_cast<char *>("arg1");

    SECTION("no arguments returns success and defaults")
    {
        int verbosity = 0;
        char *output_file = NULL;
        char *argv[] = {argv1};

        int result = cli_parse(argc, argv, &verbosity, &output_file);

        REQUIRE(result == CLI_EXIT_SUCCESS);
        REQUIRE(verbosity == 0);
        REQUIRE(output_file == NULL);
    }
}

TEST_CASE("CLI --help option", "[cli]")
{
    int verbosity = 0;
    char *output_file = NULL;
    char *argv[] = {const_cast<char *>("test"), const_cast<char *>("--help")};

    SECTION("--help returns CLI_EXIT_USAGE")
    {
        int result = cli_parse(2, argv, &verbosity, &output_file);
        REQUIRE(result == CLI_EXIT_USAGE);
    }
}

TEST_CASE("CLI --version option", "[cli]")
{
    int verbosity = 0;
    char *output_file = NULL;
    char *argv[] = {const_cast<char *>("test"), const_cast<char *>("--version")};

    SECTION("--version returns CLI_EXIT_VERSION")
    {
        int result = cli_parse(2, argv, &verbosity, &output_file);
        REQUIRE(result == CLI_EXIT_VERSION);
    }
}

TEST_CASE("CLI -h short option", "[cli]")
{
    int verbosity = 0;
    char *output_file = NULL;
    char *argv[] = {const_cast<char *>("test"), const_cast<char *>("-h")};

    SECTION("-h returns CLI_EXIT_USAGE")
    {
        int result = cli_parse(2, argv, &verbosity, &output_file);
        REQUIRE(result == CLI_EXIT_USAGE);
    }
}

TEST_CASE("CLI -V short option", "[cli]")
{
    int verbosity = 0;
    char *output_file = NULL;
    char *argv[] = {const_cast<char *>("test"), const_cast<char *>("-V")};

    SECTION("-V returns CLI_EXIT_VERSION")
    {
        int result = cli_parse(2, argv, &verbosity, &output_file);
        REQUIRE(result == CLI_EXIT_VERSION);
    }
}

TEST_CASE("CLI -o output file option", "[cli]")
{
    int verbosity = 0;
    char *output_file = NULL;
    char *argv[] = {
        const_cast<char *>("test"),
        const_cast<char *>("-o"),
        const_cast<char *>("output.txt")
    };

    SECTION("-o with filename returns success and stores filename")
    {
        int result = cli_parse(3, argv, &verbosity, &output_file);

        REQUIRE(result == CLI_EXIT_SUCCESS);
        REQUIRE(output_file != NULL);
        REQUIRE(strcmp(output_file, "output.txt") == 0);

        free(output_file);
    }
}

TEST_CASE("CLI --output file option", "[cli]")
{
    int verbosity = 0;
    char *output_file = NULL;
    char *argv[] = {
        const_cast<char *>("test"),
        const_cast<char *>("--output"),
        const_cast<char *>("another.txt")
    };

    SECTION("--output with filename returns success and stores filename")
    {
        int result = cli_parse(3, argv, &verbosity, &output_file);

        REQUIRE(result == CLI_EXIT_SUCCESS);
        REQUIRE(output_file != NULL);
        REQUIRE(strcmp(output_file, "another.txt") == 0);

        free(output_file);
    }
}

TEST_CASE("Version API", "[version]")
{
    SECTION("version_get_version returns non-null string")
    {
        const char *version = version_get_version();
        REQUIRE(version != NULL);
        REQUIRE(strlen(version) > 0);
    }

    SECTION("version_get_major returns 1")
    {
        REQUIRE(version_get_major() == 1);
    }

    SECTION("version_get_minor returns 0")
    {
        REQUIRE(version_get_minor() == 0);
    }

    SECTION("version_get_patch returns 0")
    {
        REQUIRE(version_get_patch() == 0);
    }

    SECTION("version string matches components")
    {
        char expected[32];
        snprintf(expected, sizeof(expected), "%d.%d.%d",
                 version_get_major(),
                 version_get_minor(),
                 version_get_patch());

        REQUIRE(strcmp(version_get_version(), expected) == 0);
    }
}

TEST_CASE("CLI usage function doesn't crash", "[cli]")
{
    SECTION("cli_usage with stdout")
    {
        cli_usage("test_program", stdout);
    }

    SECTION("cli_usage with stderr")
    {
        cli_usage("test_program", stderr);
    }
}

TEST_CASE("CLI version function doesn't crash", "[cli]")
{
    SECTION("cli_version with stdout")
    {
        cli_version("test_program", stdout);
    }

    SECTION("cli_version with stderr")
    {
        cli_version("test_program", stderr);
    }
}