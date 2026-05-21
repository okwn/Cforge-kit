# Performance Guide for C++

## Purpose

Guide performance optimization decisions in C++. Covers measurement tools, inlining, memory allocation, copy elision, cache-friendly patterns, and SIMD basics.

---

## Performance Measurement

### Mandatory First Step

```
RULE: Always measure before optimizing.

Do not optimize based on intuition. Profile first to identify
the actual bottleneck. Optimization effort should focus on
the hottest code paths.
```

### Profiling Tools

#### perf (Linux)

```bash
# Profile a running process
perf record -g -p <pid>

# Profile with call graph
perf record -g --call-graph dwarf ./my_program

# Analyze results
perf report
perf annotate --symbol=<function>

# Hardware counters
perf stat -e cycles,instructions,cache-misses,branch-misses ./my_program
```

#### Valgrind/Callgrind

```bash
# Callgrind for instruction-level analysis
valgrind --tool=callgrind ./my_program
kcachegrind callgrind.out.*  # Visualize

# Massif for heap profiling
valgrind --tool=massif ./my_program
ms_print massif.out.*
```

#### Tracy (Real-Time Profiler)

```cpp
// Tracy integration
#include <tracy/Tracy.hpp>

void hot_function() {
    ZoneScoped;  // Automatic zone profiling

    for (int i = 0; i < 1000; ++i) {
        TracyMessage("Processing", 9);
        // Work
    }
}
```

### Microbenchmarking

```cpp
// Simple benchmark harness
#include <chrono>
#include <iostream>

template<typename Func>
double benchmark(Func f, int iterations = 1000) {
    // Warmup
    for (int i = 0; i < 100; ++i) f();

    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; ++i) {
        f();
    }
    auto end = std::chrono::high_resolution_clock::now();

    return std::chrono::duration<double, std::milli>(end - start).count() / iterations;
}

void test_function() {
    // ...
}

int main() {
    double ms = benchmark(test_function, 10000);
    std::cout << "Average: " << ms << " ms\n";
}
```

---

## Inlining Decisions

### When to Hint for Inlining

```
GOOD CANDIDATES for inline:
- Small functions (1-10 instructions)
- Functions called in tight loops
- Template implementations in headers
- Move constructors/assignment operators
- Accessor methods (getters/setters)

BAD CANDIDATES for inline:
- Large functions (100+ instructions)
- Functions with complex control flow
- Virtual functions (unless devirtualization possible)
- Functions with address taken (used as callbacks)
- Recursive functions
```

### Compiler Inlining Controls

```cpp
// Inline hint (suggestion to compiler)
inline double square(double x) { return x * x; }

// Always inline (strong suggestion)
__attribute__((always_inline)) inline int fast_abs(int x) {
    return x < 0 ? -x : x;
}

// Never inline (for debugging, profiling, or when inlining causes bloat)
__attribute__((noinline)) void debug_log(const char* msg);

// MSVC equivalents
#ifdef _MSC_VER
    #define ALWAYS_INLINE __forceinline
    #define NOINLINE __declspec(noinline)
#else
    #define ALWAYS_INLINE __attribute__((always_inline))
    #define NOINLINE __attribute__((noinline))
#endif
```

### Link-Time Optimization (LTO)

```cmake
# CMake: Enable LTO/IPO
include(CheckIPOSupported)
check_ipo_supported(RESULT LTO_WORKS OUTPUT LTO_ERROR)

if(LTO_WORKS)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

# GCC/Clang: -flto flag
# g++ -std=c++17 -O3 -flto -c file1.cpp -o file1.o
# g++ -std=c++17 -O3 -flto file1.o file2.o -o program

# MSVC: /GL flag
# cl /O2 /GL file1.cpp
# link /LTCG file1.obj file2.obj
```

### Inlining and Header-Only Libraries

```cpp
// inline keyword required for ODR in headers
// header.hpp
#ifndef HEADER_HPP
#define HEADER_HPP

namespace mylib {

// inline REQUIRED — defined in header, potentially in multiple TUs
inline int add(int a, int b) { return a + b; }

// inline NOT required for templates (they're implicitly inline)
template<typename T>
T max_value(T a, T b) { return a > b ? a : b; }

}  // namespace mylib

#endif
```

---

## Memory Allocation

### Arena/Pool Allocation

```cpp
// Stack arena for short-lived allocations
class Arena {
    std::vector<std::byte> buffer_;
    std::size_t offset_ = 0;

public:
    explicit Arena(std::size_t size) : buffer_(size) {}

    void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) {
        std::size_t padding = (alignment - (offset_ % alignment)) % alignment;
        if (offset_ + padding + size > buffer_.size()) {
            throw std::bad_alloc();
        }
        void* ptr = buffer_.data() + offset_ + padding;
        offset_ += padding + size;
        return ptr;
    }

    void reset() { offset_ = 0; }  // Fast deallocation
};

// Usage in hot path
void process_batch(Arena& arena, const std::vector<Item>& items) {
    auto* results = static_cast<Result*>(arena.allocate(
        sizeof(Result) * items.size(), alignof(Result)));

    for (std::size_t i = 0; i < items.size(); ++i) {
        new (&results[i]) Result(items[i]);
    }
    // All freed with arena.reset()
}
```

### Small Vector Optimization (SSO/SBO)

```cpp
// Small buffer optimization — vector stores small strings inline
class SmallString {
    static constexpr std::size_t SSO_SIZE = 15;
    char data_[SSO_SIZE + 1];  // +1 for null terminator
    std::size_t size_ = 0;

    // SSO for strings up to 15 chars
    char sso_data_[SSO_SIZE + 1];
    // Heap storage for larger strings
    char* heap_data_ = nullptr;
    std::size_t capacity_ = 0;

public:
    // ... constructors, destructor, methods ...
};

// std::string typically has SSO for strings up to 15-23 chars
// Check implementation-specific: sizeof(std::string) is typically 32-64 bytes
```

### std::vector Growth Strategy

```cpp
// std::vector typically grows by 1.5x or 2x
// reserve() to avoid reallocations when size is known
std::vector<double> values;
values.reserve(1000);  // Pre-allocate for 1000 elements

// Reserve only if truly needed — don't waste memory
// reserve() does not change size()
```

### Allocation Patterns to Avoid

```cpp
// BAD: Frequent small allocations in loop
for (int i = 0; i < 1000000; ++i) {
    std::string s = std::to_string(i);  // Allocates in loop
    process(s);
}

// GOOD: Reuse buffer or use arena
std::string s;
s.reserve(20);  // Pre-allocate
for (int i = 0; i < 1000000; ++i) {
    s = std::to_string(i);  // Reuses buffer
    process(s);
}

// GOOD: Arena allocation
Arena arena(1024 * 1024);  // 1MB arena
for (int i = 0; i < 1000000; ++i) {
    auto* s = arena.allocate<String>();
    new (s) String(std::to_string(i));
}
```

---

## Copy Elision and RVO

### Guaranteed Copy Elision (C++17)

C++17 guarantees copy elision in certain situations — copy/move constructor need not be called.

```cpp
// C++17: Mandatory copy elision
T factory() {
    return T{1, 2, 3};  // No copy/move — constructed directly in caller's memory
}

// This was NOT guaranteed before C++17
// In C++14, the compiler MAY elide the copy, but it must still be valid
```

### Return Value Optimization (RVO)

```cpp
// Named RVO (NRVO) — compiler optimizes named return values
Widget make_widget() {
    Widget w;
    w.set_id(42);
    return w;  // Compiler may elide copy — construct in caller's memory
}

// Even better: Let compiler decide
Widget make_widget() {
    return Widget{42};  // Guaranteed elision in C++17
}
```

### When Copy Elision Doesn't Apply

```cpp
// Copy NOT elided — source is a parameter
Widget factory(Widget w) {  // w is a parameter
    return w;  // Copy/move required — w is in caller's stack frame
}

// Copy required — different names
Widget factory(bool flag) {
    Widget a, b;
    return flag ? a : b;  // Both branches create different objects
    // Copy/move required
}
```

---

## Cache-Friendly Patterns

### Data-Oriented Design

```cpp
// BAD: Array of Structures (AoS) — poor cache utilization
struct Particle_AoS {
    float x, y, z;
    float vx, vy, vz;
    float mass;
    float radius;
};

std::vector<Particle_AoS> particles;  // Stride: sizeof(Particle_AoS)

// GOOD: Structure of Arrays (SoA) — cache-friendly
struct ParticleSystem {
    std::vector<float> pos_x, pos_y, pos_z;
    std::vector<float> vel_x, vel_y, vel_z;
    std::vector<float> mass;
    std::vector<float> radius;
};

// When updating, access is sequential through each array
for (std::size_t i = 0; i < n; ++i) {
    pos_x[i] += vel_x[i] * dt;  // Sequential access — cache-friendly
}
```

### Memory Layout and Padding

```cpp
// BAD: Unintentional padding due to ordering
struct BadLayout {
    char a;      // +0
    double b;    // +8 (3 bytes padding)
    char c;      // +16
    int d;       // +20 (3 bytes padding)
};  // sizeof: 24

// GOOD: Reorder for minimal padding
struct GoodLayout {
    double b;    // +0
    int d;       // +8
    char a;      // +12
    char c;      // +13
};  // sizeof: 16

// BEST: Use alignas for explicit control
struct ExplicitLayout {
    alignas(8) double b;
    alignas(4) int d;
    alignas(1) char a;
    alignas(1) char c;
};
```

### Prefetching

```cpp
// Software prefetch — hint to CPU to load data into cache
void process_with_prefetch(float* data, std::size_t n) {
    constexpr std::size_t PREFETCH_DISTANCE = 16;  // Entries ahead to prefetch

    for (std::size_t i = 0; i < n; ++i) {
        // Prefetch data that's coming up
        __builtin_prefetch(&data[i + PREFETCH_DISTANCE], 0, 3);

        // Work on current item
        data[i] = compute(data[i]);
    }
}

// Read-write prefetch
__builtin_prefetch(&data[i + PREFETCH_DISTANCE], 1, 3);  // 1 = write prefetch
```

---

## SIMD Basics

### Compiler Auto-Vectorization

```cpp
// Simple loops may auto-vectorize with -O3 -march=native
void add_vectors(float* __restrict__ out,
                 const float* __restrict__ in1,
                 const float* __restrict__ in2,
                 std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = in1[i] + in2[i];  // Compiler may auto-vectorize
    }
}

// Explicit hint for vectorization
void add_vectors_hint(float* __restrict__ out,
                      const float* __restrict__ in1,
                      const float* __restrict__ in2,
                      std::size_t n) {
    #pragma omp simd
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = in1[i] + in2[i];
    }
}
```

### Portable SIMD with std::experimental::simd

```cpp
#if __cplusplus >= 202002L
#include <experimental/simd>

namespace simd = std::experimental::simd;

void add_simd(float* __restrict__ out,
              const float* __restrict__ in1,
              const float* __restrict__ in2,
              std::size_t n) {
    using f32 = simd::native<float>;

    std::size_t i = 0;
    for (; i + f32::size() <= n; i += f32::size()) {
        f32 a = f32::load_aligned(&in1[i]);
        f32 b = f32::load_aligned(&in2[i]);
        (a + b).store_aligned(&out[i]);
    }

    // Tail remainder
    for (; i < n; ++i) {
        out[i] = in1[i] + in2[i];
    }
}
#endif
```

### GCC/Clang Intrinsics

```cpp
// x86 SSE/AVX intrinsics
#include <immintrin.h>

void add_avx(float* __restrict__ out,
             const float* __restrict__ in1,
             const float* __restrict__ in2,
             std::size_t n) {
    for (std::size_t i = 0; i < n; i += 8) {
        __m256 a = _mm256_loadu_ps(&in1[i]);
        __m256 b = _mm256_loadu_ps(&in2[i]);
        __m256 sum = _mm256_add_ps(a, b);
        _mm256_storeu_ps(&out[i], sum);
    }
}
```

---

## Performance Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              PERFORMANCE OPTIMIZATION CHECKLIST             │
├─────────────────────────────────────────────────────────────┤
│ Measurement:                                                │
│ □ Profile before optimizing (perf, Tracy, Valgrind)       │
│ □ Identify hot paths via profiling                         │
│ □ Set baseline performance metrics                         │
│ □ Measure after optimization to verify improvement        │
│                                                             │
│ Inlining:                                                   │
│ □ Small hot functions marked inline / always_inline        │
│ □ Large functions NOT inlined                              │
│ □ LTO enabled for whole-program optimization               │
│ □ Address-taken functions not forcibly inlined             │
│                                                             │
│ Memory Allocation:                                         │
│ □ Arena/pool allocation for hot paths                      │
│ □ Reserve vector capacity when size known                  │
│ □ Avoid allocations in tight loops                        │
│ □ SSO for small strings                                    │
│                                                             │
│ Copy Elision:                                              │
│ □ RVO/NRVO leveraged (C++17 mandatory elision)           │
│ □ Return by value instead of out parameters               │
│ □ std::move only when actually moving                     │
│                                                             │
│ Cache Patterns:                                            │
│ □ SoA layout for large data structures                     │
│ □ Sequential memory access preferred                      │
│ □ Padding minimized via reordering or alignas              │
│ □ Prefetching for non-sequential access patterns          │
│                                                             │
│ SIMD:                                                       │
│ □ Auto-vectorization with -O3 -march=native               │
│ □ Manual vectorization for critical loops                 │
│ □ Portable SIMD libraries for cross-platform             │
│ □ Test on target architecture                             │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Profile my code"
```
Profile the following C++ code to identify bottlenecks:
- Use perf record with call graph
- Show the top 10 hot functions
- Recommend where to focus optimization effort
```

### "Add arena allocation"
```
Add arena allocation to my data processing pipeline:
- Create a thread-local Arena for temporary allocations
- Replace new/delete in the hot loop with arena.allocate
- Ensure no memory leaks (arena.reset at batch end)
- Benchmark before/after
```

### "Optimize memory layout"
```
Optimize the memory layout of my particle system:
- Convert from Array-of-Structures to Structure-of-Arrays
- Reorder struct members to minimize padding
- Add prefetching to the update loop
- Benchmark cache misses before/after
```
