# Concurrency Guide for C++

## Purpose

Guide concurrent and parallel programming in C++. Covers thread creation, synchronization primitives, futures, atomics, coroutines, and thread pools.

---

## Thread Creation Patterns

### std::thread (C++11)

```cpp
#include <thread>
#include <vector>
#include <iostream>

void worker(int id, double data) {
    std::cout << "Worker " << id << " processing " << data << "\n";
    // Do work...
}

int main() {
    // Create thread with function + arguments
    std::thread t1(worker, 1, 3.14);
    std::thread t2(worker, 2, 2.71);

    // Wait for completion
    t1.join();
    t2.join();

    // Thread guards prevent accidental join on destruction
    struct ThreadGuard {
        std::thread& t;
        ~ThreadGuard() { if (t.joinable()) t.join(); }
    };

    std::thread t3(worker, 3, 1.41);
    ThreadGuard guard{t3};  // Joins automatically at end of scope
}
```

### std::jthread (C++20) — Cancellable Threads

```cpp
#include <thread>
#include <stop_token>
#include <iostream>

void cancellable_worker(std::stop_token token, int id) {
    while (!token.stop_requested()) {
        // Do work
        std::cout << "Worker " << id << " running\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "Worker " << id << " stopped\n";
}

int main() {
    std::jthread t1(cancellable_worker, 1);
    std::jthread t2(cancellable_worker, 2);

    std::this_thread::sleep_for(std::chrono::milliseconds(350));

    // Request stop — threads will exit gracefully
    t1.request_stop();
    t2.request_stop();

    // No join() needed — jthread auto-joins on destruction
}  // Both threads guaranteed to be stopped here
```

### Lambda Thread Work

```cpp
// Capture thread ID for debugging
std::vector<std::thread> workers;
for (int i = 0; i < 4; ++i) {
    workers.emplace_back([i, &shared_data]() {
        std::thread::id this_id = std::this_thread::get_id();
        log_info("Worker {} started", this_id);

        for (auto& item : shared_data) {
            process(item);  // Safe if shared_data is synchronized
        }
    });
}

for (auto& w : workers) {
    w.join();
}
```

---

## Mutex Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│              MUTEX SELECTION DECISION TREE                  │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  Need to protect SHARED DATA?                              │
│  │                                                          │
│  ├─ YES ──► Multiple threads need to READ data?            │
│  │          │                                              │
│  │          ├─ YES ──► Use std::shared_mutex (C++17)       │
│  │          │        (reader/writer lock)                  │
│  │          │                                              │
│  │          │  shared_lock for reads (non-exclusive)       │
│  │          │  lock() for writes (exclusive)               │
│  │          │                                              │
│  │          └─ NO ──► Use std::mutex                        │
│  │                   (simple exclusive lock)                │
│  │                                                          │
│  └─ NO ──► Use std::atomic for simple types                │
│             (lock-free when possible)                       │
│                                                             │
│  RECURSIVE LOCKS NEEDED?                                   │
│  │                                                          │
│  └─ YES ──► std::recursive_mutex                           │
│             (same thread can lock multiple times)           │
│             AVOID if possible — often indicates design issue│
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### std::mutex

```cpp
#include <mutex>

class ThreadSafeCounter {
    std::mutex mutex_;
    int count_ = 0;

public:
    void increment() {
        std::lock_guard<std::mutex> lock(mutex_);
        ++count_;
    }

    int value() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return count_;
    }
};
```

### std::shared_mutex (Reader-Writer Lock)

```cpp
#include <shared_mutex>

class ThreadSafeCache {
    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, std::string> cache_;

public:
    // Multiple readers can access simultaneously
    std::optional<std::string> get(const std::string& key) const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    // Writers need exclusive access
    void put(const std::string& key, std::string value) {
        std::lock_guard<std::shared_mutex> lock(mutex_);
        cache_[key] = std::move(value);
    }
};
```

### std::timed_mutex

```cpp
#include <timed_mutex>
#include <chrono>

bool try_acquire_with_timeout(std::mutex& m) {
    std::chrono::milliseconds timeout_ms(100);
    return m.try_lock_for(timeout_ms);
}

// Or try until a specific time
bool try_acquire_until(std::timed_mutex& m) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    return m.try_lock_until(deadline);
}
```

---

## Lock Hierarchies

### Deadlock Prevention

```cpp
// RULE: Always lock in consistent order across all code paths
// GOOD: Fixed ordering by address

class Account {
    std::mutex mutex_;
    double balance_ = 0;

    // Always lock lower address first
    void transfer_to(Account& other, double amount) {
        Account* first = this < &other ? this : &other;
        Account* second = this < &other ? &other : this;

        std::lock_guard<std::mutex> lock1(first->mutex_);
        std::lock_guard<std::mutex> lock2(second->mutex_);

        // Perform transfer
        balance_ -= amount;
        other.balance_ += amount;
    }
};

// BETTER: std::lock for multiple mutexes (avoids deadlocks)
void transfer_to(Account& other, double amount) {
    std::lock(mutex_, other.mutex_);  // Locks both atomically
    std::lock_guard<std::mutex> lock1(mutex_, std::adopt_lock);
    std::lock_guard<std::mutex> lock2(other.mutex_, std::adopt_lock);

    balance_ -= amount;
    other.balance_ += amount;
}
```

---

## Future and Promise Patterns

### std::async

```cpp
#include <future>
#include <iostream>

double compute_expensive(int x) {
    // Simulate expensive work
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return x * 2.0;
}

int main() {
    // Launch async task
    std::future<double> fut = std::async(std::launch::async, compute_expensive, 42);

    // Do other work while task runs...

    // Get result (blocks until ready)
    double result = fut.get();
    std::cout << "Result: " << result << "\n";

    // Check if ready without blocking
    if (fut.wait_for(std::chrono::seconds(1)) == std::future_status::ready) {
        // Use result
    }

    return 0;
}
```

### std::promise and std::future

```cpp
#include <future>
#include <thread>
#include <vector>

void async_divide(std::promise<double>&& prom, double a, double b) {
    try {
        if (b == 0) {
            throw std::runtime_error("Division by zero");
        }
        prom.set_value(a / b);  // Send result
    } catch (...) {
        prom.set_exception(std::current_exception());  // Send error
    }
}

int main() {
    std::promise<double> prom;
    std::future<double> fut = prom.get_future();

    std::thread t(async_divide, std::move(prom), 10.0, 2.0);

    try {
        double result = fut.get();
        std::cout << "Result: " << result << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }

    t.join();
    return 0;
}
```

### std::packaged_task

```cpp
#include <future>
#include <functional>

int main() {
    // Create packaged task
    std::packaged_task<int(int, int)> task([](int a, int b) {
        return a + b;
    });

    std::future<int> result = task.get_future();

    // Execute on thread
    std::thread t(std::move(task), 10, 20);
    t.join();

    std::cout << "Sum: " << result.get() << "\n";
    return 0;
}
```

---

## Atomics Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│              ATOMIC OPERATION DECISION TREE                 │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  What operation is needed?                                 │
│                                                             │
│  Counter/Flag only?                                         │
│  ├─ YES ──► std::atomic<T> with default seq_cst           │
│  │          (simple counter, reference counting)          │
│  │                                                          │
│  └─ NO ──► What synchronization is needed?                │
│             │                                              │
│             │  Acquire semantics (read side)               │
│             ├─ YES ──► memory_order_acquire                │
│             │          (ensure dependent reads ordered)    │
│             │                                              │
│             │  Release semantics (write side)              │
│             ├─ YES ──► memory_order_release                │
│             │          (ensure prior writes visible)      │
│             │                                              │
│             │  Both read and write synchronization?       │
│             ├─ YES ──► memory_order_acq_rel                │
│             │          (combined acquire+release)         │
│             │                                              │
│             │  Lock-free data structure?                   │
│             ├─ YES ──► memory_order_seq_cst                │
│             │          (full memory ordering)             │
│             │                                              │
│             │  Relaxed (no ordering needed)?               │
│             └─ YES ──► memory_order_relaxed                │
│                        (counter++, flag set only)         │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### Memory Order Reference

```cpp
std::atomic<int> counter{0};
std::atomic<bool> flag{false};
std::atomic<int> data{0};

// RELAXED: No synchronization, just atomic operation
void relaxed_increment() {
    counter.fetch_add(1, std::memory_order_relaxed);
}

// ACQUIRE: Read that synchronizes with release
void acquire_read() {
    while (!flag.load(std::memory_order_acquire)) {
        std::this_thread::yield();
    }
    // data is now visible (synchronized with release)
    int value = data.load(std::memory_order_relaxed);
}

// RELEASE: Write that synchronizes with acquire
void release_write(int val) {
    data.store(val, std::memory_order_relaxed);
    flag.store(true, std::memory_order_release);  // Synchronizes
}

// ACQ_REL: Combined acquire-release
void acq_rel_exchange(std::atomic<int>& expected, int desired) {
    expected.compare_exchange_strong(
        expected, desired,
        std::memory_order_acq_rel,
        std::memory_order_acquire);
}

// SEQ_CST (default): Full sequential consistency
void seq_cst_write() {
    data.store(42, std::memory_order_seq_cst);  // Full barrier
    flag.store(true, std::memory_order_seq_cst);
}
```

### Atomic Flag for Spin Lock

```cpp
class SpinLock {
    std::atomic_flag flag = ATOMIC_FLAG_INIT;

public:
    void lock() {
        while (flag.test_and_set(std::memory_order_acquire)) {
            // Spin — yield to other hyperthreads
            std::this_thread::yield();
        }
    }

    void unlock() {
        flag.clear(std::memory_order_release);
    }
};

std::lock_guard<SpinLock> lock(spin_lock_instance);
```

---

## Coroutines Status: EXPERIMENTAL

### Warning

```
┌─────────────────────────────────────────────────────────────┐
│  ⚠️  C++20 COROUTINES ARE EXPERIMENTAL                        │
│                                                             │
│  - Limited compiler support (GCC 12+, Clang 15+, MSVC)     │
│  - Standard library coroutine support is minimal            │
│  - Debugging support is poor                                │
│  - Most third-party coroutine libraries need the heap       │
│                                                             │
│  Only use when:                                             │
│  - User explicitly requests coroutines                     │
│  - Compiler support validated                              │
│  - You understand coroutine lifetime management            │
└─────────────────────────────────────────────────────────────┘
```

### Minimal Coroutine Example

```cpp
#if __cpp_coroutines >= 201902L
#include <coroutine>
#include <iostream>

struct HelloCoroutine {
    struct promise_type {
        HelloCoroutine get_return_object() {
            return std::coroutine_handle<promise_type>::from_promise(*this);
        }
        std::suspend_never initial_suspend() { return {}; }
        std::suspend_never final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { throw; }
    };
};

HelloCoroutine say_hello() {
    std::cout << "Hello\n";
    co_await std::suspend_always{};
    std::cout << "World\n";
}

int main() {
    auto h = say_hello();
    h.resume();  // Run until first suspend
    h.destroy(); // Clean up
}
#endif
```

---

## Thread Pools

### Basic Thread Pool

```cpp
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>

class ThreadPool {
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool stop_ = false;

public:
    explicit ThreadPool(std::size_t threads = std::thread::hardware_concurrency()) {
        for (std::size_t i = 0; i < threads; ++i) {
            workers_.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(mutex_);
                        cv_.wait(lock, [this] { return stop_ || !tasks_.empty(); });

                        if (stop_ && tasks_.empty()) return;
                        task = std::move(tasks_.front());
                        tasks_.pop();
                    }
                    task();
                }
            });
        }
    }

    template<typename F, typename... Args>
    auto enqueue(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>> {
        using return_type = std::invoke_result_t<F, Args...>;
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...));

        std::future<return_type> result = task->get_future();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            tasks_.emplace([task]() { (*task)(); });
        }
        cv_.notify_one();
        return result;
    }

    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
        }
        cv_.notify_all();
        for (auto& w : workers_) {
            w.join();
        }
    }
};
```

### hardware_concurrency() Usage

```cpp
// Default thread count for thread pools
std::size_t optimal_threads = std::thread::hardware_concurrency();

// Note: Returns 0 if implementation cannot detect
if (optimal_threads == 0) {
    optimal_threads = 4;  // Fallback
}

// Reserve threads in pool
ThreadPool pool(std::thread::hardware_concurrency());
```

---

## Concurrency Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              CONCURRENCY CHECKLIST                          │
├─────────────────────────────────────────────────────────────┤
│ Thread Creation:                                            │
│ □ Prefer std::jthread over std::thread (auto-cancel)      │
│ □ std::hardware_concurrency() as default pool size        │
│ □ Join all threads before exit                             │
│                                                             │
│ Mutex Selection:                                           │
│ □ std::mutex for simple exclusive access                  │
│ □ std::shared_mutex for reader-writer patterns            │
│ □ std::timed_mutex when timeout needed                    │
│ □ std::recursive_mutex — AVOID if possible                │
│                                                             │
│ Lock Safety:                                               │
│ □ Always lock mutex before accessing shared data          │
│ □ Lock in consistent order to prevent deadlock             │
│ □ Use std::lock for multiple mutex acquisition             │
│ □ Keep critical sections small                             │
│                                                             │
│ Atomics:                                                    │
│ □ Use std::atomic for simple types                        │
│ □ memory_order_acquire for read synchronization           │
│ □ memory_order_release for write synchronization          │
│ □ memory_order_seq_cst (default) for full ordering        │
│ □ memory_order_relaxed only for independent counters      │
│                                                             │
│ Futures:                                                    │
│ □ std::async for simple async tasks                       │
│ □ std::promise/std::future for custom async               │
│ □ std::packaged_task for task wrapping                    │
│                                                             │
│ Coroutines (C++20):                                        │
│ □ EXPERIMENTAL — requires explicit validation             │
│ □ Only use with user request and validated support        │
│                                                             │
│ Thread Pools:                                               │
│ □ Use thread pool instead of creating threads per task    │
│ □ hardware_concurrency() for default size                 │
│ □ Shutdown pool gracefully before destruction             │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Make this thread-safe"
```
Make the following class thread-safe:
- Add appropriate mutex (shared_mutex for read-heavy workload)
- Add const methods with shared_lock
- Add non-const methods with lock_guard
- Ensure no race conditions
```

### "Create a thread pool"
```
Create a thread pool implementation:
- Use std::hardware_concurrency() for thread count
- Support std::async-style enqueueing
- Graceful shutdown on destruction
- Non-copyable, move-capable
```

### "Use atomics instead of mutex"
```
Replace the mutex-protected counter with std::atomic:
- Choose appropriate memory ordering
- Show before/after performance comparison
- Ensure the atomic version is correct for the use case
```
