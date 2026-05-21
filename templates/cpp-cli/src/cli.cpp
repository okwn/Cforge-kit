/**
 * @file cli.cpp
 * @brief Command-line argument parsing implementation
 */

#include "cli.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr std::size_t kMaxLineLength = 4096;

struct OptionDescriptor {
    OptionType type;
    const char* long_name;
    const char* description;
    bool has_argument;
};

constexpr OptionDescriptor kOptions[] = {
    {OptionType::Help,          "help",         "Display this help message and exit",       false},
    {OptionType::Version,      "version",      "Display version information and exit",     false},
    {OptionType::Verbose,      "verbose",       "Enable verbose output",                    false},
    {OptionType::Input,         "input",        "Input file path",                           true},
    {OptionType::Output,        "output",       "Output file path",                          true},
    {OptionType::EnableFeature, "enable-feat",  "Enable experimental feature",              false},
    {OptionType::Quiet,         "quiet",        "Suppress non-error output",                 false},
};

[[nodiscard]] constexpr auto find_option(char short_name) -> std::optional<OptionDescriptor> {
    for (const auto& opt : kOptions) {
        if (opt.type == static_cast<OptionType>(short_name)) {
            return opt;
        }
    }
    return std::nullopt;
}

[[nodiscard]] constexpr auto find_option(const char* long_name) -> std::optional<OptionDescriptor> {
    for (const auto& opt : kOptions) {
        if (std::strcmp(opt.long_name, long_name) == 0) {
            return opt;
        }
    }
    return std::nullopt;
}

[[nodiscard]] auto strip_prefix(const char* str) -> const char* {
    if (str[0] == '-' && str[1] == '-') {
        return str + 2;
    }
    if (str[0] == '-') {
        return str + 1;
    }
    return str;
}

}  // namespace

namespace cli {

void print_help(const char* program_name) {
    std::printf("Usage: %s [OPTIONS]\n", program_name);
    std::printf("A C++20 command-line application template.\n\n");
    std::printf("Options:\n");

    for (const auto& opt : kOptions) {
        const auto short_char = static_cast<char>(opt.type);
        if (std::isprint(static_cast<unsigned char>(short_char))) {
            std::printf("  -%c, --%-14s %s\n",
                       short_char,
                       opt.long_name,
                       opt.description);
        } else {
            std::printf("  --%-16s %s\n",
                       opt.long_name,
                       opt.description);
        }
    }

    std::printf("\nReport bugs to: https://github.com/example/cpp-cli/issues\n");
}

void print_version() {
    std::printf("cpp-cli %s\n", version::kVersionString);
    std::printf("Copyright (C) 2024\n");
    std::printf("License: MIT\n");
}

void print_verbose(const std::string& message) {
    std::printf("[VERBOSE] %s\n", message.c_str());
}

[[nodiscard]] ParseResult parse_args(int argc, char* argv[]) {
    ParseResult result{};

    if (argc < 1) {
        result.exit_code = 1;
        return result;
    }

    // Skip program name
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];

        // Handle non-option arguments
        if (arg[0] != '-') {
            result.positional_args.emplace_back(arg);
            continue;
        }

        const char* option_str = strip_prefix(arg);
        const char* eq_pos = std::strchr(option_str, '=');

        std::string opt_name;
        std::string opt_value;

        if (eq_pos != nullptr) {
            opt_name.assign(option_str, eq_pos - option_str);
            opt_value = eq_pos + 1;
        }

        // Try short option first (single dash, single char)
        if (arg[1] != '-' && arg[2] != '\0' && eq_pos == nullptr) {
            const char short_char = arg[1];
            if (auto opt = find_option(short_char)) {
                if (opt->has_argument) {
                    if (i + 1 < argc && argv[i + 1][0] != '-') {
                        result.options.input_file = argv[++i];
                    } else if (!opt_value.empty()) {
                        result.options.input_file = opt_value;
                    } else {
                        std::fprintf(stderr, "Error: -%c requires an argument\n", short_char);
                        result.exit_code = 1;
                        return result;
                    }
                } else {
                    result.handle_option(opt->type);
                }
                continue;
            } else {
                std::fprintf(stderr, "Error: Unknown option -%c\n", short_char);
                result.exit_code = 1;
                return result;
            }
        }

        // Handle long option
        if (!opt_name.empty()) {
            if (auto opt = find_option(opt_name.c_str())) {
                if (opt->has_argument) {
                    if (opt_value.empty() && (i + 1 >= argc || argv[i + 1][0] == '-')) {
                        std::fprintf(stderr, "Error: --%s requires an argument\n", opt_name.c_str());
                        result.exit_code = 1;
                        return result;
                    }
                    if (opt_value.empty()) {
                        opt_value = argv[++i];
                    }
                    result.options.input_file = opt_value;
                } else {
                    result.handle_option(opt->type);
                }
                continue;
            } else {
                std::fprintf(stderr, "Error: Unknown option --%s\n", opt_name.c_str());
                result.exit_code = 1;
                return result;
            }
        }

        std::fprintf(stderr, "Error: Invalid argument format\n");
        result.exit_code = 1;
        return result;
    }

    return result;
}

void ParseResult::handle_option(OptionType type) {
    switch (type) {
        case OptionType::Help:
            options.help_requested = true;
            break;
        case OptionType::Version:
            options.version_requested = true;
            break;
        case OptionType::Verbose:
            options.verbose = true;
            break;
        case OptionType::Input:
            // Handled separately
            break;
        case OptionType::Output:
            options.output_file = "[from argument]";
            break;
        case OptionType::EnableFeature:
            options.enable_feature = true;
            break;
        case OptionType::Quiet:
            options.verbose = false;
            break;
    }
}

}  // namespace cli