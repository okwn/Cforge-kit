# Cppcheck Strict Configuration
# Production strict: Maximum safety and quality checks

# Enable ALL checks (including inconclusive for security)
--enable=all
--inconclusive

# Standards
--std=c17
--std=c++17

# Platform (unix64 for Linux/macOS development)
--platform=unix64

# All warnings as errors
--errorlist
--force
--verbose

# XML output for CI integration
# --xml --xml-version=2

# Paths
--check-src-dir=src
--check-build-dir=build
--include=include

# Additional strict checks
--check-level=complete

# Performance
--performance
--performance-fast-math

# Style
--style

# Security checks
--security
--security-max

# Example good patterns detected:
#
# // GOOD: All members initialized
# struct Config {
#     int timeout = 0;
#     bool enabled = false;
#     const char* name = nullptr;
# };
#
# // GOOD: Proper error handling
# enum Error { OK, ERR_NULL, ERR_RANGE };
# Error validate(const uint8_t* data, size_t size) {
#     if (data == NULL) return ERR_NULL;
#     if (size == 0) return ERR_RANGE;
#     return OK;
# }
#
# // GOOD: Constexpr for compile-time calculation
# constexpr size_t kibibytes(size_t n) { return n * 1024; }
# constexpr size_t buffer_size = kibibytes(4);

# Example bad patterns detected (strict mode):
#
# // BAD: Shadow variable
# void shadow_example() {
#     int x = 10;
#     for (int i = 0; i < 10; ++i) {
#         int x = i; // Shadows outer x!
#     }
# }
#
# // BAD: Redundant condition
# void redundant(int* ptr) {
#     if (ptr != NULL && ptr != NULL) { // Redundant check
#         // ...
#     }
# }
#
# // BAD: Missing return in all paths
# int incomplete(bool flag) {
#     if (flag) {
#         return 1;
#     }
#     // Missing return for !flag case!
# }
#
# // BAD: self-assignment
# void self_assign(int* ptr) {
#     if (ptr != NULL) {
#         *ptr = *ptr; // Self-assignment has no effect
#     }
# }
#
# // BAD: Suspicious container access
# void bad_container(const std::vector<int>& v) {
#     if (!v.empty()) {
#         int x = v.at(v.size()); // Out of bounds!
#     }
# }

# Additional strict suppression examples:
# Some patterns may need suppression in legacy code:
#
# --suppress=passedByValue:src/utils/legacy/*.cpp
# --suppress=functionStatic:src/legacy/*.c
# --suppress=unmatchedSuppression:src/external/*
# --suppress=noConstructor
# --suppress=nonStandardVariant
#
# For security-sensitive code, enable these additional checks:
# --enable=warning,portability,performance,possibleFailure
# --force
# --inconclusive