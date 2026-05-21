#ifndef MYLIB_MYLIB_HPP
#define MYLIB_MYLIB_HPP

/**
 * @file mylib.hpp
 * @brief Main header for mylib library.
 * @ingroup mylib
 */

// Public API exports
#if defined(_WIN32) || defined(_WIN64)
  #ifdef MYLIB_EXPORTS
    #define MYLIB_API __declspec(dllexport)
  #else
    #define MYLIB_API __declspec(dllimport)
  #endif
#else
  #define MYLIB_API
#endif

#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace mylib {

// Forward declarations
template<typename T>
class Result;

template<typename T, typename E>
class Outcome;

// =============================================================================
// Error Handling
// =============================================================================

/**
 * @brief Base exception class for mylib errors.
 */
class MYLIB_API Exception : public std::runtime_error {
public:
  explicit Exception(std::string message) : std::runtime_error(std::move(message)) {}
};

// =============================================================================
// Result Type (similar to Rust's Result<T, E>)
// =============================================================================

/**
 * @brief A type representing either a success value or an error.
 *
 * @tparam T The success value type.
 *
 * Usage:
 * @code
 * Result<int> divide(int a, int b) {
 *   if (b == 0) return Result<int>::error("division by zero");
 *   return Result<int>::ok(a / b);
 * }
 * @endcode
 */
template<typename T>
class Result {
public:
  static_assert(!std::is_reference_v<T>, "T must not be an reference type");
  static_assert(!std::is_void_v<T>, "Use Result<void> for void results");

  /**
   * @brief Creates a successful result.
   */
  template<typename U = T>
  static Result ok(U&& value) {
    Result r;
    r.construct(std::forward<U>(value));
    r.is_error_ = false;
    return r;
  }

  /**
   * @brief Creates an error result.
   */
  static Result error(std::string error_msg) {
    Result r;
    r.error_message_ = std::move(error_msg);
    r.is_error_ = true;
    return r;
  }

  /**
   * @brief Default constructor creates an invalid result.
   */
  Result() : is_error_(false), has_value_(false) {}

  ~Result() { destroy(); }

  Result(const Result& other) : is_error_(other.is_error_), has_value_(other.has_value_) {
    if (!is_error_ && has_value_) {
      construct(other.value());
    } else if (is_error_) {
      new (&error_message_) std::string(other.error_message_);
    }
  }

  Result& operator=(const Result& other) {
    if (this != &other) {
      destroy();
      is_error_ = other.is_error_;
      has_value_ = other.has_value_;
      if (!is_error_ && has_value_) {
        construct(other.value());
      } else if (is_error_) {
        new (&error_message_) std::string(other.error_message_);
      }
    }
    return *this;
  }

  Result(Result&& other) noexcept : is_error_(other.is_error_), has_value_(other.has_value_) {
    if (!is_error_ && has_value_) {
      construct(std::move(other.value()));
    } else if (is_error_) {
      new (&error_message_) std::string(std::move(other.error_message_));
    }
    other.has_value_ = false;
    other.is_error_ = false;
  }

  Result& operator=(Result&& other) noexcept {
    if (this != &other) {
      destroy();
      is_error_ = other.is_error_;
      has_value_ = other.has_value_;
      if (!is_error_ && has_value_) {
        construct(std::move(other.value()));
      } else if (is_error_) {
        new (&error_message_) std::string(std::move(other.error_message_));
      }
      other.has_value_ = false;
      other.is_error_ = false;
    }
    return *this;
  }

  /**
   * @brief Returns true if the result contains a value.
   */
  [[nodiscard]] bool has_value() const noexcept { return has_value_ && !is_error_; }

  /**
   * @brief Returns true if the result contains an error.
   */
  [[nodiscard]] bool is_error() const noexcept { return is_error_; }

  /**
   * @brief Returns the contained value. Throws if error.
   */
  [[nodiscard]] T& value() {
    if (is_error_ || !has_value_) {
      throw Exception("Result does not contain a value");
    }
    return *reinterpret_cast<T*>(&storage_);
  }

  /**
   * @brief Returns the contained value. Throws if error.
   */
  [[nodiscard]] const T& value() const {
    if (is_error_ || !has_value_) {
      throw Exception("Result does not contain a value");
    }
    return *reinterpret_cast<const T*>(&storage_);
  }

  /**
   * @brief Returns the error message. Empty string if no error.
   */
  [[nodiscard]] std::string_view error() const {
    if (is_error_) {
      return error_message_;
    }
    return {};
  }

  /**
   * @brief Returns the contained value or a default value.
   */
  [[nodiscard]] T value_or(T&& default_value) const {
    if (has_value() && !is_error_) {
      return value();
    }
    return std::forward<T>(default_value);
  }

  /**
   * @brief Applies a function to the contained value if present.
   */
  template<typename F>
  auto map(F&& func) const -> Result<std::invoke_result_t<F, T>> {
    if (is_error_) {
      return Result<std::invoke_result_t<F, T>>::error(error_message_);
    }
    return Result<std::invoke_result_t<F, T>>::ok(
        std::forward<F>(func)(value()));
  }

  /**
   * @brief Applies a function to the error if present.
   */
  template<typename F>
  auto map_error(F&& func) const -> Result<T> {
    if (is_error_) {
      return Result<T>::error(std::forward<F>(func)(error_message_));
    }
    return *this;
  }

  /**
   * @brief Calls the appropriate function based on success or error state.
   */
  template<typename OkFunc, typename ErrFunc>
  auto match(OkFunc&& ok_func, ErrFunc&& err_func) const -> std::invoke_result_t<OkFunc, T> {
    if (is_error_) {
      return std::forward<ErrFunc>(err_func)(error_message_);
    }
    return std::forward<OkFunc>(ok_func)(value());
  }

private:
  alignas(T) unsigned char storage_[sizeof(T)];
  bool is_error_;
  bool has_value_;

  // Storage for error message
  using ErrorStorage = std::string;
  ErrorStorage error_message_;

  template<typename U>
  void construct(U&& val) {
    new (&storage_) T(std::forward<U>(val));
    has_value_ = true;
  }

  void destroy() {
    if (!is_error_ && has_value_) {
      value().~T();
    } else if (is_error_) {
      error_message_.~ErrorStorage();
    }
    has_value_ = false;
    is_error_ = false;
  }
};

// =============================================================================
// String Utilities
// =============================================================================

/**
 * @brief Trims whitespace from both ends of a string.
 * @param str The string to trim.
 * @return The trimmed string.
 */
[[nodiscard]] MYLIB_API std::string trim(std::string str);

/**
 * @brief Checks if a string starts with a given prefix.
 * @param str The string to check.
 * @param prefix The prefix to look for.
 * @return True if str starts with prefix.
 */
[[nodiscard]] MYLIB_API bool starts_with(std::string_view str, std::string_view prefix);

/**
 * @brief Checks if a string ends with a given suffix.
 * @param str The string to check.
 * @param suffix The suffix to look for.
 * @return True if str ends with suffix.
 */
[[nodiscard]] MYLIB_API bool ends_with(std::string_view str, std::string_view suffix);

// =============================================================================
// Container Utilities
// =============================================================================

/**
 * @brief Filters elements of a container using a predicate.
 * @param container The input container.
 * @param predicate The filter predicate.
 * @return A new vector containing only elements where predicate returns true.
 */
template<typename Container, typename Predicate>
[[nodiscard]] MYLIB_API std::vector<std::decay_t<decltype(*std::begin(std::declval<Container>()))>>
filter(Container&& container, Predicate&& predicate) {
  using ValueType = std::decay_t<decltype(*std::begin(std::declval<Container>()))>;
  std::vector<ValueType> result;
  for (auto&& element : container) {
    if (std::forward<Predicate>(predicate)(element)) {
      result.push_back(std::forward<decltype(element)>(element));
    }
  }
  return result;
}

/**
 * @brief Maps elements of a container using a transform function.
 * @param container The input container.
 * @param transform The transformation function.
 * @return A new vector containing transformed elements.
 */
template<typename Container, typename Transform>
[[nodiscard]] MYLIB_API auto
map(Container&& container, Transform&& transform) -> std::vector<std::invoke_result_t<Transform, decltype(*std::begin(std::declval<Container>()))>> {
  std::vector<std::invoke_result_t<Transform, decltype(*std::begin(std::declval<Container>()))>> result;
  result.reserve(std::size(container));
  for (auto&& element : container) {
    result.push_back(std::forward<Transform>(transform)(element));
  }
  return result;
}

/**
 * @brief Joins container elements into a string.
 * @param container The input container.
 * @param delimiter The separator between elements.
 * @return A string with all elements joined.
 */
template<typename Container>
[[nodiscard]] MYLIB_API std::string join(Container&& container, std::string_view delimiter) {
  std::string result;
  bool first = true;
  for (auto&& element : container) {
    if (!first) {
      result += delimiter;
    }
    result += std::to_string(element);
    first = false;
  }
  return result;
}

// Partial specialization for strings
template<>
[[nodiscard]] MYLIB_API std::string join<std::vector<std::string>>(std::vector<std::string>&& container, std::string_view delimiter);

// =============================================================================
// Version Information
// =============================================================================

/**
 * @brief Returns the library version as a string.
 */
[[nodiscard]] MYLIB_API std::string version() noexcept;

/**
 * @brief Returns the library major version number.
 */
[[nodiscard]] MYLIB_API int version_major() noexcept;

/**
 * @brief Returns the library minor version number.
 */
[[nodiscard]] MYLIB_API int version_minor() noexcept;

/**
 * @brief Returns the library patch version number.
 */
[[nodiscard]] MYLIB_API int version_patch() noexcept;

}  // namespace mylib

// Implementation must be included
#include <mylib/detail/mylib_impl.hpp>

#endif  // MYLIB_MYLIB_HPP