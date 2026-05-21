// ============================================================================
// C++20 Module Interface: mylib
// ============================================================================
// This file declares the module interface for mylib.
// C++20 modules replace traditional header files with a more efficient,
// order-independent import mechanism.
//
// WARNING: C++20 modules support is EXPERIMENTAL across all compilers.
//          See README.md for supported toolchains and known limitations.
// ============================================================================

export module mylib;

// ============================================================================
// Module imports (importing other modules)
// ============================================================================
// Note: Not all compilers support importing modules within modules yet.
// Clang 16+ supports this, MSVC 19.29+ supports this.
// GCC does NOT support importing modules within module interface yet.
// ============================================================================

import std.core;
import std.io;

// ============================================================================
// Module interface declarations
// ============================================================================

export namespace mylib {

// Configuration for the library
struct Config {
    std::string name;
    int version_major;
    int version_minor;
    bool debug_mode;
};

// Simple result type for operations
template<typename T>
struct Result {
    T value;
    bool success;
    std::string error_message;

    static Result<T> success_result(T val) {
        return Result<T>{val, true, ""};
    }

    static Result<T> failure_result(const std::string& err) {
        return Result<T>{T{}, false, err};
    }
};

// Core library functions
Config get_default_config();
Result<int> process_value(int input);
std::string format_version(const Config& cfg);
void print_debug_info(const Config& cfg);

} // namespace mylib