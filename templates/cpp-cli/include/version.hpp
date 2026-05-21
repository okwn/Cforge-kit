/**
 * @file version.hpp
 * @brief Version information interface
 */

#pragma once

#include <cstdint>
#include <string_view>

#define CMAKE_CXX_COMPILER_ID "@CMAKE_CXX_COMPILER_ID@"

namespace version {

/**
 * @brief Semantic version string (MAJOR.MINOR.PATCH)
 */
constexpr std::string_view kVersionString = "1.0.0";

/**
 * @brief Build type (Debug/Release)
 */
constexpr std::string_view kBuildType = "@CMAKE_BUILD_TYPE@";

/**
 * @brief Build date
 */
constexpr std::string_view kBuildDate = __DATE__;

/**
 * @brief Compiler identifier
 */
constexpr std::string_view kCompilerId = CMAKE_CXX_COMPILER_ID;

/**
 * @brief Major version number
 */
constexpr std::int32_t kMajorVersion = 1;

/**
 * @brief Minor version number
 */
constexpr std::int32_t kMinorVersion = 0;

/**
 * @brief Patch version number
 */
constexpr std::int32_t kPatchVersion = 0;

/**
 * @brief Print version string only
 */
void print_version();

/**
 * @brief Print full version details
 */
void print_full_version();

}  // namespace version