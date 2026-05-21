# C++ Safety Verification Checklist

## Purpose

Comprehensive safety verification guide for C++ code. Covers memory safety, thread safety, and exception safety — the three pillars of robust C++.

---

## Uninitialized Memory

### Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              UNINITIALIZED MEMORY CHECKLIST                 │
├─────────────────────────────────────────────────────────────┤
│ □ All class members initialized in constructor             │
│ □ All variables initialized at point of declaration      │
│ □ Default member initializers used where appropriate       │
│ □ Trivial types (int, float, pointer) explicitly initialized │
│ □ No reliance on "zero-initialized" static storage        │
│ □ Use of {} or = initializer for POD types               │
│ □ Debug builds use MSAN/ASAN to detect uninit reads        │
└─────────────────────────────────────────────────────────────┘
```

### Patterns

```cpp
// BAD: Uninitialized member
class Bad {
    int* ptr;
    double value;
public:
    Bad() : ptr(nullptr) {}  // value is uninitialized!
};

// GOOD: Initialize all members
class Good {
    int* ptr = nullptr;
    double value = 0.0;  // Default member initializer
public:
    Good() = default;  // All initialized via default member initializers
};

// GOOD: Constructor initialization list
class Good2 {
    int* ptr;
    double value;
public:
    Good2() : ptr(nullptr), value(0.0) {}  // All initialized
};

// GOOD: In-class default for complex types
class Good3 {
    std::vector<int> data_{};
    std::string name_{"unnamed"};
    std::optional<int> count_{std::nullopt};
};

// GOOD: Always initialize in declare
void function() {
    int x = 0;            // POD initialization
    double d = {};        // Zero initialization
    auto ptr = nullptr;  // Pointer initialization

    // Loop with re-initialization
    for (int i = 0; i < 10; ++i) {
        double local = 0.0;  // Re-initialized each iteration
        // ...
    }
}
```

### Detection Tools

```bash
# AddressSanitizer (detects uninitialized memory use)
g++ -std=c++17 -fsanitize=address -g program.cpp

# MemorySanitizer (GCC 12+, Clang) — detects uninitialized reads
clang++ -std=c++17 -fsanitize=memory -g program.cpp

# Valgrind memcheck
valgrind --track-origins=yes ./program
```

---

## Use-After-Free

### Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              USE-AFTER-FREE CHECKLIST                       │
├─────────────────────────────────────────────────────────────┤
│ □ No raw pointers stored beyond object's lifetime          │
│ □ Smart pointers used for heap-allocated objects           │
│ □ References do not outlive referred-to object             │
│ □ Iterators invalidated before container modification      │
│ □ string_view doesn't reference destroyed strings          │
│ □ span doesn't reference destroyed buffers                 │
│ □ Lock-free data structures use proper memory ordering     │
└─────────────────────────────────────────────────────────────┘
```

### Patterns

```cpp
// BAD: Dangling reference
const std::string& bad_function() {
    std::string local = "hello";
    return local;  // Dangling reference — local destroyed on return
}

// GOOD: Return by value for ownership transfer
std::string good_function() {
    std::string local = "hello";
    return local;  // Copy elision — no copy
}

// BAD: Dangling pointer
class Observer {
    const std::string* name_;
public:
    void observe(const std::string& n) { name_ = &n; }
    const std::string& get_name() { return *name_; }  // May dangle
};

// GOOD: Store string_view (with lifetime awareness)
class Observer2 {
    std::string_view name_;
public:
    void observe(std::string_view n) { name_ = n; }  // Callers must ensure lifetime
    std::string_view get_name() const { return name_; }
};

// BAD: Iterator invalidation
std::vector<int> vec = {1, 2, 3, 4, 5};
auto it = vec.begin();
vec.push_back(6);  // May invalidate all iterators if reallocation occurs

// GOOD: Re-acquire iterator after modification
auto it = vec.begin();
vec.push_back(6);
it = vec.begin();  // Re-acquire after modification

// GOOD: Reserve to prevent invalidation
std::vector<int> vec;
vec.reserve(100);  // Pre-allocate to avoid reallocation
auto it = vec.begin();
vec.push_back(6);  // Safe — no reallocation
```

### Detection Tools

```bash
# AddressSanitizer
g++ -std=c++17 -fsanitize=address -g program.cpp

# Debugging: ThreadSanitizer
clang++ -std=c++17 -fsanitize=thread -g program.cpp

# Valgrind
valgrind --leak-check=full ./program
```

---

## Double-Free

### Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              DOUBLE-FREE CHECKLIST                          │
├─────────────────────────────────────────────────────────────┤
│ □ Smart pointers used instead of raw delete                │
│ □ No manual delete on objects managed by smart pointers   │
│ □ Unique_ptr not deleted twice (moved, not copied)        │
│ □ Shared_ptr reference count correct after cycles           │
│ □ enable_shared_from_this only used with shared_ptr       │
│ □ No raw new[]/delete[] for arrays (use vector)           │
└─────────────────────────────────────────────────────────────┘
```

### Patterns

```cpp
// BAD: Double delete via raw pointer
void bad_double_free() {
    auto* ptr = new int(42);
    delete ptr;
    // Later:
    delete ptr;  // DOUBLE FREE
}

// GOOD: Smart pointer — automatic deletion
void good_no_double_free() {
    auto ptr = std::make_unique<int>(42);
    // Automatic cleanup when ptr goes out of scope
}

// BAD: Manual delete of smart pointer resource
void bad_smart_delete() {
    auto sp = std::make_shared<int>(42);
    delete sp.get();  // BAD — shared_ptr will also delete
}

// GOOD: Let smart pointer manage lifetime
void good_smart() {
    auto sp = std::make_shared<int>(42);
    // Use sp.get() only for inspection, never delete
}

// BAD: shared_from_this misuse
void bad_shared_from_this() {
    Bad* raw = new Bad();
    // No shared_ptr created first
    auto sp = raw->get_shared();  // Returns shared_ptr from weak_ptr
    // But there's no shared_ptr owning raw! Dangling.
    delete raw;  // DOUBLE DELETE when sp destroyed
}

// GOOD: shared_from_this usage
void good_shared_from_this() {
    auto sp = std::make_shared<Good>();  // shared_ptr created
    auto sp2 = sp->get_shared();        // OK — shared_from_this works
}
```

---

## Virtual Destructor Checklist

### Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              VIRTUAL DTOR CHECKLIST                         │
├─────────────────────────────────────────────────────────────┤
│ □ All base classes with virtual functions have virtual dtors │
│ □ Polymorphic classes (used via base*) have virtual dtors  │
│ □ Non-polymorphic base classes may use defaulted non-virtual dtors │
│ □ Interface classes (all pure virtual) have virtual dtors  │
│ □ CRTP classes do NOT have virtual dtors                   │
└─────────────────────────────────────────────────────────────┘
```

### Patterns

```cpp
// BAD: Missing virtual destructor
class BadBase {
public:
    virtual void process() = 0;
    // Missing virtual destructor!
};

class Derived : public BadBase {
    int* large_array = new int[1000];
public:
    ~Derived() { delete[] large_array; }  // Never called via base pointer!
    void process() override {}
};

void bad_delete() {
    BadBase* ptr = new Derived();
    delete ptr;  // Only BadBase destructor called — Derived destructor skipped!
}

// GOOD: Virtual destructor in base
class GoodBase {
public:
    virtual ~GoodBase() = default;  // Virtual destructor
    virtual void process() = 0;
};

class GoodDerived : public GoodBase {
    int* large_array = new int[1000];
public:
    ~GoodDerived() { delete[] large_array; }  // Now called correctly
    void process() override {}
};

// GOOD: Interface with virtual destructor
class IInterface {
public:
    virtual ~IInterface() = default;  // Ensure proper cleanup
    virtual void method() = 0;
};

// GOOD: CRTP — no virtual destructor needed
template<typename Derived>
class CRTPBase {
public:
    void interface() {
        static_cast<Derived*>(this)->implementation();
    }
};

class CRTPDerived : public CRTPBase<CRTPDerived> {
public:
    void implementation() { /* ... */ }
};
```

---

## Thread Safety Checklist

### Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              THREAD SAFETY CHECKLIST                        │
├─────────────────────────────────────────────────────────────┤
│ □ All shared mutable data accessed through mutex/sync      │
│ □ Read-write patterns use shared_mutex (reader-writer lock)│
│ □ Lock order consistent to prevent deadlock               │
│ □ std::atomic used for simple counters/flags              │
│ □ Memory ordering correct for lock-free operations        │
│ □ No data races (concurrent access to same memory)        │
│ □ Thread-safe initialization (static local, once_flag)     │
│ □ Thread-safe singleton ( Meyer's singleton or atomic)    │
└─────────────────────────────────────────────────────────────┘
```

### Patterns

```cpp
// BAD: Data race
std::vector<int> shared_vec;  // Race condition if accessed from multiple threads

void bad_writer() {
    shared_vec.push_back(1);  // Not thread-safe
}

// GOOD: Protected access
std::mutex vec_mutex;
std::vector<int> shared_vec;

void good_writer() {
    std::lock_guard<std::mutex> lock(vec_mutex);
    shared_vec.push_back(1);  // Thread-safe
}

// BAD: Lock ordering deadlock
void bad_lock_order(std::mutex& a, std::mutex& b) {
    std::lock_guard<std::mutex> lock_a(a);  // Lock A first
    // ...
    std::lock_guard<std::mutex> lock_b(b);  // Then B — but what if another thread does opposite?
}

// GOOD: Consistent lock ordering (always A then B)
void good_lock_order(std::mutex& a, std::mutex& b) {
    if (&a < &b) {  // Consistent order based on address
        std::lock_guard<std::mutex> lock_a(a);
        std::lock_guard<std::mutex> lock_b(b);
    } else {
        std::lock_guard<std::mutex> lock_b(b);
        std::lock_guard<std::mutex> lock_a(a);
    }
}

// GOOD: std::lock for multiple mutexes (deadlock-free)
void good_std_lock(std::mutex& a, std::mutex& b) {
    std::lock(a, b);  // Acquires both without deadlock
    std::lock_guard<std::mutex> lock_a(a, std::adopt_lock);
    std::lock_guard<std::mutex> lock_b(b, std::adopt_lock);
}

// BAD: Double-checked locking without atomic
class BadSingleton {
    static BadSingleton* instance;
    static std::mutex mtx;
public:
    static BadSingleton* get_instance() {
        if (!instance) {  // First check — not thread-safe!
            std::lock_guard<std::mutex> lock(mtx);
            if (!instance) {  // Second check
                instance = new BadSingleton();  // Race between threads
            }
        }
        return instance;
    }
};

// GOOD: Thread-safe singleton (C++11 guaranteed)
class GoodSingleton {
public:
    static GoodSingleton& get_instance() {
        static GoodSingleton instance;  // Thread-safe initialization
        return instance;
    }

private:
    GoodSingleton() = default;
    GoodSingleton(const GoodSingleton&) = delete;
    GoodSingleton& operator=(const GoodSingleton&) = delete;
};
```

---

## Exception Safety Checklist

### Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              EXCEPTION SAFETY CHECKLIST                     │
├─────────────────────────────────────────────────────────────┤
│ □ Destructors are noexcept (no throws in ~)                │
│ □ Strong guarantee for critical operations (transaction)  │
│ □ Basic guarantee for general operations                   │
│ □ No-throw for move constructors / swap                   │
│ □ RAII used for resource cleanup in presence of exceptions │
│ □ try/catch only where exceptions handled                  │
│ □ Exception thrown only for truly exceptional conditions  │
└─────────────────────────────────────────────────────────────┘
```

### Patterns

```cpp
// BAD: Throwing destructor (causes std::terminate)
class BadDtor {
    std::vector<int> data_;
public:
    ~BadDtor() noexcept(false) {  // DANGEROUS — can cause std::terminate
        if (data_.size() > 1000) {
            throw std::runtime_error("Too large");  // std::terminate if unwinding!
        }
    }
};

// GOOD: No-throw destructor
class GoodDtor {
    std::vector<int> data_;
public:
    ~GoodDtor() noexcept = default;  // Must not throw
};

// GOOD: Strong exception safety via copy-and-swap
class Strongguarantee {
    std::vector<int> data_;
public:
    void replace_all(const std::vector<int>& new_data) {
        // Copy input first (if this throws, original unchanged)
        auto temp = new_data;

        // Then swap (no-copy, only pointer swap)
        temp.swap(data_);  // noexcept — strong guarantee
    }
};

// BAD: Partial failure (no exception safety)
class BadTransaction {
    std::vector<int> items;
public:
    void add_three(int a, int b, int c) {
        items.push_back(a);  // May throw
        items.push_back(b);  // May throw
        items.push_back(c);  // If this throws, state is inconsistent
    }
};

// GOOD: Strong guarantee via rollback
class GoodTransaction {
    std::vector<int> items;
public:
    void add_three(int a, int b, int c) {
        auto original = items;  // Copy state
        try {
            items.push_back(a);  // May throw
            items.push_back(b);  // May throw
            items.push_back(c);  // If throws, original restored
        } catch (...) {
            items = std::move(original);  // Rollback
            throw;
        }
    }
};

// GOOD: noexcept on move operations
class NoexceptMove {
    std::vector<int> data_;
public:
    NoexceptMove(NoexceptMove&&) noexcept = default;
    NoexceptMove& operator=(NoexceptMove&&) noexcept = default;

    // Swap must be noexcept
    void swap(NoexceptMove& other) noexcept {
        data_.swap(other.data_);
    }
};
```

---

## Safety Verification Tools

### Compiler Sanitizers

```bash
# AddressSanitizer — memory errors
g++ -std=c++17 -fsanitize=address -g program.cpp -o program
./program

# ThreadSanitizer — data races
clang++ -std=c++17 -fsanitize=thread -g program.cpp -o program
./program

# MemorySanitizer — uninitialized reads
clang++ -std=c++17 -fsanitize=memory -g program.cpp -o program
./program

# UBSanitizer — undefined behavior
g++ -std=c++17 -fsanitize=undefined -g program.cpp -o program
./program

# Multiple sanitizers
clang++ -std=c++17 -fsanitize=address,thread,undefined -g program.cpp -o program
```

### Static Analysis

```bash
# clang-tidy
clang-tidy source.cpp --checks='*' -p compile_commands.json

# cppcheck
cppcheck --enable=all --std=c++17 source.cpp

# Include what you use
include-what-you-use source.cpp
```

---

## Safety Checklist Summary

```
┌─────────────────────────────────────────────────────────────┐
│              SAFETY VERIFICATION SUMMARY                    │
├─────────────────────────────────────────────────────────────┤
│ Memory Safety:                                             │
│ □ Uninitialized memory: Initialize all variables          │
│ □ Use-after-free: Smart pointers, lifetime awareness      │
│ □ Double-free: Use RAII, avoid manual delete              │
│                                                             │
│ Object Safety:                                             │
│ □ Virtual destructors: All polymorphic base classes        │
│                                                             │
│ Thread Safety:                                             │
│ □ Data races: Protect shared mutable data                  │
│ □ Deadlocks: Consistent lock ordering                      │
│ □ Atomic usage: Correct memory ordering                    │
│                                                             │
│ Exception Safety:                                          │
│ □ Destructors: noexcept — never throw during unwind       │
│ □ Strong/basic guarantee: As required by operation         │
│ □ Move operations: noexcept where possible                 │
│                                                             │
│ Tool Coverage:                                             │
│ □ ASan for memory errors                                   │
│ □ TSan for thread errors                                   │
│ □ MSan for uninitialized reads                            │
│ □ UBSan for undefined behavior                             │
│ □ clang-tidy / cppcheck for static analysis                │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Find memory issues"
```
Run AddressSanitizer on my program to detect:
- Uninitialized memory reads
- Use-after-free
- Double-free
- Memory leaks

Show the sanitized output and fix all detected issues.
```

### "Make this thread-safe"
```
Review the following class for thread safety:
- Identify all shared mutable state
- Add mutex protection where needed
- Use shared_mutex for read-heavy patterns
- Ensure no deadlocks (consistent lock ordering)
- Verify with ThreadSanitizer
```

### "Check exception safety"
```
Review the following code for exception safety:
- Identify which operations can throw
- Determine exception guarantee level for each operation
- Ensure destructors do not throw
- Implement strong guarantee where needed using copy-and-swap
- Verify with noexcept specifications
```