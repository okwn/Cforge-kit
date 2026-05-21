/**
 * @file version.cpp
 * @brief Version string implementation
 */

#include "version.hpp"

#include <cstdio>

namespace version {

constexpr std::string_view kVersionString = "1.0.0";
constexpr std::string_view kBuildType = "Release";
constexpr std::string_view kBuildDate = __DATE__;
constexpr std::string_view kCompilerId = CMAKE_CXX_COMPILER_ID;
constexpr int kMajorVersion = 1;
constexpr int kMinorVersion = 0;
constexpr int kPatchVersion = 0;

void print_version() {
    std::printf("%s\n", kVersionString.data());
}

void print_full_version() {
    std::printf("cpp-cli version %d.%d.%d\n",
                kMajorVersion, kMinorVersion, kPatchVersion);
    std::printf("Build type: %s\n", kBuildType.data());
    std::printf("Compiler: %s\n", kCompilerId);
    std::printf("Build date: %s\n", kBuildDate.data());
}

}  // namespace version