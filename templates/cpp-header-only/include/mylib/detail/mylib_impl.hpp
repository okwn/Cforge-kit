#ifndef MYLIB_DETAIL_MYLIB_IMPL_HPP
#define MYLIB_DETAIL_MYLIB_IMPL_HPP

/**
 * @file mylib_impl.hpp
 * @brief Implementation details for mylib.
 */

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace mylib::detail {

// Helper to trim leading whitespace
inline std::string_view trim_left(std::string_view str) {
  auto it = std::find_if_not(str.begin(), str.end(),
      [](unsigned char ch) { return std::isspace(ch); });
  return { it, str.end() };
}

// Helper to trim trailing whitespace
inline std::string_view trim_right(std::string_view str) {
  auto it = std::find_if_not(str.rbegin(), str.rend(),
      [](unsigned char ch) { return std::isspace(ch); });
  return { str.begin(), it.base() };
}

}  // namespace mylib::detail

namespace mylib {

// =============================================================================
// Result Implementation
// =============================================================================

// Result is already implemented inline in the header for header-only simplicity

// =============================================================================
// String Utilities Implementation
// =============================================================================

inline std::string trim(std::string str) {
  // Trim leading
  auto start = str.begin();
  while (start != str.end() && std::isspace(static_cast<unsigned char>(*start))) {
    ++start;
  }
  // Trim trailing
  auto end = str.end();
  while (end != start && std::isspace(static_cast<unsigned char>(*(end - 1)))) {
    --end;
  }
  return std::string(start, end);
}

inline bool starts_with(std::string_view str, std::string_view prefix) {
  if (prefix.size() > str.size()) {
    return false;
  }
  return str.compare(0, prefix.size(), prefix) == 0;
}

inline bool ends_with(std::string_view str, std::string_view suffix) {
  if (suffix.size() > str.size()) {
    return false;
  }
  return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// =============================================================================
// Container Utilities Implementation
// =============================================================================

template<>
inline std::string join<std::vector<std::string>>(std::vector<std::string>&& container, std::string_view delimiter) {
  std::string result;
  bool first = true;
  for (auto&& element : container) {
    if (!first) {
      result += delimiter;
    }
    result += element;
    first = false;
  }
  return result;
}

// =============================================================================
// Version Information Implementation
// =============================================================================

inline std::string version() noexcept {
  return "1.0.0";
}

inline int version_major() noexcept {
  return 1;
}

inline int version_minor() noexcept {
  return 0;
}

inline int version_patch() noexcept {
  return 0;
}

}  // namespace mylib

#endif  // MYLIB_DETAIL_MYLIB_IMPL_HPP