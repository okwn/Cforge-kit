# C++ Exception Safety Rules

Rules and patterns for writing exception-safe C++ code.

## Core Principle

**All code must maintain invariants even when exceptions are thrown. Resources must be released, and objects must remain in valid states.**

## Exception Safety Levels

### Level 1: Basic Guarantee
- No resource leaks
- Objects remain in *some* valid state
- Program may throw, but no undefined behavior

### Level 2: Strong Guarantee
- Operation either succeeds completely or has no effect
- Objects end up in the state they were before the operation

### Level 3: No-Throw Guarantee
- Operations are guaranteed not to throw
- Used for critical paths (destructors, move operations)

## Good Patterns

### 1. noexcept Destructors

```cpp
// GOOD: Destructors are noexcept by default
class Resource {
    std::vector<int> data_;
public:
    ~Resource() noexcept {
        // If this throws, std::terminate is called
        // Keep it simple!
    }
};

// GOOD: Destructors with cleanup
class File : std::FILE* {
public:
    ~File() noexcept {
        if (file_) {
            std::fclose(file_);  // Should not throw
        }
    }
};
```

### 2. noexcept Move Operations

```cpp
// GOOD: noexcept move for strong guarantee
class Widget {
    std::vector<int> data_;
public:
    Widget(Widget&& other) noexcept : data_(std::move(other.data_)) {}

    Widget& operator=(Widget&& other) noexcept {
        if (this != &other) {
            data_ = std::move(other.data_);
        }
        return *this;
    }
};

// Use std::move_if_noexcept for containers
template<typename T>
void push_back(T&& item) {
    if constexpr (std::is_nothrow_move_constructible_v<T>) {
        container_.push_back(std::move(item));
    } else {
        container_.push_back(item);  // Copy if move might throw
    }
}
```

### 3. RAII for Exception Safety

```cpp
// GOOD: RAII prevents leaks
class Transaction {
    DatabaseConnection& db_;
public:
    Transaction(DatabaseConnection& db) : db_(db) {
        db_.beginTransaction();
    }

    ~Transaction() noexcept {
        try {
            db_.commit();
        } catch (...) {
            db_.rollback();  // Log and continue
        }
    }
};

void performOperation(DatabaseConnection& db) {
    Transaction t(db);  // Commits on success, rolls back on exception
    // If exception thrown, destructor rolls back
}
```

### 4. try-catch with RAII

```cpp
// GOOD: Catch and re-throw with cleanup
class Cleanup {
public:
    ~Cleanup() noexcept {
        // Always runs, even after re-throw
    }
};

void complexOperation() {
    Cleanup cleanup;  // Runs even if exception thrown

    try {
        // Operations that might throw
        operation1();
        operation2();
        operation3();
    } catch (const std::exception& e) {
        log(e.what());
        throw;  // Re-throw after cleanup
    }
}
```

### 5. Uncaught Exceptions

```cpp
// GOOD: Use uncaught_exceptions() for cleanup decisions
class Session {
    bool committed_ = false;
public:
    ~Session() noexcept {
        if (!committed_ && std::uncaught_exceptions() > 0) {
            rollback();  // Only rollback if exception in flight
            // (In C++17, use uncaught_exceptions() without ()
        }
    }

    void commit() {
        committed_ = true;
        doCommit();
    }

    void rollback() noexcept { /* ... */ }
};
```

## Bad Patterns

### 1. Throwing Destructor

```cpp
// BAD: Throwing destructor
class Bad {
    ~Bad() {
        throw std::runtime_error("Destructor");  // std::terminate!
    }
};

// GOOD: Catch in destructor
class Good {
    ~Good() noexcept {
        try {
            riskyOperation();
        } catch (...) {
            // Log but don't throw
        }
    }
};
```

### 2. Non-Strong Guarantee

```cpp
// BAD: Fails halfway - object in invalid state
void BadString::append(const char* s) {
    // If realloc throws, data_ is nullptr!
    resize(strlen(s));
    copy(s);  // Could throw
}

// GOOD: Strong guarantee - copy first, then swap
void GoodString::append(const char* s) {
    GoodString temp(*this);  // Copy
    temp.append_internal(s);  // Might throw, but *this unchanged
    swap(temp);  // No-throw swap
}
```

### 3. Exception in Constructor

```cpp
// BAD: Resource leak in constructor
class BadResource {
    int* data_;
public:
    BadResource(size_t n) {
        data_ = new int[n];
        if (something_fails) {
            throw std::runtime_error("Failed");
            // new int[n] is leaked!
        }
    }
};

// GOOD: Use member initializers with RAII
class GoodResource {
    std::vector<int> data_;  // RAII - no leak
public:
    GoodResource(size_t n) : data_(n) {
        if (something_fails) {
            throw std::runtime_error("Failed");
            // data_ is cleaned up automatically
        }
    }
};
```

### 4. noexcept on Potentially Throwing

```cpp
// BAD: noexcept on function that throws
void badFunction() noexcept {
    std::string s;
    s = "hello";  // Might throw std::bad_alloc
    throw std::runtime_error("Oops");  // Calls std::terminate!
}

// GOOD: No noexcept if it might throw
void goodFunction() {
    // Can throw, caller should handle
}
```

## noexcept Usage Guidelines

| Function | Should be noexcept? |
|----------|-------------------|
| Destructor | Almost always (implicit) |
| Move constructor | Yes, if possible |
| Move assignment | Yes, if possible |
| Swap | Yes |
| Accessors | Yes |
| Operations that allocate | No |
| Operations that can fail | No |

## Static Analysis

### Clang-Tidy

```bash
clang-tidy -checks='cppcoreguidelines-special-member-functions,google-exception-move-from-self' src/*.cpp
```

### Cppcheck

```bash
cppcheck --enable=all --std=c++17 src/
```

## Audit Checklist

- [ ] Destructors do not throw
- [ ] Move operations are noexcept
- [ ] Critical operations provide strong guarantee
- [ ] RAII used for all resources
- [ ] No-throw swap for strong guarantee pattern
- [ ] Uncaught exceptions handled correctly