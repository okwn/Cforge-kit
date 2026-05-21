// ============================================================================
// Main Application: Demonstrates C++20 module import
// ============================================================================
// This file imports and uses the mylib module interface.
//
// WARNING: This template requires a compiler with C++20 module support.
//          See README.md for the list of supported compilers and limitations.
// ============================================================================

import mylib;

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    std::cout << "C++20 Modules Demo" << std::endl;
    std::cout << "==================" << std::endl;

    // Get default configuration
    auto config = mylib::get_default_config();

    std::cout << "\nLibrary Configuration:" << std::endl;
    std::cout << "  Name: " << config.name << std::endl;
    std::cout << "  Version: " << mylib::format_version(config) << std::endl;

    // Print debug info if enabled
    if (config.debug_mode) {
        mylib::print_debug_info(config);
    }

    // Demonstrate module functionality
    std::cout << "\nProcessing values:" << std::endl;

    int test_values[] = {0, 5, 10, 42, 100};

    for (int val : test_values) {
        auto result = mylib::process_value(val);

        if (result.success) {
            std::cout << "  process_value(" << val << ") = " << result.value << std::endl;
        } else {
            std::cout << "  process_value(" << val << ") failed: " << result.error_message << std::endl;
        }
    }

    // Test error case
    std::cout << "\nTesting error case (negative input):" << std::endl;
    auto error_result = mylib::process_value(-5);
    if (!error_result.success) {
        std::cout << "  Expected error: " << error_result.error_message << std::endl;
    }

    std::cout << "\nDemo complete." << std::endl;
    return 0;
}