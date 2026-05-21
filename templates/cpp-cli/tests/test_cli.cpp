/**
 * @file test_cli.cpp
 * @brief Tests for CLI argument parsing
 */

#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_message.hpp>
#include <catch2/catch_approx.hpp>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

#include "cli.hpp"

// Helper to capture parse results
namespace {

[[nodiscard]] auto parse_string(const std::vector<std::string>& args)
    -> cli::ParseResult {
    const auto argc = static_cast<int>(args.size() + 1);
    auto argv = std::make_unique<char*[]>(argc + 1);
    argv[0] = const_cast<char*>("test_program");

    for (std::size_t i = 0; i < args.size(); ++i) {
        argv[i + 1] = const_cast<char*>(args[i].c_str());
    }

    return cli::parse_args(argc, argv.get());
}

}  // namespace

TEST_CASE("Help flag short form", "[cli][help]") {
    const auto result = parse_string({"--help"});
    INFO("Exit code: " << result.exit_code);
    CHECK(result.exit_code == 0);
    CHECK(result.options.help_requested == true);
}

TEST_CASE("Help flag long form", "[cli][help]") {
    const auto result = parse_string({"-h"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.help_requested == true);
}

TEST_CASE("Version flag", "[cli][version]") {
    const auto result = parse_string({"--version"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.version_requested == true);
}

TEST_CASE("Version flag short form", "[cli][version]") {
    const auto result = parse_string({"-v"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.version_requested == true);
}

TEST_CASE("Verbose flag", "[cli][verbose]") {
    const auto result = parse_string({"--verbose"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.verbose == true);
}

TEST_CASE("Enable feature flag", "[cli][feature]") {
    const auto result = parse_string({"--enable-feat"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.enable_feature == true);
}

TEST_CASE("Input file option with value", "[cli][input]") {
    const auto result = parse_string({"--input", "/path/to/file.txt"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.input_file == "/path/to/file.txt");
}

TEST_CASE("Input file option with equals sign", "[cli][input]") {
    const auto result = parse_string({"--input=/path/to/file.txt"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.input_file == "/path/to/file.txt");
}

TEST_CASE("Input file short option with value", "[cli][input]") {
    // -i requires special handling in test since it has argument
    const auto result = parse_string({"-i", "/path/to/file.txt"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.input_file == "/path/to/file.txt");
}

TEST_CASE("Output file option", "[cli][output]") {
    const auto result = parse_string({"--output", "/path/to/output.txt"});
    CHECK(result.exit_code == 0);
    CHECK(result.options.output_file == "/path/to/output.txt");
}

TEST_CASE("Multiple options combined", "[cli][options]") {
    const auto result = parse_string({
        "--verbose",
        "--input", "/path/to/input.txt",
        "--output", "/path/to/output.txt"
    });
    CHECK(result.exit_code == 0);
    CHECK(result.options.verbose == true);
    CHECK(result.options.input_file == "/path/to/input.txt");
    CHECK(result.options.output_file == "/path/to/output.txt");
}

TEST_CASE("Positional arguments", "[cli][positional]") {
    const auto result = parse_string({
        "--verbose",
        "file1.txt",
        "file2.txt"
    });
    CHECK(result.exit_code == 0);
    CHECK(result.options.verbose == true);
    CHECK(result.positional_args.size() == 2);
    CHECK(result.positional_args[0] == "file1.txt");
    CHECK(result.positional_args[1] == "file2.txt");
}

TEST_CASE("Unknown option returns error", "[cli][error]") {
    const auto result = parse_string({"--unknown-option"});
    CHECK(result.exit_code != 0);
}

TEST_CASE("Option requiring argument without value returns error", "[cli][error]") {
    const auto result = parse_string({"--input"});
    CHECK(result.exit_code != 0);
}

TEST_CASE("Empty arguments are valid", "[cli][edge]") {
    const auto result = parse_string({});
    CHECK(result.exit_code == 0);
    CHECK(result.options.help_requested == false);
    CHECK(result.options.version_requested == false);
}