# Testing Guide — Testing C Code

## Purpose

This file defines conventions for testing C code. It covers test framework selection, unit test organization, mocking patterns, coverage requirements, fuzz testing, and integration testing. Agents must follow these guidelines and ensure tests are created alongside generated code.

## Test Framework Selection

### Decision Tree

```
Project Type → Test Framework
─────────────────────────────────────────────────────────
Small/simple projects (few files) → Unity
Medium projects with mocking needs → CMocka
Large projects with complex fixtures → Criterion
Cross-platform (including Windows) → CMocka or Criterion
Embedded (bare-metal) → Unity
C23/C2x features → Check __STDC_VERSION__ support
```

### Framework Comparison

| Framework | Pros | Cons |
|-----------|------|------|
| **Unity** | Simple, lightweight, no dependencies, embedded-friendly | No mocking, basic features |
| **CMocka** | Good mocking, cross-platform, mature | Slightly more complex setup |
| **Criterion** | Rich features, parallel execution, good reporting | Heavier, may not be on all platforms |
| **Check** | POSIX-focused, mature | Older design, Windows support requires cygwin |
| **ctest** | Built into CMake, simple | No mocking, basic |

### Unity Framework

```c
/**
 * @file unity_example.c
 * @brief Example of Unity test framework usage.
 *
 * Unity is lightweight and good for embedded.
 * Get it: git clone https://github.com/ThrowTheSwitch/Unity.git
 */

/* Example test file */
#include "unity.h"
#include "my_module.h"

void setUp(void) {
    /* Called before each test */
}

void tearDown(void) {
    /* Called after each test */
}

void test_module_create_success(void) {
    ModuleConfig cfg = { .size = 10, .flags = 0 };
    ModuleHandle m = module_create(&cfg);
    TEST_ASSERT_NOT_NULL(m);
    module_destroy(m);
}

void test_module_create_null_config(void) {
    ModuleHandle m = module_create(NULL);
    TEST_ASSERT_NULL(m);
}

void test_module_process_overflow(void) {
    ModuleHandle m = module_create(&(ModuleConfig){ .size = 1 });
    char output[16];

    /* Fill beyond capacity */
    for (int i = 0; i < 100; i++) {
        int result = module_process(m, "x", 1, output, sizeof(output));
        TEST_ASSERT(result != 0);  /* Should eventually fail */
    }
    module_destroy(m);
}

/* Main test runner */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_module_create_success);
    RUN_TEST(test_module_create_null_config);
    RUN_TEST(test_module_process_overflow);
    return UNITY_END();
}
```

### CMocka Framework

```c
/**
 * @file cmocka_example.c
 * @brief Example of CMocka test framework usage.
 *
 * CMocka provides mocking capabilities and structured fixtures.
 * Get it: git clone https://git.cryptomilk.org/projects/cmocka.git
 */

/* Example test file */
#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>

/* Function under test */
#include "calculator.h"

/* Mock for external dependency */
int mock_divide(int a, int b) {
    return (int)mock();
}

void test_calculator_add(void** state) {
    (void)state;
    int result = calculator_add(2, 3);
    assert_int_equal(result, 5);
}

void test_calculator_add_negative(void** state) {
    (void)state;
    assert_int_equal(calculator_add(-1, -1), -2);
    assert_int_equal(calculator_add(-1, 1), 0);
}

void test_calculator_divide_success(void** state) {
    (void)state;
    /* Mock expects calls */
    expect_value(mock_divide, a, 10);
    expect_value(mock_divide, b, 2);
    will_return(mock_divide, 5);

    int result = calculator_divide(10, 2);
    assert_int_equal(result, 5);
}

void test_calculator_divide_by_zero(void** state) {
    (void)state;
    int result = calculator_divide(5, 0);
    assert_int_equal(result, -1);  /* Error code */
}

/* Test a module with internal state */
void test_stateful_module(void** state) {
    (void)state;

    ModuleState* s = module_state_create();
    assert_non_null(s);

    module_state_process(s, 10);
    module_state_process(s, 20);
    module_state_process(s, 30);

    assert_int_equal(module_state_sum(s), 60);
    assert_int_equal(module_state_count(s), 3);

    module_state_destroy(s);
}

/* Group tests in a module */
static const struct CMUnitTest calculator_tests[] = {
    cmocka_unit_test(test_calculator_add),
    cmocka_unit_test(test_calculator_add_negative),
    cmocka_unit_test(test_calculator_divide_success),
    cmocka_unit_test(test_calculator_divide_by_zero),
};

static const struct CMUnitTest stateful_tests[] = {
    cmocka_unit_test(test_stateful_module),
};

int main(void) {
    /* Run tests with test group filtering via environment */
    return cmocka_run_group_tests(calculator_tests, NULL, NULL) ||
           cmocka_run_group_tests(stateful_tests, NULL, NULL);
}
```

## Unit Test Organization

### Directory Structure

```
project/
├── src/
│   ├── module_a.c
│   ├── module_b.c
│   └── main.c
├── include/
│   ├── module_a.h
│   └── module_b.h
├── tests/
│   ├── CMakeLists.txt           # Test build configuration
│   ├── unity/                   # Unity framework (submodule or copy)
│   │   ├── unity.h
│   │   └── unity.c
│   ├── cmocka/                  # Or CMocka framework
│   │   └── cmocka.h
│   ├── unit/
│   │   ├── test_module_a.c
│   │   ├── test_module_b.c
│   │   └── fixtures.c           # Shared test fixtures
│   └── integration/
│       └── test_integration.c
└── Makefile or CMakeLists.txt   # Main build
```

### CMake Test Setup

```cmake
# tests/CMakeLists.txt

# Unity framework (if using Unity)
add_subdirectory(unity)

# Or find CMocka
find_package(CMocka 1.1 REQUIRED)

# Unit tests
file(GLOB UNIT_TESTS "unit/*.c")
foreach(test_src ${UNIT_TESTS})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src}
                    ${CMAKE_SOURCE_DIR}/src/*.c  # Module sources
                    $<TARGET_PROPERTY:unity,UNITY_fixture>)
    target_include_directories(${test_name} PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/tests/unity/src
        ${Unity_SOURCE_DIR}/src)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# Coverage
if(ENABLE_COVERAGE)
    foreach(test_src ${UNIT_TESTS})
        get_filename_component(test_name ${test_src} NAME_WE)
        target_coverage(${test_name})
    endforeach()
endif()
```

### Test Naming Conventions

```c
/**
 * Test file naming: test_<module_name>.c
 * Test function naming: test_<description>
 */

/* Good test names — describe what is being tested */
void test_module_create_with_null_config_returns_null(void);
void test_module_create_with_valid_config_returns_handle(void);
void test_module_process_with_valid_input_succeeds(void);
void test_module_process_with_null_input_returns_error(void);
void test_module_process_with_empty_input_returns_zero_bytes(void);
void test_module_destroy_with_null_handles_noop(void);
void test_module_destroy_with_valid_handle_frees_resources(void);

/* Bad test names — too vague */
void test_create(void);         /* What creates what? */
void test_process(void);        /* What is processed? */
void test_error(void);         /* What error? */
void test_null(void);          /* Null what? */
```

## Mock Patterns

### Function Pointer Mocking

```c
/**
 * @file mock_patterns.h
 * @brief Mock patterns for C testing.
 *
 * C has no classes, so mocking is done via function pointers.
 * Design modules to accept function pointers for dependencies.
 */

/**
 * Logger interface — allows mocking for testing.
 */
typedef struct LoggerInterface {
    void (*log)(void* ctx, const char* msg);
    void (*error)(void* ctx, const char* msg);
    void* ctx;
} LoggerInterface;

/**
 * Module under test accepts logger via dependency injection.
 */
int module_create_with_logger(ModuleConfig* cfg, LoggerInterface* logger);

/* Mock implementation */
static char g_log_buffer[1024];
static int g_log_count = 0;

static void mock_log(void* ctx, const char* msg) {
    (void)ctx;
    strncpy(g_log_buffer, msg, sizeof(g_log_buffer) - 1);
    g_log_count++;
}

void test_module_logs_creation(void** state) {
    (void)state;
    LoggerInterface mock_logger = {
        .log = mock_log,
        .error = NULL,
        .ctx = NULL
    };

    ModuleConfig cfg = { 0 };
    int result = module_create_with_logger(&cfg, &mock_logger);

    assert_int_equal(result, 0);
    assert_string_equal(g_log_buffer, "Module created");
}

/**
 * Mock for malloc/free to test memory allocation failures.
 */
static size_t g_mock_alloc_count = 0;
static size_t g_mock_alloc_fail_at = 0;  /* Fail when count == this */

void mock_reset_allocation_tracker(void) {
    g_mock_alloc_count = 0;
    g_mock_alloc_fail_at = 0;
}

void mock_fail_at_allocation(size_t count) {
    g_mock_alloc_fail_at = count;
}

void* mock_malloc(size_t size) {
    g_mock_alloc_count++;
    if (g_mock_alloc_count == g_mock_alloc_fail_at) {
        return NULL;  /* Simulate allocation failure */
    }
    return malloc(size);
}

void test_module_create_fails_when_malloc_fails(void** state) {
    (void)state;
    mock_fail_at_allocation(1);  /* First allocation fails */

    ModuleConfig cfg = { 0 };
    int result = module_create_with_allocator(&cfg, mock_malloc);

    assert_int_equal(result, ERR_NO_MEMORY);
}
```

### Interface Stubs

```c
/**
 * Interface-based stubbing.
 */

/* Define the interface */
typedef struct FileOps {
    FILE* (*fopen)(const char* path, const char* mode);
    int (*fclose)(FILE* f);
    size_t (*fread)(void* ptr, size_t size, size_t nmemb, FILE* f);
    int (*fseek)(FILE* f, long offset, int whence);
} FileOps;

/**
 * Module that accepts custom file operations.
 */
int config_load_with_ops(Config* cfg, const char* path, const FileOps* ops);

/**
 * Stub implementation for testing.
 */
static FILE* stub_fopen_called = NULL;
static FILE* stub_fopen_result = NULL;

static FILE* stub_fopen(const char* path, const char* mode) {
    stub_fopen_called = (void*)path;  /* Capture for assertions */
    return stub_fopen_result;
}

static const FileOps stub_ops = {
    .fopen = stub_fopen,
    .fclose = fclose,
    .fread = fread,
    .fseek = fseek,
};

void test_config_load_file_not_found(void** state) {
    (void)state;
    stub_fopen_result = NULL;  /* Simulate file not found */

    Config cfg;
    int result = config_load_with_ops(&cfg, "/nonexistent", &stub_ops);

    assert_int_equal(result, ERR_NOT_FOUND);
}
```

## Coverage Requirements

### Rule: Minimum 80% coverage for new code

```c
/**
 * Coverage requirements:
 *
 * - New code: minimum 80% line coverage
 * - Critical paths (security, memory): 100% coverage
 * - All error paths must be tested
 * - No code should be unreachable
 */

/* CMake configuration with coverage */
option(ENABLE_COVERAGE "Enable code coverage" OFF)

if(ENABLE_COVERAGE)
    find_program(GCOVR gcovr)
    if(NOT GCOVR)
        message(WARNING "gcovr not found, coverage disabled")
    else()
        set(COVERAGE_FLAGS
            -fprofile-arcs
            -ftest-coverage
            -fno-exceptions  # For C++
            -fno-inline)     # Ensure all functions are testable
        add_compile_options(${COVERAGE_FLAGS})
        add_link_options(${COVERAGE_FLAGS})
    endif()

    # Generate coverage report after tests
    add_custom_target(coverage
        COMMAND ${GCOVR} -r ${CMAKE_SOURCE_DIR}
                --html-details coverage.html
        DEPENDS myapp_test
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
endif()
```

### Coverage Report Example

```bash
# Run tests with coverage
gcovr -r . --html-details coverage.html --text coverage.txt

# coverage.txt output:
# Overall coverage: 87.3% (1234 / 1414 lines)
#   module_a.c: 92.1%
#   module_b.c: 78.4%  <- Below threshold
#   module_c.c: 100%
```

### Test Quality Checklist

- [ ] All public API functions have tests
- [ ] All error return paths are tested
- [ ] All null pointer cases are tested
- [ ] Boundary conditions are tested (empty, full, zero, max)
- [ ] Memory allocation failures are simulated
- [ ] Concurrent access patterns are tested where relevant
- [ ] Coverage reports generated and reviewed
- [ ] Coverage below 80% is justified or code is refactored

## Fuzz Testing

### libFuzzer Integration

```c
/**
 * @file fuzz_test.c
 * @brief Example of libFuzzer integration for fuzz testing.
 *
 * Compile with: -fsanitize=fuzzer,address
 * Run with: ./fuzz_test
 */

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* Header for the function we're fuzzing */
#include "parser.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    /* Allocate buffer for null-terminated string */
    char* input = malloc(size + 1);
    if (input == NULL) return 0;

    memcpy(input, data, size);
    input[size] = '\0';

    /* Call the function under test */
    ParserResult result;
    int parse_result = parse_json(input, &result);

    /* Cleanup */
    if (parse_result == 0) {
        /* If successful, also test cleanup */
        parser_result_cleanup(&result);
    }

    free(input);
    return 0;  /* Non-zero return aborts the fuzzer */
}

/*
 * Build command:
 *   clang -fsanitize=fuzzer,address -g -O1 fuzz_test.c parser.c -o fuzz_test
 *
 * Run:
 *   ./fuzz_test
 *
 * With corpus:
 *   ./fuzz_test corpus_directory/
 */
```

### AFL (American Fuzzy Lop)

```c
/**
 * For projects that cannot use libFuzzer.
 */

/* Main entry for AFL */
#ifdef __AFL_HAVE_MANUAL_CONTROL
void __AFL_INIT(void);
unsigned int __afl_next_input(unsigned char** buf, unsigned int* len);

int main(int argc, char** argv) {
    /* Initialize AFL */
    __AFL_INIT();

    /* Fuzzing loop */
    unsigned char* buf = NULL;
    unsigned int len = 0;
    while (__afl_next_input(&buf, &len)) {
        /* Process input */
        ParserResult result;
        parse_json((const char*)buf, &result);
    }
    return 0;
}
#endif

/*
 * Build:
 *   afl-gcc -g -O1 -fsanitize=address fuzz_afl.c parser.c -o fuzz_afl
 *
 * Run:
 *   afl-fuzz -i corpus/ -o findings/ ./fuzz_afl
 */
```

## Integration Testing

### Black-Box Testing of Public API

```c
/**
 * @file integration_test.c
 * @brief Integration tests — black-box testing of public API.
 *
 * Integration tests verify that components work together.
 * They use the public API only (no internal access).
 */

/**
 * Test the complete workflow:
 * 1. Create library
 * 2. Load configuration
 * 3. Process some data
 * 4. Verify results
 * 5. Clean up
 */
void test_complete_workflow(void** state) {
    (void)state;

    /* Create library context */
    LibraryHandle lib = library_create(&(LibraryConfig){
        .max_size = 1024,
        .flags = LIBRARY_FLAG_NONE,
    });
    assert_non_null(lib);

    /* Load test data */
    const char* test_file = "test_data.bin";
    int load_result = library_load_file(lib, test_file);
    assert_int_equal(load_result, 0);

    /* Process data */
    ProcessResult result;
    int proc_result = library_process(lib, &result);
    assert_int_equal(proc_result, 0);
    assert_int_equal(result.output_size, 256);
    assert_int_equal(result.checksum, 0x12345678);

    /* Check error handling end-to-end */
    LibraryHandle lib2 = library_create(NULL);
    assert_non_null(lib2);

    int bad_result = library_process(lib2, NULL);  /* NULL input */
    assert_int_not_equal(bad_result, 0);  /* Should fail */

    /* Cleanup */
    library_destroy(lib);
    library_destroy(lib2);
}

/**
 * Test file format compatibility.
 * Load files created by older versions.
 */
void test_backward_compatibility(void** state) {
    (void)state;

    LibraryHandle lib = library_create(NULL);
    assert_non_null(lib);

    /* Try loading v1.0 format file */
    int result = library_load_file(lib, "data/v1_format.bin");
    assert_int_equal(result, 0);

    /* Try loading v2.0 format file */
    result = library_load_file(lib, "data/v2_format.bin");
    assert_int_equal(result, 0);

    /* Verify both produce same results */
    // ... compare results ...

    library_destroy(lib);
}

/**
 * Stress test with many operations.
 */
void test_stress_many_operations(void** state) {
    (void)state;

    LibraryHandle lib = library_create(NULL);
    assert_non_null(lib);

    /* Perform many small operations */
    for (int i = 0; i < 10000; i++) {
        char input[32];
        char output[32];
        snprintf(input, sizeof(input), "test_%d", i);

        int result = library_process_string(lib, input, output, sizeof(output));
        assert_int_equal(result, 0);
    }

    library_destroy(lib);
}
```

## Checklist

- [ ] Test framework selected based on project needs
- [ ] Tests are in `tests/` directory parallel to `src/`
- [ ] Each module has corresponding test file
- [ ] Test functions follow naming convention: `test_<description>`
- [ ] All public API functions have tests
- [ ] Error paths and edge cases are covered
- [ ] Memory allocation failures are simulated
- [ ] Minimum 80% coverage for new code
- [ ] Coverage report generated and reviewed
- [ ] Fuzz testing considered for parsers and input handling
- [ ] Integration tests verify end-to-end workflows
- [ ] Tests can run independently and in any order

## Example Prompt Snippets

**Setting up test infrastructure:**
```
Set up unit tests for /projects/mycode/
- Use CMocka framework
- Create tests/ directory with unit/ and integration/ subdirs
- Write tests for all public API functions
- Add CMake test setup
- Target 80% line coverage
```

**Adding fuzz testing:**
```
Add fuzz testing to /projects/parser/
- Use libFuzzer
- Create fuzz_test.c with LLVMFuzzerTestOneInput
- Build with -fsanitize=fuzzer,address
- Run with corpus of valid and invalid inputs
- Add to CI/CD
```

**Testing error paths:**
```
Add tests for error handling in /projects/crypto/
- Test all functions with NULL inputs
- Test allocation failures via mock malloc
- Test buffer overflow cases
- Test concurrent access patterns
- Achieve 100% coverage on error paths
```