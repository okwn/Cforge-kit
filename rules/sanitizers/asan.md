# AddressSanitizer (ASan) Configuration

AddressSanitizer is a memory error detector that finds:
- Out-of-bounds reads and writes
- Use-after-free
- Double-free
- Stack buffer overflow
- Memory leaks (with LSan)

## Compiler Flags

### GCC/Clang

```bash
# Compilation
gcc -fsanitize=address -g -O1 program.c -o program

# Or for optimization
gcc -fsanitize=address -g -O2 program.c -o program

# Linking (if different from compilation)
gcc -fsanitize=address -g program.o -o program
```

### MSVC

```bash
cl /fsanitize=address /Zi /Od program.c
```

## CMake Integration

```cmake
# Debug build with ASan
add_compile_options(
    -fsanitize=address
    -fno-omit-frame-pointer
    -g
)
add_link_options(-fsanitize=address)
```

## Detection Capabilities

### Out-of-Bounds Access

```c
// DETECTED: Stack buffer overflow
void stack_overflow() {
    int buffer[10];
    buffer[10] = 42;  // ASan detects this!
}

// DETECTED: Heap buffer overflow
void heap_overflow() {
    int* buffer = malloc(10 * sizeof(int));
    buffer[10] = 42;  // ASan detects this!
    free(buffer);
}

// DETECTED: Global buffer overflow
int global_buffer[10];
void global_overflow() {
    global_buffer[10] = 42;  // ASan detects this!
}
```

### Use-After-Free

```c
// DETECTED: Use after free
void use_after_free() {
    int* ptr = malloc(sizeof(int));
    free(ptr);
    *ptr = 42;  // ASan detects this!
}

// DETECTED: Use after scope
void* g_ptr;
void bad_scope() {
    int buffer[100];
    g_ptr = buffer;
}  // buffer goes out of scope - use after scope!
void use_after_scope() {
    int* p = g_ptr;
    *p = 42;  // ASan detects this!
}
```

### Double-Free

```c
// DETECTED: Double free
void double_free() {
    int* ptr = malloc(sizeof(int));
    free(ptr);
    free(ptr);  // ASan detects this!
}
```

### Memory Leaks

```c
// DETECTED: Memory leak
void memory_leak() {
    int* ptr = malloc(sizeof(int));
    // Missing free!
    // ASan detects this on exit (use LSAN_OPTIONS=detect_leaks=1)
}
```

## Good Patterns

```c
// GOOD: Proper bounds checking
void safe_copy(char* dest, size_t dest_size, const char* src, size_t src_size) {
    if (dest == NULL || src == NULL) return;
    size_t copy_size = (src_size < dest_size) ? src_size : dest_size - 1;
    memcpy(dest, src, copy_size);
    dest[copy_size] = '\0';
}

// GOOD: Using safe integer arithmetic
#include <stdckdint.h>  // C23
bool safe_multiply(size_t* result, size_t a, size_t b) {
    if (ckd_mul(result, a, b)) {
        return false;  // Overflow detected
    }
    return true;
}

// GOOD: Automatic cleanup with compound literals (C99)
void auto_cleanup_demo() {
    char* buffer = malloc(100);
    if (buffer) {
        // Use buffer...
        free(buffer);
    }
}
```

## Environment Variables

```bash
# Leak detection (enabled by default in ASan)
LSAN_OPTIONS=detect_leaks=1

# Exit code on error
ASAN_OPTIONS=halt_on_error=1

# Continue after error (for testing)
ASAN_OPTIONS=halt_on_error=0:continue_on_error=1

# Symbolize stack traces
ASAN_OPTIONS=symbolize=1

# Custom allocator settings
ASAN_OPTIONS=alloc_dealloc_mismatch=1
```

## Suppressions

```bash
# asan.supp
# Suppress leak in intentionally cached data
leak:cache_create
leak:connection_pool

# Suppress known issues in third-party code
interceptor_via_lib:libthird_party.so
```

## Troubleshooting

### Slow compilation
Use `-O1` instead of `-O0` for faster ASan builds.

### Missing debug info
Ensure `-g` is used for line numbers in reports.

### False positive leaks
Use `__attribute__((annotate("leak_check_no")))` to mark intentionally leaked memory.

### Android NDK
```bash
ndk-build APP_CFLAGS="-fsanitize=address"
ndk-build APP_LDFLAGS="-fsanitize=address"
```