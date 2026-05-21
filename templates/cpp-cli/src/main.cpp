/**
 * @file main.cpp
 * @brief Application entry point for cpp-cli
 */

#include <memory>
#include <string>
#include <vector>

#include "cli.hpp"
#include "version.hpp"

namespace {
[[nodiscard]] auto parse_arguments(int argc, char* argv[]) -> cli::ParseResult {
    return cli::parse_args(argc, argv);
}
}  // namespace

int main(int argc, char* argv[]) {
    const auto result = parse_arguments(argc, argv);

    if (result.exit_code != 0) {
        return result.exit_code;
    }

    if (result.options.help_requested) {
        cli::print_help(argv[0]);
        return 0;
    }

    if (result.options.version_requested) {
        cli::print_version();
        return 0;
    }

    // Verbose output if requested
    if (result.options.verbose) {
        cli::print_verbose("Application started");
        cli::print_verbose("Input file: " + result.options.input_file);
        cli::print_verbose("Output file: " + result.options.output_file);
        if (result.options.enable_feature) {
            cli::print_verbose("Feature flag: enabled");
        }
    }

    // Process files if provided
    if (!result.options.input_file.empty()) {
        cli::print_verbose("Processing input...");
    }

    return 0;
}