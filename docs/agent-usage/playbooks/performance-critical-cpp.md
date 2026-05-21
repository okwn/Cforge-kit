# Playbook: Performance-Critical C++

## Context
Setting up a C++ project for performance-critical applications (trading systems, games, real-time audio, high-frequency data processing).

## Assumptions
- Modern C++ (C++20 or later for best performance features)
- Latency-sensitive, not throughput-sensitive
- May need SIMD, cache-aware algorithms
- Deterministic behavior required

## Steps

### 1. Choose Stack
Use `cfk recommend --language cpp --project-type service --performance-critical --safety-level production`:
- Standard: C++20 (concepts, ranges, constexpr algorithms)
- Build: CMake with LTO/IPO
- Deps: Minimal (avoid heavy deps)
- Tests: GoogleTest (fine-grained timing)
- Static analysis: clang-tidy (cpp-strict)

### 2. CMake Configuration
```cmake
cmake_minimum_required(VERSION 3.21)
project(perfapp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Aggressive optimization
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)

# Compiler flags for performance
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -march=native  # CPU-specific optimizations
        -mtune=native
        -ffast-math
        -funroll-loops
        -flto
    )
endif()

# No sanitizer overhead in release
add_executable(perfapp src/main.cpp src/engine.cpp)
target_link_libraries(perfapp PRIVATE Threads::Threads)
```

### 3. C++20 Performance Features

#### std::expected (C++23, use alternative for C++20)
```cpp
#include <optional>

// For C++20, use std::optional as alternative
// For C++23, use std::expected for non-throwing error handling

// Error handling without exceptions
std::optional<Data> parseMessage(const uint8_t* buffer, size_t len) {
    if (len < HEADER_SIZE) return std::nullopt;
    // ...
    return Data{};
}
```

#### Constexpr Algorithms (C++20)
```cpp
#include <array>
#include <algorithm>

// All computation at compile time
constexpr auto computeLookupTable() {
    std::array<int, 256> table{};
    for (int i = 0; i < 256; i++) {
        table[i] = transform(i);
    }
    return table;
}

static constexpr auto LUT = computeLookupTable();

// Use in runtime
int value = LUT[input_byte];
```

#### Ranges (C++20)
```cpp
#include <ranges>
#include <vector>

// Composable, lazy operations
auto result = data
    | std::views::filter([](auto x) { return x > 0; })
    | std::views::transform([](auto x) { return x * 2; })
    | std::views::take(100);
```

#### std::span for Zero-Copy Views
```cpp
#include <span>

// Pass data without copying
void processBuffer(std::span<const std::byte> data) {
    // No copying, just view
    for (auto byte : data) { /* ... */ }
}
```

### 4. Cache-Aware Data Structures
```cpp
#include <vector>
#include <cstdlib>

// SoA (Structure of Arrays) for better cache utilization
struct ParticleSoA {
    std::vector<float> pos_x;
    std::vector<float> pos_y;
    std::vector<float> pos_z;
    std::vector<float> vel_x;
    // ...
};

void updateParticles(ParticleSoA& p, float dt) {
    // All pos_x contiguous in memory = better cache
    for (size_t i = 0; i < p.pos_x.size(); i++) {
        p.pos_x[i] += p.vel_x[i] * dt;
    }
}

// Avoid AoS (Array of Structures) for hot loops
// struct Particle { float x, y, z, vx, vy, vz; }; // Poor cache
```

### 5. SIMD Intrinsics
```cpp
#include <immintrin.h>

// Process 4 floats at once
void processSimd(const float* a, const float* b, float* out, size_t count) {
    for (size_t i = 0; i < count; i += 4) {
        __m128 va = _mm_load_ps(a + i);
        __m128 vb = _mm_load_ps(b + i);
        __m128 vr = _mm_add_ps(va, vb);
        _mm_store_ps(out + i, vr);
    }
}

// Or use std::experimental::simd (C++26) or highway library
```

### 6. Lock-Free Data Structures
```cpp
#include <atomic>

// Lock-free ring buffer
template<typename T, size_t N>
class RingBuffer {
    std::array<T, N> buffer_;
    std::atomic<size_t> read_idx_{0};
    std::atomic<size_t> write_idx_{0};

public:
    bool push(T item) {
        size_t wi = write_idx_.load(std::memory_order_relaxed);
        size_t ri = read_idx_.load(std::memory_order_acquire);
        if ((wi - ri) >= N) return false;  // Full

        buffer_[wi % N] = std::move(item);
        write_idx_.store(wi + 1, std::memory_order_release);
        return true;
    }

    std::optional<T> pop() {
        size_t ri = read_idx_.load(std::memory_order_relaxed);
        size_t wi = write_idx_.load(std::memory_order_acquire);
        if (wi == ri) return std::nullopt;  // Empty

        T item = std::move(buffer_[ri % N]);
        read_idx_.store(ri + 1, std::memory_order_release);
        return item;
    }
};
```

### 7. Memory Pools
```cpp
#include <memory>
#include <array>

// Pre-allocated memory pool (no malloc in hot path)
template<typename T, size_t N>
class Pool {
    alignas(T) std::array<std::byte, sizeof(T) * N> memory_;
    std::atomic<size_t> next_free_{0};

public:
    template<typename... Args>
    T* alloc(Args&&... args) {
        size_t idx = next_free_.fetch_add(1, std::memory_order_relaxed);
        if (idx >= N) return nullptr;
        return new (&memory_[idx * sizeof(T)]) T(std::forward<Args>(args)...);
    }

    void reset() {
        next_free_.store(0, std::memory_order_relaxed);
    }
};
```

### 8. Benchmarking and Profiling
```cpp
#include <chrono>
#include <iostream>

class ScopedTimer {
    using Clock = std::chrono::high_resolution_clock;
    const char* name_;
    const Clock::time_point start_;
public:
    ScopedTimer(const char* name) : name_(name), start_(Clock::now()) {}
    ~ScopedTimer() {
        auto elapsed = std::chrono::duration<double, std::milli>(
            Clock::now() - start_).count();
        std::cout << name_ << ": " << elapsed << "ms\n";
    }
};

// Usage
void hotFunction() {
    ScopedTimer timer("hotFunction");
    // ...
}
```

### 9. CMake Test with Timing
```cpp
#include <gtest/gtest.h>
#include <chrono>

TEST(Performance, LatencyBudget) {
    auto start = std::chrono::high_resolution_clock::now();
    processCriticalPath();
    auto end = std::chrono::high_resolution_clock::now();

    auto latency = std::chrono::duration<double, std::micro>(end - start).count();
    EXPECT_LT(latency, 100.0);  // Must complete in <100us
}
```

### 10. CI Performance Regression
```yaml
jobs:
  perf-test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Build
        run: cmake -B build -DCMAKE_BUILD_TYPE=Release
      - name: Run benchmarks
        run: ./build/perf_benchmark --iterations=10000
      - name: Compare
        run: |
          # Fail if latency > threshold
          if ((latency > threshold)); then
            echo "PERFORMANCE REGRESSION: latency exceeded"
            exit 1
          fi
```

## Performance Checklist
- [ ] C++20 with concepts, ranges, constexpr
- [ ] LTO/IPO enabled in Release
- [ ] `-march=native` or target-specific flags
- [ ] No heap allocation in hot paths (pools/pre-allocation)
- [ ] Lock-free structures for concurrency
- [ ] Cache-aware data layout (SoA vs AoS)
- [ ] SIMD where applicable
- [ ] Benchmark tests with latency budgets
- [ ] Performance regression CI gate