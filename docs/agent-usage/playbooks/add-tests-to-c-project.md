# Playbook: Add Tests to C Project

## Context
Adding test infrastructure to an existing C project that lacks tests.

## Assumptions
- Existing C project (C11 or later)
- CMake as build system
- No existing test framework

## Steps

### 1. Choose Test Framework

| Framework | Use Case |
|------------|----------|
| Unity | Minimal deps, embedded, no-heap |
| CMocka | Standard C projects, mocking |
| Check | POSIX systems, fork-based |
| GoogleTest | C++ interop, C project can use |

Recommendation for C: Unity (minimal) or CMocka (full-featured)

### 2. Integrate Unity via CMake
```cmake
# Fetch Unity test framework
include(FetchContent)

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.5.2
)

FetchContent_MakeAvailable(unity)

# Create test executable
add_executable(myproject_test
    tests/test_main.c
    tests/test_api.c
    src/api.c
)

target_link_libraries(myproject_test PRIVATE Unity)
```

### 3. Create Test Structure
```
tests/
├── unity.framework/
│   └── (fetched or submodule)
├── test_main.c
└── test_api.c
```

### 4. Write First Test (test_main.c)
```c
#include "unity.h"
#include "api.h"

void setUp(void) {
    // Called before each test
}

void tearDown(void) {
    // Called after each test
}

void test_api_init_should_succeed(void) {
    api_ctx_t ctx = api_init();
    TEST_ASSERT_NOT_NULL(ctx);
    api_free(ctx);
}

void test_api_process_null_input(void) {
    api_ctx_t ctx = api_init();
    int result = api_process(ctx, NULL, 0);
    TEST_ASSERT_EQUAL_INT(-EINVAL, result);
    api_free(ctx);
}
```

### 5. Write API Test (test_api.c)
```c
#include "unity.h"
#include "api.h"

void test_api_process_valid_input(void) {
    uint8_t data[] = {0x01, 0x02, 0x03};
    api_ctx_t ctx = api_init();

    int result = api_process(ctx, data, sizeof(data));
    TEST_ASSERT_EQUAL_INT(0, result);

    api_free(ctx);
}

void test_api_process_empty_input(void) {
    api_ctx_t ctx = api_init();
    int result = api_process(ctx, NULL, 0);
    TEST_ASSERT_EQUAL_INT(-EINVAL, result);

    api_free(ctx);
}

void test_api_multiple_contexts(void) {
    api_ctx_t ctx1 = api_init();
    api_ctx_t ctx2 = api_init();

    TEST_ASSERT_NOT_NULL(ctx1);
    TEST_ASSERT_NOT_NULL(ctx2);
    TEST_ASSERT_NOT_EQUAL(ctx1, ctx2);

    api_free(ctx1);
    api_free(ctx2);
}
```

### 6. CMake Test Setup
```cmake
enable_testing()

# Test executable
add_executable(myproject_test
    tests/test_main.c
    tests/test_api.c
    src/api.c
)

target_include_directories(myproject_test PRIVATE
    include
    tests
)

target_link_libraries(myproject_test PRIVATE Unity)

# Register tests with CTest
include(GoogleTest)
gtest_discover_tests(myproject_test)
# Or for Unity:
add_test(NAME myproject_test COMMAND myproject_test)
```

### 7. Test CMakePresets.json
```json
{
    "version": 6,
    "configurePresets": [
        {
            "name": "debug",
            "binaryDir": "build/debug",
            "cacheVariables": {
                "CMAKE_BUILD_TYPE": "Debug",
                "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
            }
        }
    ],
    "testPresets": [
        {
            "name": "debug",
            "configurePreset": "debug",
            "output": {
                "outputOnFailure": true
            }
        }
    ]
}
```

### 8. Run Tests
```bash
cmake --preset=debug
cmake --build build/debug
ctest --preset=debug --output-on-failure
```

### 9. Add Coverage
```cmake
# After building with coverage flags
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(myproject_test PRIVATE --coverage)
    target_link_options(myproject_test PRIVATE --coverage)
endif()

# Generate coverage report
lcov --capture --directory build/debug --output-file coverage.info
genhtml coverage.info --output-directory coverage_html
```

### 10. CI Integration
```yaml
jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Configure
        run: cmake -B build -DCMAKE_BUILD_TYPE=Debug
      - name: Build
        run: cmake --build build
      - name: Test
        run: ctest --preset=debug --output-on-failure
      - name: Coverage
        if: success()
        run: |
          lcov --capture --directory build --output-file info
          lcov --remove info '*/tests/*' --output-file filtered.info
          genhtml filtered.info --output-directory coverage
```

## Test Checklist
- [ ] Test framework integrated (Unity/CMocka)
- [ ] Tests compile and run
- [ ] Each API function has at least one test
- [ ] Edge cases covered (NULL, empty, overflow)
- [ ] Coverage > 80% for critical paths
- [ ] CI runs tests on every commit