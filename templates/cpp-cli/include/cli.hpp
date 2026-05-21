/**
 * @file cli.hpp
 * @brief Command-line argument parsing interface
 */

#pragma once

#include <string>
#include <vector>

namespace cli {

/**
 * @brief Option types for command-line parsing
 */
enum class OptionType : int {
    Help = 'h',
    Version = 'v',
    Verbose = 1000,
    Input,
    Output,
    EnableFeature,
    Quiet
};

/**
 * @brief Parsed command-line options
 */
struct [[nodiscard]] Options {
    bool help_requested = false;
    bool version_requested = false;
    bool verbose = false;
    bool enable_feature = false;
    std::string input_file;
    std::string output_file;
};

/**
 * @brief Result of argument parsing
 */
struct [[nodiscard]] ParseResult {
    Options options;
    int exit_code = 0;
    std::vector<std::string> positional_args;

    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init, modernize-use-equals-default)
    ParseResult() = default;

    /// Handle an option by its type
    void handle_option(OptionType type);
};

/**
 * @brief Parse command-line arguments
 * @param argc Argument count from main()
 * @param argv Argument vector from main()
 * @return ParseResult containing options and exit code
 */
[[nodiscard]] ParseResult parse_args(int argc, char* argv[]);

/**
 * @brief Print help message to stdout
 * @param program_name Name of the program (typically argv[0])
 */
void print_help(const char* program_name);

/**
 * @brief Print version information to stdout
 */
void print_version();

/**
 * @brief Print verbose message to stdout
 * @param message Message to print
 */
void print_verbose(const std::string& message);

}  // namespace cli