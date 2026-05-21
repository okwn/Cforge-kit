# Modern C++ Features Guide

## Purpose

Guide agent decisions on when and how to use modern C++ features (C++17 and later). Ensures consistent, safe, and portable use of C++ language features.

---

## if constexpr

### When to Use

Use `if constexpr` for compile-time branch elimination in templates. This avoids template instantiation of unreachable branches.

```cpp
// GOOD: if constexpr eliminates unreachable branch
template<typename T>
auto process(T val) {
    if constexpr (std::is_integral_v<T>) {
        return val * 2;
    } else if constexpr (std::is_floating_point_v<T>) {
        return val * 2.0;
    } else {
        static_assert(sizeof(T) == 0, "Unsupported type");
        return {};
    }
}
```

### Anti-Patterns

```cpp
// BAD: Regular if with dependent condition causes hard error
template<typename T>
auto bad_process(T val) {
    if (std::is_integral_v<T>) {  // Both branches instantiated regardless
        return val * 2;
    }
    // This will cause a compile error when T is not integral
    // because the else branch is still instantiated
}
```

### Rules

- Use `if constexpr` when the condition depends on template parameters
- The else branch is discarded at compile time, not checked
- Works in C++17 and later

---

## std::variant

### When to Use

Use `std::variant` for type-safe unions when one of a fixed set of types may hold a value.

```cpp
// GOOD: Type-safe heterogeneous value
#include <variant>
#include <string>

using JsonValue = std::variant<std::nullptr_t, bool, int, double, std::string>;

std::variant<int, std::string> result = 42;
if (std::holds_alternative<int>(result)) {
    int val = std::get<int>(result);
    // process int
} else if (auto* str = std::get_if<std::string>(&result)) {
    // process string
}
```

### std::visit Pattern

```cpp
// Visitor pattern for variant
struct PrintVisitor {
    void operator()(int i) const { std::cout << "int: " << i; }
    void operator()(const std::string& s) const { std::cout << "string: " << s; }
};

std::variant<int, std::string> val = "hello";
std::visit(PrintVisitor{}, val);
```

### Anti-Patterns

```cpp
// BAD: No fallback for unexpected type
std::variant<int, double> num = 3.14;
double d = std::get<double>(num);  // Throws std::bad_variant_access if wrong type

// GOOD: Use std::get_if for safe access
if (auto* d = std::get_if<double>(&num)) {
    // Safe access
}
```

### Version Gate for std::variant

```cpp
#if __cplusplus >= 201702L
#include <variant>
#else
#include <boost/variant.hpp>
namespace std { using boost::variant; }
#endif
```

---

## std::optional

### When to Use

Use `std::optional` for values that may or may not be present. Prefer over sentinel values (-1, nullptr, empty string).

```cpp
// GOOD: Clear optional semantics
#include <optional>

std::optional<int> find_user_id(const std::string& name) {
    if (name == "admin") return 1;
    return std::nullopt;  // Explicit absence
}

auto id = find_user_id("admin");
if (id) {
    std::cout << "Found: " << *id << "\n";
}
// No sentinel checking needed
```

### Value Extraction Methods

```cpp
std::optional<int> opt = 42;

// Method 1: Check then dereference
if (opt) { use(*opt); }

// Method 2: value_or fallback
int val = opt.value_or(0);  // Returns 42 or 0 if empty

// Method 3: Chained operations
opt.map([](int x) { return x * 2; });  // Returns optional of result
opt.and_then([](int x) { return optional_from_x(x); });  // FlatMap pattern
```

### std::optional and Functions

```cpp
// GOOD: Optional parameters
void configure(std::optional<int> port = std::nullopt, 
               std::optional<std::string> host = std::nullopt);

// GOOD: Return type for optional results
std::optional<Config> load_config(const Path& path);

// BAD: Do not use for optional reference (use pointer instead)
std::optional<std::string&> ref_opt;  // ILLEGAL — optional does not support references
```

---

## std::string_view

### When to Use

Use `std::string_view` for non-owning string parameters when the function does not need to modify or store the string.

```cpp
// GOOD: string_view for read-only string parameters
#include <string_view>

size_t count_characters(std::string_view str, char c) {
    return std::count(str.begin(), str.end(), c);
}

void process_name(std::string_view name) {
    // Fast — no string copying
    std::cout << "Processing: " << name << "\n";
}
```

### Anti-Patterns — Dangling string_view

```cpp
// BAD: Dangling string_view from temporary
std::string_view bad() {
    std::string local = "hello";
    return local;  // Dangling — local is destroyed
}

// BAD: String literal from char* without length
const char* get_name();
std::string_view sv = get_name();  // No length info — must be null-terminated

// GOOD: Explicit literal with length
std::string_view sv("hello", 5);  // Safe — length known
```

### string_view Lifetime Rules

```
RULE: A string_view does not own its data. The underlying data
      must outlive the string_view.

Practical implication: Do not return string_view from functions
that create local strings. Do not store string_view from
 temporaries without extending lifetime.
```

### Version Gate for string_view

```cpp
#if __cplusplus >= 201703L
#include <string_view>
#else
#include <boost/utility/string_view.hpp>
namespace std { using boost::string_view; }
#endif
```

---

## std::span

### When to Use

Use `std::span` for passing arrays/buffers when the function should not own the data.

```cpp
// GOOD: span for buffer parameters
#include <span>
#include <numeric>

double sum(std::span<const double> values) {
    return std::accumulate(values.begin(), values.end(), 0.0);
}

void process_buffer(std::span<const std::byte> data);

// Usage
std::array<double, 5> arr = {1.0, 2.0, 3.0, 4.0, 5.0};
double s = sum(arr);  // Implicit conversion to span
std::vector<double> vec = {1.0, 2.0, 3.0};
double s2 = sum(vec);
```

### span vs Pointer+Size

```cpp
// PREFER span over pointer+size pairs
// BAD: Two parameters, easy to mismatch
double sum_raw(const double* data, size_t count);

// GOOD: Single object, cannot mismatch
double sum_good(std::span<const double> data);
```

### span Static vs Dynamic Extent

```cpp
// Dynamic extent (like pointer+size)
std::span<double> dynamic_span(vector.data(), vector.size());

// Static extent (known at compile time)
std::span<double, 4> static_span = array;  // Fixed size of 4
```

### Version Gate for span

```cpp
#if __cplusplus >= 202002L
#include <span>
#else
// span requires C++20 — no boost equivalent
// Provide manual implementation or require C++20
#error "std::span requires C++20"
#endif
```

---

## std::array and std::byte

### std::array — Fixed-Size Container

```cpp
// GOOD: Fixed-size array with size known at compile time
std::array<int, 4> id = {1, 2, 3, 4};
std::array<std::string, 2> names = {"alpha", "beta"};

// array is stack-allocated, no heap allocation
// Can be used in constexpr contexts
constexpr std::array<int, 3> fibonacci = {0, 1, 2};
```

### std::byte — Type-Safe Byte Representation

```cpp
// GOOD: std::byte for raw memory access
#include <cstddef>

std::byte buffer[256];

// Reading
std::byte data = buffer[0];

// Writing
buffer[0] = std::byte{0xFF};

// Converting to unsigned char (required for arithmetic)
auto val = std::to_integer<unsigned char>(buffer[0]);

// PREFER std::byte over char/unsigned char for byte buffers
// No accidental arithmetic or string operations
```

---

## Version Gate Pattern

### When to Use Version Gates

Use version gates when code must compile with multiple C++ standard versions.

```cpp
// COMPLETE VERSION GATE PATTERN
#if __cplusplus >= 202302L
    // C++23 features
    #include <print>
    constexpr auto print = std::print;
#elif __cplusplus >= 202002L
    // C++20 features
    #include <format>
    constexpr auto print = [](auto&&... args) {
        std::cout << std::format(std::forward<decltype(args)>(args)...);
    };
#else
    // C++17 fallback
    #include <fmt/format.h>
    constexpr auto print = [](auto&&... args) {
        std::cout << fmt::format(std::forward<decltype(args)>(args)...);
    };
#endif
```

### Feature Test Macros Reference

```cpp
// Compile-time standard detection
#if __cplusplus >= 201703L  // C++17
#if __cplusplus >= 202002L  // C++20
#if __cplusplus >= 202302L  // C++23

// Library feature test macros
__cpp_lib_variant           >= 202102L  // std::variant
__cpp_lib_optional           >= 202106L  // std::optional
__cpp_lib_string_view        >= 201803L  // std::string_view
__cpp_lib_span               >= 202002L  // std::span
__cpp_lib_format             >= 202207L  // std::format
__cpp_lib_ranges             >= 201911L  // std::ranges
__cpp_lib_concepts           >= 202002L  // std::concepts
__cpp_lib_expected           >= 202202L  // std::expected
```

---

## Deprecated Legacy Patterns

### Patterns Removed in C++17

```cpp
// ❌ REMOVED: auto_ptr — use unique_ptr
std::auto_ptr<int> ap(new int(1));  // COMPILE ERROR in C++17
std::unique_ptr<int> up(new int(1));  // Correct

// ❌ REMOVED: std::rand() — prefer std::random_device + engines
std::srand(std::time(nullptr));  // Old way
std::random_device rd;
std::mt19937 gen(rd());

// ❌ DEPRECATED: std::uncaught_exceptions() → std::uncaught_exceptions()
std::uncaught_exceptions();  // Deprecated in C++17, removed in C++26
```

### Patterns Deprecated in C++20

```cpp
// DEPRECATED in C++20, scheduled for removal
std::iterator<std::output_iterator_tag, void, void, void, void>  // Legacy iterator
// Use std::iterator_traits or transparent functors

// DEPRECATED: std::char_traits<char> for char16_t/char32_t
// Use std::char_traits<char16_t> directly
```

---

## Decision Checklist

```
┌─────────────────────────────────────────────────────────────┐
│             MODERN C++ FEATURE CHECKLIST                     │
├─────────────────────────────────────────────────────────────┤
│ □ if constexpr: Used for dependent template conditions      │
│ □ std::variant: Used for type-safe unions, not raw unions  │
│ □ std::optional: Used for nullable values, not pointers    │
│ □ std::string_view: Used for non-owning read parameters    │
│ □ string_view: Lifetime of data verified (no dangling)     │
│ □ std::span: Used for buffer parameters, not pointer+size  │
│ □ std::array: Used for fixed-size arrays instead of C arr  │
│ □ std::byte: Used for byte buffers instead of char types    │
│ □ Version gates: Feature macros checked before use         │
│ □ Deprecated patterns: auto_ptr, register checked           │
│ □ Legacy patterns: Replaced with modern alternatives       │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Add string_view to my API"
```
Update all read-only string parameters in my library from
std::string to std::string_view. Ensure callers understand
lifetime requirements by documenting them.
```

### "Use std::optional for error handling"
```
Replace sentinel-value returns (like -1 or empty string) with
std::optional<T>. Show both the updated function signatures
and the call sites demonstrating usage patterns.
```

### "Gate C++20 features"
```
Add version gates for std::format (C++23) and std::span (C++20).
Provide C++17 fallbacks using fmtlib for format and
manual implementations for span.
```
