# Testing Guide for C++

## Purpose

Guide testing decisions in C++. Covers test framework selection, unit test organization, mocking patterns, code coverage, fuzz testing, and static analysis.

---

## Test Frameworks

### Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│              TEST FRAMEWORK DECISION TREE                    │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  Need HEADER-ONLY library?                                  │
│  ├─ YES ──► Use doctest                                     │
│  │          (single header, C++17+, fast compile)           │
│  │                                                          │
│  └─ NO ──► Need traditional framework?                      │
│             │                                              │
│             ├─ Catch2 ──► Header-only or compiled         │
│             │          (BDD-style, single header)          │
│             │                                              │
│             ├─ GoogleTest ──► Compiled, traditional        │
│             │           (Widespread, good IDE integration) │
│             │                                              │
│             └─ {fmt}test ──► Minimal, header-only          │
│                             (Good for libs using {fmt})     │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### doctest (Recommended)

```cpp
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include <cassert>
#include <string>

int add(int a, int b) { return a + b; }

TEST_CASE("add function works correctly") {
    CHECK(add(2, 3) == 5);
    CHECK(add(-1, 1) == 0);
    CHECK(add(0, 0) == 0);
}

TEST_CASE("add handles edge cases") {
    CHECK(add(std::numeric_limits<int>::max(), 0) == std::numeric_limits<int>::max());
    CHECK(add(std::numeric_limits<int>::min(), 0) == std::numeric_limits<int>::min());
}

struct SumParams {
    int a, b, expected;
};

TEST_CASE("add with parametrization") {
    std::vector<SumParams> params = {
        {1, 2, 3},
        {0, 0, 0},
        {-1, 1, 0},
    };

    for (const auto& p : params) {
        CHECK(add(p.a, p.b) == p.expected);
    }
}
```

### Catch2

```cpp
#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "calculator.hpp"

TEST_CASE("Calculator addition", "[calculator]") {
    Calculator calc;
    REQUIRE(calc.add(2, 3) == 5);
}

TEST_CASE("Calculator division by zero", "[calculator][!throws]") {
    Calculator calc;
    CHECK_THROWS_AS(calc.divide(1, 0), std::invalid_argument);
}
```

### GoogleTest

```cpp
#include <gtest/gtest.h>

class CalculatorTest : public ::testing::Test {
protected:
    Calculator calc;
};

TEST_F(CalculatorTest, Addition) {
    EXPECT_EQ(calc.add(2, 3), 5);
}

TEST_F(CalculatorTest, DivisionByZero) {
    EXPECT_THROW(calc.divide(1, 0), std::invalid_argument);
}
```

---

## Test Organization

### Directory Structure

```
project/
├── include/
│   └── project/
│       └── calculator.h
├── src/
│   └── calculator.cpp
├── tests/
│   ├── CMakeLists.txt
│   ├── calculator_test.cpp
│   ├── utils_test.cpp
│   └── integration/
│       └── full_pipeline_test.cpp
└── CMakeLists.txt
```

### Test Naming Conventions

```cpp
// File naming: <module>_test.cpp
// calculator_test.cpp — tests for calculator module
// string_utils_test.cpp — tests for string utilities

// Test case naming
TEST_CASE("module_function_scenario_expected") {
    // Given...When...Then structure in comments
}

// GoogleTest naming
TEST_F(ClassName, Method_Scenario_ExpectedResult) {
    // Arrange
    // Act
    // Assert
}

// BDD style (optional, Catch2 supports)
SCENARIO("calculator handles division") {
    GIVEN("a calculator with value 10") {
        Calculator calc(10);
        WHEN("dividing by 2") {
            auto result = calc.divide(2);
            THEN("result is 5") {
                CHECK(result == 5);
            }
        }
    }
}
```

### Match Public API Structure

```cpp
// include/mylib/parser.h
namespace mylib {
    struct ParseResult {
        std::optional<std::string> value;
        std::optional<std::string> error;
    };

    ParseResult parse(const std::string& input);
    bool validate(const ParseResult& result);
}

// tests/parser_test.cpp
TEST_CASE("parse returns value on success") {
    auto result = mylib::parse("valid input");
    REQUIRE(result.value.has_value());
    CHECK(*result.value == "parsed");
}

TEST_CASE("parse returns error on failure") {
    auto result = mylib::parse("invalid");
    REQUIRE(result.error.has_value());
    CHECK(*result.error == "invalid character");
}

TEST_CASE("validate returns true for valid result") {
    mylib::ParseResult r;
    r.value = "test";
    CHECK(mylib::validate(r) == true);
}
```

---

## Mock Patterns

### Fake Implementation (Simple)

```cpp
// Interface for dependency injection
class IDatabase {
public:
    virtual ~IDatabase() = default;
    virtual void connect() = 0;
    virtual std::optional<int> query_user_id(const std::string& name) = 0;
    virtual void disconnect() = 0;
};

// Fake implementation for testing
class FakeDatabase : public IDatabase {
public:
    std::map<std::string, int> users;
    bool connected = false;
    bool disconnect_called = false;

    void connect() override { connected = true; }
    std::optional<int> query_user_id(const std::string& name) override {
        auto it = users.find(name);
        if (it != users.end()) return it->second;
        return std::nullopt;
    }
    void disconnect() override {
        connected = false;
        disconnect_called = true;
    }
};

// Usage in test
TEST_CASE("UserService finds existing user") {
    FakeDatabase db;
    db.users["alice"] = 42;

    UserService service(&db);  // Inject fake
    auto id = service.find_id("alice");

    CHECK(id == 42);
    CHECK(db.connected == true);
    CHECK(db.disconnect_called == true);  // RAII cleanup verified
}
```

### Interface-Based Mocking with NiceMock

```cpp
// When using GMock
#include <gmock/gmock.h>

class MockDatabase : public IDatabase {
public:
    MOCK_METHOD(void, connect, (), (override));
    MOCK_METHOD(std::optional<int>, query_user_id, (const std::string& name), (override));
    MOCK_METHOD(void, disconnect, (), (override));
};

TEST_F(DatabaseTest, ConnectCalledOnConstruction) {
    MockDatabase mock;
    EXPECT_CALL(mock, connect()).Times(1);
    EXPECT_CALL(mock, disconnect()).Times(1);  // RAII cleanup

    UserService service(&mock);
}
```

### Isolating External Dependencies

```cpp
// BAD: Direct dependency on external system
class BadService {
    HttpClient client;  // Real HTTP calls
public:
    Result fetch_data(const std::string& url) {
        return client.get(url);  // Makes real HTTP calls
    }
};

// GOOD: Dependency injection via interface
class IHttpClient {
public:
    virtual ~IHttpClient() = default;
    virtual Response get(const std::string& url) = 0;
    virtual Response post(const std::string& url, const std::string& body) = 0;
};

// Real implementation (for production)
class RealHttpClient : public IHttpClient {
public:
    Response get(const std::string& url) override { /* real HTTP */ }
    Response post(const std::string& url, const std::string& body) override { /* real HTTP */ }
};

// Fake implementation (for tests)
class FakeHttpClient : public IHttpClient {
public:
    std::map<std::string, Response> responses;
    std::vector<std::string> calls;

    Response get(const std::string& url) override {
        calls.push_back("GET:" + url);
        return responses[url];
    }
    Response post(const std::string& url, const std::string& body) override {
        calls.push_back("POST:" + url + ":" + body);
        return responses[url];
    }
};
```

---

## Code Coverage

### Coverage Target

```
┌─────────────────────────────────────────────────────────────┐
│              COVERAGE TARGETS                               │
├─────────────────────────────────────────────────────────────┤
│ MINIMUM:  80% line coverage (CI gate)                       │
│ TYPICAL:  90% line coverage for well-tested modules         │
│ EXCELLENT: 95%+ line coverage for critical modules          │
│                                                             │
│ Focus on:                                                  │
│ - Business logic                                            │
│ - Complex algorithms                                        │
│ - Error handling paths                                      │
│ - Edge cases                                                │
│                                                             │
│ Don't obsess over:                                          │
│ - Trivial getters/setters                                  │
│ - Boilerplate constructors                                 │
│ - Debug-only code                                           │
└─────────────────────────────────────────────────────────────┘
```

### CMake Integration

```cmake
# Enable coverage
include(CodeCoverage)
append_coverage_compiler_flags()

# Or manual approach
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} --coverage")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --coverage")

add_executable(mytest tests.cpp)
target_link_libraries(mytest PRIVATE gcov)
```

### Coverage Tools

```bash
# GCC/Clang coverage
g++ -std=c++17 -fprofile-arcs -ftest-coverage -g source.cpp -o test
./test
gcov source.cpp  # Generates source.cpp.gcov

# lcov for HTML reports
lcov --capture --directory . --output-file coverage.info
genhtml coverage.info --output-directory html_coverage

# In CMakeLists.txt for ctest
enable_testing()
add_test(NAME mytest COMMAND mytest)
```

### Minimum Coverage Enforcement

```cmake
# Require 80% coverage (CTest)
include(TestingMacros)
ctest_enable_coverage()
set_coverage_minimum(80)
```

---

## Fuzz Testing

### libFuzzer Integration

```cpp
#include <cstdint>
#include <cstddef>

// Fuzz target function
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    // Skip if data too small
    if (size < 2) return 0;

    // Parse the input data
    std::string input(reinterpret_cast<const char*>(data), size);

    // Test your parser/validator
    try {
        auto result = parse_json(input);
        validate_result(result);
    } catch (...) {
        // Fuzz testing — exceptions are expected for invalid inputs
    }

    return 0;  // 0 = continue fuzzing
}
```

### CMake Fuzz Target

```cmake
# Download libFuzzer
ExternalProject_Add(fuzzer
    URL https://github.com/llvm/llvm-project/archive/refs/tags/llvmorg-17.0.0.tar.gz
    PREFIX ${CMAKE_BINARY_DIR}/fuzzer
    CONFIGURE_COMMAND ""
    BUILD_COMMAND ${CMAKE_CXX_COMPILER} -c -std=c++17 -I${CMAKE_SOURCE_DIR}/include
        ${LLVM_SOURCE_DIR}/lib/Fuzzer/StandaloneFuzzTarget.cpp -o StandaloneFuzzTarget.o
    INSTALL_COMMAND ""
)

add_executable(fuzz_test
    fuzz_target.cpp
    $<TARGET_OBJECTS:fuzzer>
)
target_link_libraries(fuzz_test PRIVATE Fuzzer)
```

### Running Fuzz Tests

```bash
# With libFuzzer (LLVM)
clang++ -std=c++17 -fsanitize=fuzzer,address fuzz_target.cpp -o fuzz_test
./fuzz_test -max_total_time=300  # Run for 5 minutes

# Dictionary for structured inputs
./fuzz_test -dict=fuzz_dict.txt

# Corpus inputs
./fuzz_test corpus/
```

### Standalone Fuzz Target

```cpp
// Fuzz target that reads from file (portable)
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    // Process data...
    return 0;
}

// Standalone runner that reads files
int main(int argc, char* argv[]) {
    if (argc > 1) {
        std::string content = read_file(argv[1]);
        LLVMFuzzerTestOneInput(
            reinterpret_cast<const std::uint8_t*>(content.data()),
            content.size()
        );
    }
    return 0;
}
```

---

## Static Analysis

### clang-tidy

```bash
# Run clang-tidy on all source files
find src include -name "*.cpp" -o -name "*.h" | xargs clang-tidy

# Run specific checks
clang-tidy source.cpp -checks='*' -fix  # Fix issues automatically

# CMake integration
include(ClangTidy)
enable_clang_tidy()
```

### clang-tidy Configuration

```yaml
# .clang-tidy
Checks: '-*,boost-*,cppcoreguidelines-*,modernize-*,performance-*,readability-*'
WarningsAsErrors: '*'
FormatStyle: file
CheckOptions:
  - key: modernize-use-nullptr.Nullptr
    value: '1'
  - key: performance-move-const-arg.CheckPoints
    value: '1'
```

### cppcheck

```bash
# Run cppcheck on all source
cppcheck --enable=all --std=c++17 --inline-suppr --suppress=missingInclude
  --project=compile_commands.json src/ include/

# Specific checks
cppcheck --enable=style,unusedFunctions,missingInclude src/
```

### Combined CI Check

```bash
# CI script for static analysis
#!/bin/bash
set -e

# clang-tidy
find src include -name "*.cpp" -o -name "*.h" | xargs -I{} clang-tidy {} || true

# cppcheck
cppcheck --enable=all --std=c++17 --project=compile_commands.json src/ || true

# Note: Use || true to not fail CI on warnings (only errors fail)
```

---

## Testing Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              TESTING CHECKLIST                              │
├─────────────────────────────────────────────────────────────┤
│ Test Framework:                                             │
│ □ doctest for header-only (recommended)                   │
│ □ Catch2 for BDD-style testing                              │
│ □ GoogleTest for compiled traditional framework            │
│                                                             │
│ Test Organization:                                          │
│ □ tests/ directory at project root                         │
│ □ File naming: <module>_test.cpp                           │
│ □ Test cases match public API structure                    │
│                                                             │
│ Test Quality:                                              │
│ □ All public API functions have test coverage              │
│ □ Edge cases tested (empty, null, max values)              │
│ □ Error paths tested (exceptions, error codes)             │
│ □ Minimum 80% line coverage enforced in CI                 │
│                                                             │
│ Mock Patterns:                                             │
│ □ Fake implementations for simple cases                   │
│ □ Interface-based mocking for complex dependencies        │
│ □ No mock of trivial types (int, string)                   │
│                                                             │
│ Fuzz Testing:                                              │
│ □ libFuzzer integration for parsers                       │
│ □ Corpus of valid and invalid inputs                      │
│ □ Address/Memory sanitizers enabled                        │
│                                                             │
│ Static Analysis:                                           │
│ □ clang-tidy integrated in CI                             │
│ □ cppcheck for additional coverage                         │
│ □ Issues fixed, suppressions documented                   │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Add tests to my project"
```
Add GoogleTest unit tests to my C++ project:
- Create test directory structure (tests/ at root)
- Write tests for all public API functions in calculator.h
- Test edge cases: empty input, max values, invalid states
- Set up CMake test target with ctest
- Add coverage reporting with gcov/lcov
- Target: 80% line coverage minimum
```

### "Add fuzz testing"
```
Add libFuzzer fuzz testing to my JSON parser:
- Create fuzz_target.cpp that calls parse_json
- Build with -fsanitize=fuzzer,address
- Create corpus directory with sample JSON inputs
- Add CMake target for fuzz_test
- Document how to run: ./fuzz_test corpus/ -max_total_time=60
```

### "Set up static analysis"
```
Set up static analysis in my CMake project:
- Add clang-tidy with checks: cppcoreguidelines-*,modernize-*,readability-*
- Add cppcheck with enable=all
- Integrate both in CI/CD pipeline
- Fix any findings or document suppressions
```