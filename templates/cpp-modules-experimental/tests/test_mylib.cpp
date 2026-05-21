// ============================================================================
// Test file for mylib module
// ============================================================================
// Tests for the mylib module functionality.
// Catch2 is used as the testing framework.
// Note: Catch2 does not yet have native module support,
// so we use header-only convenience for testing.
// ============================================================================

// For testing modules, we need to import the module
// Catch2 provides a header-only variant for simplicity in non-module contexts
#define CATCH_CONFIG_MODULES
#define CATCH_CONFIG_MAIN

// Note: When testing C++20 modules, traditional include-based testing
// may be easier to set up. Module-aware testing is an active area of development.

// Simple test harness for module testing purposes
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

// Since Catch2 doesn't fully support modules yet in all contexts,
// we'll use a simple assertion-based test framework for this example.
// In practice, you may want to use a separate header-only testing approach.

// ============================================================================
// Test cases for mylib module
// ============================================================================

void test_get_default_config() {
    auto config = mylib::get_default_config();

    assert(config.name == "mylib");
    assert(config.version_major == 1);
    assert(config.version_minor == 0);
    assert(config.debug_mode == false);

    std::cout << "[PASS] test_get_default_config" << std::endl;
}

void test_process_value_success() {
    auto result = mylib::process_value(5);
    assert(result.success == true);
    assert(result.value == 25); // 5^2 = 25

    result = mylib::process_value(10);
    assert(result.success == true);
    assert(result.value == 100); // 10^2 = 100

    std::cout << "[PASS] test_process_value_success" << std::endl;
}

void test_process_value_failure_negative() {
    auto result = mylib::process_value(-1);
    assert(result.success == false);
    assert(result.error_message.find("non-negative") != std::string::npos);

    std::cout << "[PASS] test_process_value_failure_negative" << std::endl;
}

void test_process_value_failure_overflow() {
    auto result = mylib::process_value(1001);
    assert(result.success == false);
    assert(result.error_message.find("exceeds maximum") != std::string::npos);

    std::cout << "[PASS] test_process_value_failure_overflow" << std::endl;
}

void test_format_version() {
    mylib::Config cfg;
    cfg.version_major = 2;
    cfg.version_minor = 5;

    std::string version = mylib::format_version(cfg);
    assert(version == "2.5");

    std::cout << "[PASS] test_format_version" << std::endl;
}

void test_process_value_zero() {
    auto result = mylib::process_value(0);
    assert(result.success == true);
    assert(result.value == 0);

    std::cout << "[PASS] test_process_value_zero" << std::endl;
}

// ============================================================================
// Test runner
// ============================================================================

int main() {
    std::cout << "Running mylib module tests..." << std::endl;
    std::cout << "==============================" << std::endl;

    std::vector<void(*)()> tests = {
        test_get_default_config,
        test_process_value_success,
        test_process_value_failure_negative,
        test_process_value_failure_overflow,
        test_format_version,
        test_process_value_zero
    };

    int passed = 0;
    int failed = 0;

    for (auto test : tests) {
        try {
            test();
            passed++;
        } catch (const std::exception& e) {
            std::cerr << "[FAIL] Exception: " << e.what() << std::endl;
            failed++;
        } catch (...) {
            std::cerr << "[FAIL] Unknown exception" << std::endl;
            failed++;
        }
    }

    std::cout << "==============================" << std::endl;
    std::cout << "Results: " << passed << " passed, " << failed << " failed" << std::endl;

    return failed > 0 ? 1 : 0;
}