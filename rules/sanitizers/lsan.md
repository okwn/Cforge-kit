# LeakSanitizer (LSan) Configuration

LSan detects memory leaks that are not freed before program exit.

## Usage

LSan is typically used together with ASan (ASan includes LSan):

```bash
# LSan is included in ASan
gcc -fsanitize=address -g program.c -o program

# Explicit leak detection with LSAN_OPTIONS
LSAN_OPTIONS=detect_leaks=1 ./program
```

## Standalone LSan

For projects where ASan overhead is too high:

```bash
# Compile with LSan
gcc -fsanitize=leak -g program.c -o program
```

## CMake Integration

```cmake
# Leak sanitizer (included in ASan)
if(ENABLE_LSAN)
    add_compile_options(
        -fsanitize=leak
        -g
    )
    add_link_options(-fsanitize=leak)
endif()
```

## Detection Capabilities

### Memory Leak

```c
// DETECTED: Memory never freed
void memory_leak() {
    int* ptr = malloc(sizeof(int));
    // ptr never freed
}

// DETECTED: Lost reference to allocated memory
void lost_reference() {
    int* ptr = malloc(sizeof(int));
    ptr = malloc(sizeof(int));  // First allocation leaked!
    free(ptr);
}
```

### Handle Leak

```c
// DETECTED: File handle leak
void file_leak() {
    FILE* f = fopen("data.txt", "r");
    if (f) {
        // Read from file...
        // Missing fclose(f)!
    }
}

// DETECTED: Resource leak
void resource_leak() {
    int fd = open("/dev/null", O_RDONLY);
    if (fd >= 0) {
        // Use fd...
        // Missing close(fd)!
    }
}
```

## Good Patterns

### malloc/free

```c
// GOOD: Proper cleanup
void proper_malloc() {
    int* ptr = malloc(sizeof(int));
    if (ptr) {
        *ptr = 42;
        free(ptr);
    }
}
```

### fopen/fclose

```c
// GOOD: Proper file handle cleanup
void proper_file() {
    FILE* f = fopen("data.txt", "r");
    if (f) {
        // Read from file...
        fclose(f);  // Always close
    }
}

// BETTER: Use fclose in all code paths
int read_data() {
    FILE* f = fopen("data.txt", "r");
    if (!f) return -1;

    int result = read_all(f);
    fclose(f);
    return result;
}
```

### Intentional Leaks

```c
// INTENTIONAL LEAK: Long-lived cache
static int* global_cache = NULL;

void init_cache() {
    if (!global_cache) {
        global_cache = malloc(CACHE_SIZE);
    }
}

// Mark as intentionally leaked for LSan
void leak_noop(void* p) {
    // This function does nothing but annotates memory
    // Use: __attribute__((annotate("leak_check_no")))
}

// C11 / C23 annotation
__attribute__((annotate("leak_check_no")))
static void* intentional_leak = NULL;
```

## Environment Variables

```bash
# Enable leak detection (default in ASan)
LSAN_OPTIONS=detect_leaks=1

# Leak detection threshold (bytes)
LSAN_OPTIONS=leak_check_ns=1:max_leak_size=1048576

# Print statistics on exit
LSAN_OPTIONS=stats=1

# Stack trace depth
LSAN_OPTIONS=max_stack_frames=25
```

## Suppressions

```bash
# lsan.supp
# Suppress leaks in specific functions
leak:init_cache
leak:create_arena

# Suppress leaks in libraries
leak:sqlite3_open
leak:getaddrinfo
leak:SSL_new

# Suppress leaks above threshold
leak:memory_allocator
```

## Leak Detection in Tests

```c
// Test that intentionally leaks (for benchmarking)
void test_alloc_leak() {
    // In leak detection tests, this is intentional
    // Use __attribute__((annotate("leak_check_no")))
}

// Or use LeaksAllocateWhat
#define TEST_LEAK() do { \
    __lsan::LeakCheckDisabler _disabler; \
    /* allocations here won't be reported as leaks */ \
} while(0)
```

## Exit Codes

| Code | Meaning |
|------|---------|
| 0 | No leaks detected |
| 1 | Leaks detected |
| 23 | Multiple leaks in multiple tests |

## Integration with Test Frameworks

```c
// CMocka leak detection
#define TEST_ASSERT_NO_LEAKS() \
    do { \
        __lsan::LeakCheckDisabler _leak_disabler; \
        /* test code */ \
    } while(0)

// GoogleTest leak detection
class LeakCheck {
public:
    ~LeakCheck() {
        if (HasLeak()) {
            FAIL() << "Memory leak detected";
        }
    }
};
```