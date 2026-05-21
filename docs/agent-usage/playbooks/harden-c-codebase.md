# Playbook: Harden C Codebase

## Context
Adding security hardening to an existing C project.

## Assumptions
- Existing C codebase (C11 or later)
- Security vulnerabilities identified or suspected
- Need to add defensive programming practices
- Compliance requirements (e.g., MISRA, CERT)

## Steps

### 1. Assess Current State
```
cfk inspect-project --path /path/to/project
cfk security-review-plan --language c --project-path /path/to/project
```

### 2. Enable Security Flags

#### Compiler Hardening
```cmake
# CMake hardening flags
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # Stack protector
    add_compile_options(-fstack-protector-strong)

    # FORTIFY_SOURCE (buffer overflow protection)
    add_compile_options(-D_FORTIFY_SOURCE=2)

    # Position-independent executable
    add_compile_options(-fPIE)
    add_link_options(-pie)
endif()
```

### 3. Buffer Safety Rules

#### Replace Unsafe Functions
```c
// BEFORE: Unsafe
void process(char* input) {
    char buf[256];
    strcpy(buf, input);    // Buffer overflow!
    sprintf(buf, "%s", input);  // Buffer overflow!
}

// AFTER: Safe bounded functions
void process(const char* input, size_t input_size) {
    char buf[256];
    // Use strncpy with null termination
    strncpy(buf, input, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    // Or use snprintf
    snprintf(buf, sizeof(buf), "%s", input);
}
```

#### Bounds-Checked Operations
```c
// Safe memcpy with explicit size
void safe_copy(void* dest, size_t dest_size, const void* src, size_t src_size) {
    if (src_size > dest_size) {
        // Handle overflow
        return;
    }
    memcpy(dest, src, src_size);
}

// Safe string concatenation
char* safe_concat(char* dest, size_t dest_size, const char* src) {
    size_t dest_len = strlen(dest);
    size_t src_len = strlen(src);

    if (dest_len + src_len + 1 > dest_size) {
        return NULL;  // Would overflow
    }

    strcat(dest, src);
    return dest;
}
```

### 4. Integer Safety

#### C23 Checked Arithmetic
```c
// C23 stdckdint.h provides checked arithmetic
#include <stdckdint.h>

bool safe_multiply(size_t a, size_t b, size_t* result) {
    if (ckd_mul(result, a, b)) {
        return false;  // Overflow detected
    }
    return true;
}

bool safe_add(size_t a, size_t b, size_t* result) {
    if (ckd_add(result, a, b)) {
        return false;  // Overflow detected
    }
    return true;
}
```

#### Before C23: Manual Overflow Checks
```c
// Portable overflow detection
bool multiply_size_t(size_t a, size_t b, size_t* result) {
    if (a != 0 && b > SIZE_MAX / a) {
        return false;  // Would overflow
    }
    *result = a * b;
    return true;
}
```

### 5. Null Pointer Safety
```c
// Validate all inputs to public API
int process_data(Context* ctx, const uint8_t* data, size_t len) {
    if (ctx == NULL) {
        return -EINVAL;
    }
    if (data == NULL && len != 0) {
        return -EINVAL;
    }
    // ... rest of implementation
}

// Check malloc return
void* allocate_array(size_t count, size_t element_size) {
    size_t total_size;
    if (!multiply_size_t(count, element_size, &total_size)) {
        return NULL;  // Would overflow
    }

    void* ptr = malloc(total_size);
    if (ptr == NULL) {
        return NULL;  // Allocation failed
    }
    return ptr;
}
```

### 6. Use-after-Free Prevention
```c
// Set pointer to NULL after free
void release_resource(Resource** res) {
    if (res == NULL || *res == NULL) {
        return;
    }

    free((*res)->data);
    (*res)->data = NULL;
    free(*res);
    *res = NULL;  // Prevent use-after-free
}

// Use-after-free detection in debug builds
#ifdef DEBUG
#define SAFE_FREE(ptr) do { \
    void** _pp = (void**)(ptr); \
    free(*_pp); \
    *_pp = NULL; \
} while(0)
#else
#define SAFE_FREE(ptr) do { free(ptr); (ptr) = NULL; } while(0)
#endif
```

### 7. FORTIFY_SOURCE Implementation
```c
// Compile with -D_FORTIFY_SOURCE=2
// Runtime checks for:
// - strcpy -> strcpy_chk
// - strlen -> strlen_chk
// - memcpy -> memcpy_chk

// Safe: Uses checked version at runtime
void safe_operation(char* dest, size_t dest_size, const char* src) {
    size_t src_len = strlen(src);
    if (src_len >= dest_size) {
        return;  // Would overflow
    }
    memcpy(dest, src, src_len + 1);
}
```

### 8. Static Analysis Integration
```bash
# clang-tidy with security checks
clang-tidy -p compile_commands.json \
    -checks='-*,clang-analyzer-*,cert-*,misc-*' \
    -config-file=.clang-tidy \
    src/*.c

# cppcheck with security rules
cppcheck --enable=security --std=c17 --platform=unix64 src/
```

### 9. ASan/UBSan in CI
```bash
# Debug build with sanitizers
cmake -B build -DCMAKE_BUILD_TYPE=Debug \
    -DENABLE_ASAN=ON -DENABLE_UBSAN=ON

cmake --build build
./build/myapp

# Also run with Valgrind
valgrind --leak-check=full ./build/myapp
```

## Security Checklist
- [ ] Stack protector enabled (`-fstack-protector-strong`)
- [ ] FORTIFY_SOURCE=2 for runtime buffer checks
- [ ] No unsafe string functions (strcpy, sprintf, etc.)
- [ ] Integer overflow checks on all size calculations
- [ ] All public API functions validate inputs
- [ ] malloc/calloc return values checked
- [ ] Pointers set to NULL after free
- [ ] ASan passes in debug builds
- [ ] clang-tidy security checks pass
- [ ] cppcheck security analysis clean