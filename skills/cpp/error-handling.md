# Error Handling in C++

## Purpose

Guide error handling decisions in C++. Covers exceptions, expected/result patterns, noexcept, and error code conventions.

---

## Exceptions vs std::expected (std::result) Patterns

### Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│              ERROR HANDLING DECISION TREE                   │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  Is the error "exceptional" (shouldn't normally happen)?    │
│  Examples: file corruption, out-of-memory, invariant broken │
│  │                                                          │
│  ├─ YES ──► Use EXCEPTIONS                                  │
│  │          (programming errors, contract violations)       │
│  │                                                          │
│  └─ NO ──► Is the error expected in normal operation?       │
│             Examples: invalid user input, file not found,  │
│                        network timeout                      │
│             │                                              │
│             ├─ YES ──► Use std::expected<T, E> (C++23)     │
│             │        or std::error_code / return codes     │
│             │        (recoverable, expected failures)      │
│             │                                              │
│             └─ NO ──► Consider static_assert / assertion   │
│                         (logic errors that should not happen)│
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### When to Use Exceptions

Use exceptions for truly exceptional situations that indicate:

- **Invariant violations** — object in invalid state
- **Programming errors** — precondition/postcondition broken
- **Resource exhaustion** — out of memory, stack overflow
- **I/O corruption** — disk read failure, network partition
- **Impossible conditions** — case that should never happen

```cpp
// GOOD: Exception for impossible case
class StringSplitter {
    const std::string& str_;
    std::size_t pos_ = 0;
public:
    explicit StringSplitter(const std::string& s) : str_(s) {}

    std::string next_token(char delim) {
        if (pos_ >= str_.size()) {
            throw std::out_of_range("No more tokens");
        }
        auto start = pos_;
        auto end = str_.find(delim, start);
        if (end == std::string::npos) {
            end = str_.size();
        }
        pos_ = end + 1;
        return str_.substr(start, end - start);
    }
};
```

### When NOT to Use Exceptions

Do NOT use exceptions for expected failures:

```cpp
// BAD: Exception for expected failure
bool load_config(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Config file not found");  // BAD — expected
    }
    return true;
}

// GOOD: Return status or use expected
std::optional<Config> load_config(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        return std::nullopt;  // Expected — file may not exist
    }
    Config cfg;
    file >> cfg;
    return cfg;
}
```

### std::expected (C++23)

Use std::expected for expected failures where the caller must handle the failure case:

```cpp
#if __cplusplus >= 202302L
#include <expected>

std::expected<Config, std::error_code> load_config(const Path& path) {
    std::ifstream file(path);
    if (!file) {
        return std::unexpected(
            std::error_code(errno, std::system_category()));
    }

    Config cfg;
    file >> cfg;
    return cfg;
}

// Usage
auto result = load_config(path);
if (result) {
    use(result.value());
} else {
    handle_error(result.error());
}

// Chaining with and_then
auto parsed = load_config(path)
    .and_then([](Config&& cfg) {
        return validate_config(std::move(cfg));
    });
#endif
```

### std::error_code for System Errors

```cpp
// GOOD: std::error_code for system/library errors
#include <system_error>

std::error_code open_file(const char* path, std::FILE*& out) {
    std::FILE* f = std::fopen(path, "r");
    if (!f) {
        return std::error_code(errno, std::system_category());
    }
    out = f;
    return std::error_code();  // Success
}

void caller() {
    std::FILE* file;
    auto ec = open_file("data.txt", file);
    if (ec) {
        std::cerr << "Failed to open: " << ec.message() << "\n";
        return;
    }
    // Use file...
}
```

---

## noexcept Usage Rules

### When to Mark Functions noexcept

Mark functions noexcept when:

1. They do not throw by design
2. Move constructors and move assignment operators
3. Swap functions
4. Small, leaf-level functions
5. Any function where throwing would be a programming error

```cpp
// GOOD: noexcept on move operations
class Buffer {
    std::vector<char> data_;
public:
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(Buffer&&) noexcept = default;

    // Small accessor — no throw
    const char* data() const noexcept { return data_.data(); }
    std::size_t size() const noexcept { return data_.size(); }

    // Swap should be noexcept
    void swap(Buffer& other) noexcept {
        data_.swap(other.data_);
    }
};
```

### noexcept and Virtual Functions

```cpp
// Virtual destructors should be noexcept
class Base {
public:
    virtual ~Base() noexcept = default;

    // If base implementation is noexcept, override should be too
    virtual void process() noexcept { /* default impl */ }

    // Non-noexcept virtual function
    virtual std::vector<int> get_data() { return {}; }
};

class Derived : public Base {
public:
    ~Derived() noexcept override = default;

    void process() noexcept override { /* optimized */ }

    // Cannot be noexcept — base is not noexcept
    std::vector<int> get_data() override { return {1, 2}; }
};
```

### noexcept Lambda

```cpp
// noexcept lambda
auto safe_divide = [](double a, double b) noexcept -> double {
    return b != 0.0 ? a / b : 0.0;
};

// noexcept specifier in template
template<typename T>
void destroy(T* p) noexcept(std::is_nothrow_destructible_v<T>) {
    delete p;  // Only noexcept if T's destructor is noexcept
}
```

### Conditional noexcept

```cpp
// Move constructor conditionally noexcept
template<typename T>
class List {
    struct Node {
        T data;
        Node* next = nullptr;
    };
    Node* head_ = nullptr;

public:
    // noexcept if T's move constructor is noexcept
    List(List&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
        : head_(other.head_) {
        other.head_ = nullptr;
    }
};
```

### noexcept Operator

```cpp
// Check at compile time if function is noexcept
static_assert(noexcept(std::declval<int&>() + std::declval<int&>()),
              "operator+ should be noexcept for int");

template<typename T>
void call_maybe_throws(T& obj) {
    if constexpr (noexcept(obj.process())) {
        obj.process();
    } else {
        try {
            obj.process();
        } catch (...) {
            // Handle
        }
    }
}
```

---

## Throwing Guidelines

### What Constitutes an Exception-Worthy Error

```
EXCEPTION-WORTHY:
✓ Running out of memory (std::bad_alloc)
✓ Stack overflow
✓ File system corruption
✓ Invariant violation (programming error)
✓ Contract violation (precondition/postcondition)
✓ Data corruption
✓ Thread pool exhaustion with no alternative
✓ Critical resource acquisition failure

NOT EXCEPTION-WORTHY:
✗ Invalid user input
✗ File not found (expected)
✗ Network timeout (expected in distributed systems)
✗ Parsing failure for malformed input
✗ Resource temporarily unavailable
✗ Authentication failure
✗ Validation failure
```

### Throwing Best Practices

```cpp
// GOOD: Specific exception types
void process_config(const Config& cfg) {
    if (!cfg.is_valid()) {
        throw std::invalid_argument("Config validation failed");
    }
    // ...
}

// GOOD: Structured error information
class ConfigurationError : public std::runtime_error {
    std::string config_key_;
    std::string reason_;
public:
    ConfigurationError(std::string key, std::string reason)
        : std::runtime_error("Config error: " + key + ": " + reason)
        , config_key_(std::move(key))
        , reason_(std::move(reason)) {}

    const std::string& key() const { return config_key_; }
    const std::string& reason() const { return reason_; }
};

throw ConfigurationError("timeout", "must be positive integer");

// GOOD: Exception hierarchy for different error categories
class NetworkError : public std::runtime_error {
    int status_code_;
public:
    NetworkError(int code, const std::string& msg)
        : std::runtime_error(msg), status_code_(code) {}
};

class HttpError : public NetworkError {
    std::string url_;
public:
    HttpError(int code, const std::string& url)
        : NetworkError(code, "HTTP " + std::to_string(code)), url_(url) {}
};
```

### Anti-Patterns

```cpp
// BAD: Throwing raw strings
throw "error message";  // Cannot be caught by type

// BAD: Throwing unrelated types
throw 42;  // What does 42 mean?

// BAD: Swallowing exceptions
try {
    risky_operation();
} catch (...) {
    // Silent swallow — error is lost
}

// GOOD: Catch by const reference
try {
    risky_operation();
} catch (const std::exception& e) {
    log_error(e.what());
    throw;  // Re-throw if needed
}
```

---

## Exception Safety Guarantees

### Three Levels

```
┌─────────────────────────────────────────────────────────────┐
│  GUARANTEE      │ DESCRIPTION                               │
├─────────────────────────────────────────────────────────────┤
│ no-throw        │ Operation will never throw               │
│                 │ Must handle all errors internally        │
│                 │ Used for: destructors, move ops, swap    │
├─────────────────────────────────────────────────────────────┤
│ strong          │ Either succeeds completely, or fails      │
│                 │ and leaves state unchanged                │
│                 │ Used for: transactions, atomic operations │
├─────────────────────────────────────────────────────────────┤
│ basic           │ Either succeeds, or fails but             │
│                 │ object remains in valid state             │
│                 │ Destructor still runs, resources released│
│                 │ Used for: most data structures            │
├─────────────────────────────────────────────────────────────┤
│ none            │ No guarantee — object may be corrupted    │
│                 │ AVOID unless your code is trivially       │
│                 │ destructible                              │
└─────────────────────────────────────────────────────────────┘
```

### Implementing Strong Exception Safety

```cpp
// GOOD: Copy-and-swap for strong exception safety
class Inventory {
    std::vector<Item> items_;
    std::unordered_map<ItemId, std::size_t> index_;
public:
    void add_item(Item item) {
        // Copy input — if this throws, original unchanged
        Item copy = std::move(item);

        // Check all operations can succeed before modifying state
        auto id = copy.id();
        if (index_.contains(id)) {
            throw std::invalid_argument("Item already exists");
        }

        // Now modify state — these operations are noexcept or
        // the failure leaves state unchanged
        items_.push_back(std::move(copy));
        index_[id] = items_.size() - 1;
    }
};
```

### noexcept Destructor Rule

```
CRITICAL: Destructors must be noexcept by default.

If a destructor can throw, and during stack unwinding another
exception is active, std::terminate is called.

If you must handle errors in destruction:
1. Log the error
2. Set a flag or status
3. Do NOT throw

NEVER write:
~MyClass() noexcept(false) {  // DANGEROUS
    if (bad_state) throw std::runtime_error("bad");
}
```

---

## Logging Errors

### Structured Logging

```cpp
// GOOD: Structured logging with context
#include <source_location>

void log_error(const std::string& message,
               const std::source_location& loc = std::source_location::current()) {
    std::cerr << "[" << loc.file_name() << ":" << loc.line()
              << "] ERROR: " << message << "\n";
}

// Or with a proper logging library
void process_order(const Order& order) {
    try {
        validate_order(order);
        execute_order(order);
    } catch (const std::exception& e) {
        logger.error("Order processing failed",
            "order_id", order.id(),
            "error", e.what(),
            "file", __FILE__,
            "line", __LINE__);
        throw;
    }
}
```

### Error Context Propagation

```cpp
// GOOD: Wrapping exceptions with context
class ServiceError : public std::runtime_error {
    std::string service_name_;
    int error_code_;
public:
    template<typename... Args>
    ServiceError(const std::string& svc, int code, const char* msg, Args&&... args)
        : std::runtime_error(fmt::format(msg, std::forward<Args>(args)...))
        , service_name_(svc)
        , error_code_(code) {}

    const std::string& service() const { return service_name_; }
    int code() const { return error_code_; }
};

try {
    database.query("SELECT * FROM users");
} catch (const std::exception& e) {
    throw ServiceError("database", errno, "Query failed: {}", e.what());
}
```

---

## Error Handling Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              ERROR HANDLING CHECKLIST                        │
├─────────────────────────────────────────────────────────────┤
│ Exceptions:                                                 │
│ □ Used for exceptional cases (invariant broken, corruption) │
│ □ NOT used for expected failures (invalid input, not found)│
│ □ Specific exception types thrown                           │
│ □ Caught by const reference                                 │
│ □ Not silently swallowed                                    │
│                                                             │
│ noexcept:                                                   │
│ □ Marked on move constructors/assignment                   │
│ □ Marked on swap functions                                  │
│ □ Destructors are noexcept by default                       │
│ □ Used on small, leaf-level functions                       │
│                                                             │
│ std::expected (C++23):                                      │
│ □ Used for expected/recoverable failures                    │
│ □ Chained with and_then / or_else                          │
│ □ value() or error() explicitly handled                     │
│                                                             │
│ Exception Safety:                                           │
│ □ Destructors do not throw                                  │
│ □ Strong guarantee provided where required                  │
│ □ Basic guarantee provided by default                       │
│ □ No-throw for move/swap operations                         │
│                                                             │
│ Logging:                                                    │
│ □ Structured logging with context                          │
│ □ Source location captured                                  │
│ □ Error codes included                                      │
│ □ Exception chain preserved                                 │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Add error handling to my API"
```
Add proper error handling to the following API:
- Use std::expected<T, std::error_code> for expected failures
  (file not found, invalid input, network timeout)
- Use exceptions for critical failures (corruption, invariant broken)
- All exceptions should include context (what failed, why)
- Destructors must be noexcept
```

### "Make this class exception-safe"
```
Review the following class for exception safety guarantees:
- Identify which functions should be noexcept
- Implement copy-and-swap idiom for strong exception safety
- Ensure move operations are noexcept
- Add a test that verifies strong exception safety
```

### "Convert exceptions to expected"
```
Convert the following functions from exceptions to std::expected:
- These are expected failures in normal operation
- Provide appropriate error types
- Show both the updated function signatures and call sites
```
