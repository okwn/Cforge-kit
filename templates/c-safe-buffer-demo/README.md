# c_safe_buffer_demo - Safe Buffer Handling Demonstration

A C17 demonstration project showing safe buffer handling patterns that prevent common security vulnerabilities like buffer overflows, format string attacks, and truncation issues.

## Key Features

- **Safe Buffer API**: Bounded buffer operations that cannot overflow
- **Safe String Functions**: Alternatives to unsafe `string.h` functions
- **Sanitizers Enabled**: ASAN and UBSAN detect any issues during development
- **Comprehensive Tests**: Edge case coverage including boundary conditions

## Unsafe Patterns Demonstrated

This project documents common unsafe patterns and their safe alternatives:

### Unsafe: `strcpy()` / `strcat()`

```c
// UNSAFE - No bounds checking, buffer overflow risk
char buf[16];
strcpy(buf, user_input);    // Dangerous!
strcat(buf, more_input);   // Dangerous!

// SAFE - Always bounded and null-terminated
char buf[16];
safe_strcpy(buf, sizeof(buf), user_input);
safe_strcat(buf, sizeof(buf), more_input);
```

### Unsafe: `sprintf()`

```c
// UNSAFE - No bounds checking, format string vulnerability
sprintf(buf, user_input);  // Format string attack possible!

// SAFE - Format string is fixed, user input is data
safe_buffer_append_format(&buf, &written, "%s", user_input);
```

### Unsafe: `strncpy()`

```c
// UNSAFE - May NOT null-terminate if source >= n
strncpy(buf, src, sizeof(buf));  // buf may not be null-terminated!

// SAFE - Always null-terminates
safe_strcpy(buf, sizeof(buf), src);  // Always safe
```

## Building

### Using CMake Presets (Recommended)

```bash
# Debug build with sanitizers (default)
cmake --preset debug
cmake --build --preset debug

# Release build (no sanitizers)
cmake --preset release
cmake --build --preset release

# ASAN build
cmake --preset asan
cmake --build --preset asan

# UBSAN only
cmake --preset ubsan
cmake --build --preset ubsan

# clang-tidy static analysis
cmake --preset clang-tidy
cmake --build --preset clang-tidy

# C23 experimental
cmake --preset c23
cmake --build --preset c23
```

### Using Shell Scripts

```bash
# Build with default (debug) preset
./scripts/build.sh

# Build with specific preset
./scripts/build.sh asan

# Run tests
./scripts/test.sh
```

### Manual Build

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON
cmake --build .
```

## Running

```bash
# Run the demonstration
./build/debug/c_safe_buffer_demo

# Run the tests
ctest --preset debug --output-on-failure
```

## Safe Buffer API

### Buffer Structure

```c
typedef struct safe_buffer_t {
    char *data;       // Buffer memory (caller-owned)
    size_t capacity; // Maximum capacity
    size_t size;      // Current content length
} safe_buffer_t;
```

### Key Functions

| Function | Purpose |
|----------|---------|
| `safe_buffer_init()` | Initialize with existing buffer |
| `safe_buffer_append_char()` | Append single character |
| `safe_buffer_append_string()` | Append string with bounds checking |
| `safe_buffer_append_format()` | Safe snprintf alternative |
| `safe_buffer_clear()` | Zero and reset buffer |

### Safe String Functions

| Function | Safe Alternative To |
|----------|-------------------|
| `safe_strcpy()` | `strcpy()`, `strncpy()` |
| `safe_strcpy_s()` | `strcpy()` with truncation detection |
| `safe_strcat()` | `strcat()`, `strncat()` |
| `safe_strcat_s()` | `strcat()` with truncation detection |
| `safe_memcpy()` | `memcpy()` with bounds checking |
| `safe_memset()` | `memset()` with bounds checking |

## Project Structure

```
c_safe_buffer_demo/
├── CMakeLists.txt
├── CMakePresets.json
├── include/
│   └── safe_buffer.h      # Safe buffer API
├── src/
│   ├── safe_buffer.c     # Implementation
│   └── demo.c            # Demonstration program
├── tests/
│   └── test_safe_buffer.c # Catch2 unit tests
├── scripts/
│   ├── build.sh          # Build script
│   └── test.sh           # Test script
├── .clang-format
├── .clang-tidy
└── .gitignore
```

## Unsafe Patterns Avoided

| Unsafe Pattern | Problem | Safe Alternative |
|----------------|---------|-------------------|
| `strcpy(dest, src)` | No bounds check | `safe_strcpy()` |
| `strcat(dest, src)` | No bounds check | `safe_strcat()` |
| `sprintf(buf, fmt, ...)` | No bounds, format attack | `safe_buffer_append_format()` |
| `strncpy(dest, src, n)` | May not null-terminate | `safe_strcpy()` |
| `gets(buf)` | No bounds, removed from C11 | `fgets(buf, size, stdin)` |
| `scanf("%s", buf)` | No bounds | `scanf("%99s", buf)` with width |

## Testing Strategy

### Boundary Conditions Tested

- Empty buffers
- Single-character buffers
- Full buffers (overflow attempts)
- Truncation scenarios
- NULL pointer handling
- Zero-size buffers

### Running Tests

```bash
# Build and run tests
./scripts/test.sh

# Or manually
cmake --build --preset debug
ctest --preset debug --output-on-failure

# Run with verbose output
ctest --preset debug -V
```

## Sanitizers

Sanitizers are enabled by default in debug/asan presets:

- **Address Sanitizer (ASAN)**: Detects heap-buffer-overflow, use-after-free, etc.
- **Undefined Behavior Sanitizer (UBSAN)**: Detects null dereference, signed overflow, etc.

To verify buffer safety:

```bash
cmake --preset asan
cmake --build --preset asan
ctest --preset debug --output-on-failure
```

No sanitizer warnings should appear for correct usage of the safe buffer API.

## Dependencies

- CMake 3.21+
- C compiler (GCC, Clang, or MSVC)
- Catch2 (fetched automatically)
- Optional: clang-tidy, clang-format

## Educational Notes

### Why `strncpy` is Unsafe

```c
char buf[8];
strncpy(buf, "Hello World", sizeof(buf));
// buf = "Hello W"  (no null terminator!)
// strlen(buf) = 8  (reads past the buffer!)
```

### Why `sprintf` is Dangerous

```c
// Format string vulnerability
char buf[256];
sprintf(buf, user_input);  // If user_input = "%s%s%s", stack leaks!

// Safe version
safe_buffer_append_format(&buf, &written, "%s", user_input);
// user_input is always treated as data, never as format
```

### Why `gets` Was Removed

`gets()` has no way to specify buffer size:

```c
char buf[8];
gets(buf);  // No way to say "only 8 bytes" - always dangerous!
// Removed in C11 (ISO/IEC 9899:2011)
```