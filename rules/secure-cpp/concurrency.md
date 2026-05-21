# C++ Concurrency Safety Rules

Rules and patterns for writing thread-safe C++ code.

## Core Principle

**All shared mutable state must be protected by synchronization. Data races are undefined behavior.**

## Good Patterns

### 1. Mutex Protection

```cpp
// GOOD: Basic mutex protection
#include <mutex>

class ThreadSafeCounter {
    mutable std::mutex mu_;
    int count_ = 0;
public:
    void increment() {
        std::lock_guard<std::mutex> lock(mu_);
        ++count_;
    }

    int get() const {
        std::lock_guard<std::mutex> lock(mu_);
        return count_;
    }
};
```

### 2. Lock Ordering to Prevent Deadlock

```cpp
// GOOD: Consistent lock ordering
class OrderedLock {
    std::mutex mu1_;
    std::mutex mu2_;
    std::vector<int> data1_;
    std::vector<int> data2_;

    // Always lock mu1_ first, then mu2_
    void operation1() {
        std::lock(mu1_, mu2_);  // Lock both simultaneously
        std::lock_guard<std::mutex> lock1(mu1_, std::adopt_lock);
        std::lock_guard<std::mutex> lock2(mu2_, std::adopt_lock);
        // Safe to access data1_ and data2_
    }

    // Same order!
    void operation2() {
        std::lock(mu1_, mu2_);
        std::lock_guard<std::mutex> lock1(mu1_, std::adopt_lock);
        std::lock_guard<std::mutex> lock2(mu2_, std::adopt_lock);
        // Safe
    }
};
```

### 3. Atomic Operations

```cpp
// GOOD: Atomic for simple counters
#include <atomic>

class AtomicCounter {
    std::atomic<int> count_{0};
public:
    void increment() {
        count_.fetch_add(1, std::memory_order_relaxed);
    }

    int get() const {
        return count_.load(std::memory_order_acquire);
    }
};

// GOOD: Atomic with stronger ordering
class ProducerConsumer {
    std::atomic<bool> ready_{false};
    std::atomic<int> data_{0};
public:
    void write(int value) {
        data_.store(value, std::memory_order_relaxed);
        ready_.store(true, std::memory_order_release);
    }

    std::optional<int> read() {
        if (ready_.load(std::memory_order_acquire)) {
            return data_.load(std::memory_order_relaxed);
        }
        return std::nullopt;
    }
};
```

### 4. Thread-Local Storage

```cpp
// GOOD: Thread-local for per-thread data
thread_local std::vector<int> local_buffer;

void process() {
    local_buffer.clear();
    // Each thread has its own buffer - no synchronization needed
    local_buffer.push_back(42);
}
```

### 5. Thread-Safe Singleton

```cpp
// GOOD: Double-checked locking with atomic
class Singleton {
    static std::atomic<Singleton*> instance_;
    static std::mutex mu_;
    // ...
public:
    static Singleton* getInstance() {
        Singleton* tmp = instance_.load(std::memory_order_acquire);
        if (tmp == nullptr) {
            std::lock_guard<std::mutex> lock(mu_);
            tmp = instance_.load(std::memory_order_relaxed);
            if (tmp == nullptr) {
                tmp = new Singleton();
                instance_.store(tmp, std::memory_order_release);
            }
        }
        return tmp;
    }
};

// BETTER: Use call_once (C++11)
class SingletonBetter {
    static std::once_flag flag_;
    static Singleton* instance_;
public:
    static Singleton* getInstance() {
        std::call_once(flag_, []() {
            instance_ = new Singleton();
        });
        return instance_;
    }
};
```

## Bad Patterns

### 1. Data Race

```cpp
// BAD: Unsynchronized shared state
int shared = 0;  // Data race between threads!

void increment() {
    ++shared;  // Read-modify-write is not atomic!
}

// BAD: Non-atomic read-modify-write
void badCounter(std::atomic<int>& counter) {
    int old = counter.load();
    // Race: another thread might modify counter here
    counter.store(old + 1);
}
```

### 2. Deadlock

```cpp
// BAD: Inconsistent lock ordering
class DeadlockRisk {
    std::mutex mu1_;
    std::mutex mu2_;

    void operationA() {
        std::lock_guard<std::mutex> lock1(mu1_);
        std::lock_guard<std::mutex> lock2(mu2_);  // Lock in order 1, 2
        // ...
    }

    void operationB() {
        std::lock_guard<std::mutex> lock2(mu2_);
        std::lock_guard<std::mutex> lock1(mu1_);  // Lock in order 2, 1 - DEADLOCK!
        // ...
    }
};
```

### 3. Lock-Free Mistakes

```cpp
// BAD: Assuming lock-free is always faster/better
class BadLockFree {
    std::atomic<int> value_{0};
public:
    // This has ABA problem!
    void compareExchange() {
        int expected = value_.load();
        // Another thread could modify value and get back to expected
        value_.compare_exchange_strong(expected, expected + 1);
    }
};
```

### 4. Ignoring Thread Safety

```cpp
// BAD: Returning reference to internal state
class BadContainer {
    std::vector<int> data_;
    std::mutex mu_;
public:
    std::vector<int>& getData() {
        std::lock_guard<std::mutex> lock(mu_);
        return data_;  // Exposes unprotected access!
    }
};
```

## Thread-Safe Interfaces

```cpp
// GOOD: Complete thread-safe interface
template<typename T>
class ThreadSafeQueue {
    std::queue<T> queue_;
    mutable std::mutex mu_;
    std::condition_variable cv_;
public:
    void push(T value) {
        std::lock_guard<std::mutex> lock(mu_);
        queue_.push(std::move(value));
        cv_.notify_one();
    }

    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mu_);
        if (queue_.empty()) {
            return std::nullopt;
        }
        T value = std::move(queue_.front());
        queue_.pop();
        return value;
    }

    std::optional<T> popWait() {
        std::unique_lock<std::mutex> lock(mu_);
        cv_.wait(lock, [this] { return !queue_.empty(); });
        T value = std::move(queue_.front());
        queue_.pop();
        return value;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mu_);
        return queue_.empty();
    }
};
```

## Shared State Checklist

| Type | Thread Safety |
|------|---------------|
| `int` (local) | Safe |
| `int` (shared) | Use `std::atomic` |
| `std::vector` (local) | Safe |
| `std::vector` (shared) | Needs mutex or lock-free |
| `std::unique_ptr` (local) | Safe |
| `std::unique_ptr` (shared) | Use `std::shared_ptr` |
| `std::string` (local) | Safe |
| `std::string` (shared) | Needs mutex |

## ThreadSanitizer

```bash
# Compile and run with TSan
g++ -fsanitize=thread -g -O1 -pthread program.cpp -o program
./program
```

## Static Analysis

```bash
clang-tidy -checks='cppcoreguidelines-*,bugprone-*,misc-*' src/*.cpp
```

## Audit Checklist

- [ ] All shared mutable state protected
- [ ] Lock ordering consistent
- [ ] No data races (use TSan to verify)
- [ ] No dangling references to shared state
- [ ] Atomic operations use correct memory ordering
- [ ] Thread-safe singleton patterns used correctly