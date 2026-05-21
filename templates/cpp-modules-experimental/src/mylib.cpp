// ============================================================================
// C++20 Module Implementation Unit: mylib
// ============================================================================
// This file contains the implementation of the mylib module interface.
// It is compiled separately from the module interface (.cppm file).
//
// NOTE: In C++20 modules, the implementation unit (.cpp) that corresponds
//       to a module interface unit (.cppm) should NOT be compiled with the
//       same flags regarding module behavior. The implementation unit
//       provides the actual implementations referenced in the module interface.
// ============================================================================

module mylib;

// ============================================================================
// Implementation of module interface functions
// ============================================================================

namespace mylib {

Config get_default_config() {
    Config cfg;
    cfg.name = "mylib";
    cfg.version_major = 1;
    cfg.version_minor = 0;
    cfg.debug_mode = false;
    return cfg;
}

Result<int> process_value(int input) {
    if (input < 0) {
        return Result<int>::failure_result("Input must be non-negative");
    }

    if (input > 1000) {
        return Result<int>::failure_result("Input exceeds maximum allowed value");
    }

    // Simple processing: square the value
    int result = input * input;
    return Result<int>::success_result(result);
}

std::string format_version(const Config& cfg) {
    return std::to_string(cfg.version_major) + "." +
           std::to_string(cfg.version_minor);
}

void print_debug_info(const Config& cfg) {
    std::cout << "[DEBUG] Library: " << cfg.name << std::endl;
    std::cout << "[DEBUG] Version: " << format_version(cfg) << std::endl;
    std::cout << "[DEBUG] Debug mode: " << (cfg.debug_mode ? "ON" : "OFF") << std::endl;
}

} // namespace mylib