/**
 * @file test_mylib.cpp
 * @brief Test suite for mylib header-only library.
 */

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <mylib/mylib.hpp>
#include <string>
#include <vector>
#include <sstream>

TEST_CASE("Result type - success case") {
  auto result = mylib::Result<int>::ok(42);

  CHECK(result.has_value() == true);
  CHECK(result.is_error() == false);
  CHECK(result.value() == 42);
}

TEST_CASE("Result type - error case") {
  auto result = mylib::Result<int>::error("something went wrong");

  CHECK(result.has_value() == false);
  CHECK(result.is_error() == true);
  CHECK(result.error() == "something went wrong");
}

TEST_CASE("Result type - copy constructor") {
  auto original = mylib::Result<int>::ok(100);
  auto copied = original;

  CHECK(copied.has_value() == true);
  CHECK(copied.value() == 100);
  CHECK(original.value() == 100);  // Original still valid
}

TEST_CASE("Result type - move constructor") {
  auto original = mylib::Result<std::string>::ok(std::string("hello"));
  auto moved = std::move(original);

  CHECK(moved.has_value() == true);
  CHECK(moved.value() == "hello");
}

TEST_CASE("Result type - map transformation") {
  auto result = mylib::Result<int>::ok(5);
  auto mapped = result.map([](int x) { return x * 2; });

  CHECK(mapped.has_value() == true);
  CHECK(mapped.value() == 10);
}

TEST_CASE("Result type - map error") {
  auto result = mylib::Result<int>::error("original error");
  auto mapped = result.map_error([](std::string) { return "new error"; });

  CHECK(mapped.is_error() == true);
  CHECK(mapped.error() == "new error");
}

TEST_CASE("Result type - value_or default") {
  auto error_result = mylib::Result<int>::error("error");
  CHECK(error_result.value_or(999) == 999);

  auto ok_result = mylib::Result<int>::ok(100);
  CHECK(ok_result.value_or(999) == 100);
}

TEST_CASE("Result type - match function") {
  auto success = mylib::Result<int>::ok(42);
  int result = success.match(
    [](int v) { return v * 2; },
    [](std::string) { return 0; }
  );
  CHECK(result == 84);

  auto failure = mylib::Result<int>::error("fail");
  result = failure.match(
    [](int) { return 0; },
    [](std::string) { return -1; }
  );
  CHECK(result == -1);
}

TEST_CASE("String utilities - trim") {
  CHECK(mylib::trim("  hello  ") == "hello");
  CHECK(mylib::trim("hello") == "hello");
  CHECK(mylib::trim("   ") == "");
  CHECK(mylib::trim("") == "");
}

TEST_CASE("String utilities - starts_with") {
  CHECK(mylib::starts_with("hello world", "hello") == true);
  CHECK(mylib::starts_with("hello world", "world") == false);
  CHECK(mylib::starts_with("", "") == true);
  CHECK(mylib::starts_with("hello", "") == true);
}

TEST_CASE("String utilities - ends_with") {
  CHECK(mylib::ends_with("hello world", "world") == true);
  CHECK(mylib::ends_with("hello world", "hello") == false);
  CHECK(mylib::ends_with("", "") == true);
  CHECK(mylib::ends_with("hello", "") == true);
}

TEST_CASE("Container utilities - filter") {
  std::vector<int> numbers = {1, 2, 3, 4, 5, 6};
  auto even = mylib::filter(numbers, [](int n) { return n % 2 == 0; });

  REQUIRE(even.size() == 3);
  CHECK(even[0] == 2);
  CHECK(even[1] == 4);
  CHECK(even[2] == 6);
}

TEST_CASE("Container utilities - filter with strings") {
  std::vector<std::string> words = {"apple", "banana", "cherry", "date"};
  auto filtered = mylib::filter(words, [](const std::string& s) { return s.size() > 5; });

  REQUIRE(filtered.size() == 2);
  CHECK(filtered[0] == "banana");
  CHECK(filtered[1] == "cherry");
}

TEST_CASE("Container utilities - map") {
  std::vector<int> numbers = {1, 2, 3};
  auto doubled = mylib::map(numbers, [](int n) { return n * 2; });

  REQUIRE(doubled.size() == 3);
  CHECK(doubled[0] == 2);
  CHECK(doubled[1] == 4);
  CHECK(doubled[2] == 6);
}

TEST_CASE("Container utilities - map strings to lengths") {
  std::vector<std::string> words = {"a", "bb", "ccc"};
  auto lengths = mylib::map(words, [](const std::string& s) { return s.size(); });

  REQUIRE(lengths.size() == 3);
  CHECK(lengths[0] == 1);
  CHECK(lengths[1] == 2);
  CHECK(lengths[2] == 3);
}

TEST_CASE("Container utilities - join integers") {
  std::vector<int> numbers = {1, 2, 3};
  std::string result = mylib::join(numbers, ", ");

  CHECK(result == "1, 2, 3");
}

TEST_CASE("Container utilities - join strings") {
  std::vector<std::string> words = {"apple", "banana", "cherry"};
  std::string result = mylib::join(words, " | ");

  CHECK(result == "apple | banana | cherry");
}

TEST_CASE("Version information") {
  CHECK(mylib::version() == "1.0.0");
  CHECK(mylib::version_major() == 1);
  CHECK(mylib::version_minor() == 0);
  CHECK(mylib::version_patch() == 0);
}

TEST_CASE("Result with string value") {
  auto result = mylib::Result<std::string>::ok(std::string("test string"));

  CHECK(result.has_value() == true);
  CHECK(result.value() == "test string");
}

TEST_CASE("Result with complex type") {
  struct MyStruct {
    int x;
    double y;
    bool operator==(const MyStruct& other) const {
      return x == other.x && y == other.y;
    }
  };

  auto result = mylib::Result<MyStruct>::ok({10, 3.14});

  CHECK(result.has_value() == true);
  CHECK(result.value().x == 10);
  CHECK(result.value().y == 3.14);
}

TEST_CASE("Chaining multiple map operations") {
  auto result = mylib::Result<int>::ok(2);
  auto chained = result
    .map([](int x) { return x * 3; })
    .map([](int x) { return x + 1; })
    .map_error([](std::string) { return "unreachable"; });

  CHECK(chained.has_value() == true);
  CHECK(chained.value() == 7);
}

TEST_CASE("Empty string operations") {
  CHECK(mylib::trim("") == "");
  CHECK(mylib::starts_with("", "prefix") == false);
  CHECK(mylib::ends_with("", "suffix") == false);
}

TEST_CASE("Filter returns empty on no match") {
  std::vector<int> numbers = {1, 3, 5, 7};
  auto even = mylib::filter(numbers, [](int n) { return n % 2 == 0; });

  CHECK(even.empty() == true);
}