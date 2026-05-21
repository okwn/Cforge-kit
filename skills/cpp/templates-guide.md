# Templates and Concepts Guide

## Purpose

Guide template usage, constraints, and metaprogramming decisions in C++. Covers when to use templates vs virtual dispatch, concepts as constraints, and SFINAE patterns.

---

## Template vs Virtual Dispatch Decision

### Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│              TEMPLATE vs VIRTUAL DECISION                   │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  Is the type determined at COMPILE TIME?                   │
│  │                                                          │
│  ├─ YES ──► Can use TEMPLATE                                │
│  │          (behavior varies by type, known at compile)   │
│  │                                                          │
│  │   Template advantages:                                  │
│  │   - Zero runtime overhead (no vtable)                  │
│  │   - Full inlining possible                              │
│  │   - Works with types without virtual functions          │
│  │   - Compile-time validation                             │
│  │                                                          │
│  │   Template disadvantages:                               │
│  │   - Code bloat (separate instantiation per type)        │
│  │   - Longer compile times                                │
│  │   - Harder error messages                               │
│  │                                                          │
│  └─ NO ──► Must use VIRTUAL DISPATCH                        │
│             (behavior determined at runtime)               │
│                                                             │
│  Decision factors:                                          │
│  - Known at compile time? → Template                       │
│  - Runtime polymorphism needed? → Virtual                  │
│  - Must support heterogeneous collections? → Virtual      │
│  - Value types with no inheritance? → Template             │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### Template Example

```cpp
// Template for compile-time polymorphism
template<typename T>
T max_value(const T a, const T b) {
    return a > b ? a : b;
}

// Works with any comparable type
int i = max_value(1, 2);
double d = max_value(3.14, 2.71);
std::string s = max_value(std::string("apple"), std::string("banana"));

// Also works with user-defined types
struct Point { int x, y; };
bool operator>(const Point& a, const Point& b) {
    return a.x > b.x || (a.x == b.x && a.y > b.y);
}
```

### Virtual Dispatch Example

```cpp
// Virtual for runtime polymorphism
class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0;
    virtual void draw() const = 0;
};

class Circle : public Shape {
    double radius_;
public:
    explicit Circle(double r) : radius_(r) {}
    double area() const override { return 3.14159 * radius_ * radius_; }
    void draw() const override { /* ... */ }
};

class Square : public Shape {
    double side_;
public:
    explicit Square(double s) : side_(s) {}
    double area() const override { return side_ * side_; }
    void draw() const override { /* ... */ }
};

// Heterogeneous collection — runtime decision
std::vector<std::unique_ptr<Shape>> shapes;
shapes.push_back(std::make_unique<Circle>(1.0));
shapes.push_back(std::make_unique<Square>(2.0));

for (const auto& shape : shapes) {
    shape->draw();  // Virtual call — resolved at runtime
}
```

---

## Concepts as Constraints

### C++20 Concepts

Concepts constrain template parameters with semantic requirements.

```cpp
#include <concepts>
#include <iterator>

// Simple concept
template<typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

// Concept with requires clause
template<typename T>
concept Iterable = requires(T& t) {
    std::begin(t);
    std::end(t);
};

// Concept with multiple requirements
template<typename T>
concept ComparableContainer = 
    Iterable<T> && requires(T& a, T& b) {
        { a == b } -> std::convertible_to<bool>;
        { a < b } -> std::convertible_to<bool>;
    };

// Using concepts
template<Numeric T>
T add(T a, T b) { return a + b; }

template<ComparableContainer C>
void sort_container(C& c) {
    std::sort(std::begin(c), std::end(c));
}
```

### requires Clauses

```cpp
// requires clause on template parameters
template<typename T>
    requires std::integral<T>
T bit_count(T value) {
    int count = 0;
    while (value) {
        count += value & 1;
        value >>= 1;
    }
    return count;
}

// Multiple constraints with requires
template<typename T>
    requires std::integral<T> || std::floating_point<T>
T square(T x) { return x * x; }

// Constrained auto (C++20)
std::integral auto gcd(std::integral auto a, std::integral auto b) {
    while (b != 0) {
        auto t = b;
        b = a % b;
        a = t;
    }
    return a;
}
```

### requires Expression

```cpp
// Check what operations a type supports
template<typename T>
concept Hashable = requires(T a) {
    { std::hash<T>{}(a) } -> std::convertible_to<std::size_t>;
};

// Complex requires
template<typename T>
concept EmplaceConstructible = requires(T* ptr) {
    new (ptr) T;           // Can default construct
    new (ptr) T(std::declval<T>());  // Can copy construct
};

// Usage
template<Hashable T>
class unordered_container { /* ... */ };
```

### Concepts Library (Standard)

```cpp
// C++20 standard concepts
std::integral<T>
std::floating_point<T>
std::default_initializable<T>
std::move_constructible<T>
std::copy_constructible<T>
std::move_assignable<T>
std::copy_assignable<T>
std::swappable<T>
std::destructible<T>
std::same_as<T, U>
std::derived_from<T, U>
std::convertible_to<T, U>
std::invocable<F, Args...>
std::regular<T>  // copyable, default constructible, equality comparable
```

---

## SFINAE vs Concepts

### When to Use Concepts (C++20+)

Use concepts when:
- Codebase uses C++20 or later
- Multiple related constraints are needed
- Better error messages are desired

```cpp
// PREFERRED in C++20: Concepts with requires
template<typename T>
    requires std::integral<T>
T half(T value) { return value / 2; }
```

### SFINAE Pattern (Pre-C++20)

SFINAE (Substitution Failure Is Not An Error) uses template substitution failure to disable templates.

```cpp
// SFINAE via return type
template<typename T>
auto length(T& container)
    -> decltype(container.size(), std::size_t{})  // SFINAE: fails if no .size()
{
    return container.size();
}

// SFINAE via enable_if
template<typename T>
std::enable_if_t<std::is_integral_v<T>, T>
double_to_int(T value) {  // Only enabled for integral types
    return static_cast<double>(value);
}

// Multiple SFINAE conditions
template<typename T>
std::enable_if_t<
    std::is_integral_v<T> && !std::is_bool_v<T>,
    T
>
process(T val) { /* ... */ }
```

### Concepts vs SFINAE Comparison

```cpp
// SFINAE approach (C++17 compatible)
template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
T increment(T val) { return val + 1; }

// C++20 concepts approach
template<std::integral T>
T increment(T val) { return val + 1; }

// Error message comparison:
// SFINAE: "no matching function for call to 'increment(std::string)'"
// Concepts: "cannot call 'increment' — T must be std::integral"
//          (more descriptive, points to the constraint)
```

### Hybrid: Concepts with Fallback

```cpp
// Version gate for concept usage
#if __cplusplus >= 202002L
template<std::integral T>
T safe_increment(T val) { return val + 1; }
#else
template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
T safe_increment(T val) { return val + 1; }
#endif
```

---

## Template Metaprogramming Limits

### Keep Templates Readable

```
RULE: Template metaprogramming should not become an end in itself.
If the TMP is too complex to maintain, consider alternatives:
1. Runtime polymorphism
2. Code generation
3. Simpler algorithm
4. external DSL
```

### Simple Type Traits

```cpp
// GOOD: Simple type transformation
template<typename T>
struct remove_const { using type = T; };

template<typename T>
struct remove_const<const T> { using type = T; };

template<typename T>
using remove_const_t = typename remove_const<T>::type;

// GOOD: Conditional type
template<bool B, typename T, typename F>
struct conditional { using type = T; };

template<typename T, typename F>
struct conditional<false, T, F> { using type = F; };

template<bool B, typename T, typename F>
using conditional_t = typename conditional<B, T, F>::type;

// Usage
using int_or_double = conditional_t<sizeof(void*) == 8, int, double>;
```

### Avoid Complex TMP

```cpp
// BAD: Unreadable template recursion depth
template<int N, typename T>
struct repeat_n {
    using type = typename repeat_n<N-1, T>::type;
};
// ... 50+ lines of template recursion ...

// BETTER: constexpr function
template<std::size_t N>
constexpr auto repeat_n(std::size_t count) {
    std::array<T, N> result;
    // ... clear implementation
    return result;
}
```

---

## Template Error Readability

### Static Assert Messages

```cpp
// GOOD: Descriptive static_assert with context
template<typename T>
class NumericContainer {
    static_assert(
        std::is_arithmetic_v<T> || std::is_enum_v<T>,
        "NumericContainer requires arithmetic or enum type"
    );
};

// Even better: constraint description
template<typename T>
concept Numeric = std::is_arithmetic_v<T> || std::is_enum_v<T>;

template<Numeric T>
class NumericContainer { /* ... */ };
// Now error: "NumericContainer requires Numeric type"
```

### Requires Clause Messages

```cpp
// Custom constraint with good error message
template<typename T>
concept SizedContainer = requires(T& c) {
    std::size(c);           // Must have std::size()
    std::begin(c);          // Must have std::begin()
    requires std::is_arithmetic_v<std::ranges::range_value_t<T>>;
    //   ^^^^^^^^^^^^^^^^^ helps clarify what's expected
};

template<SizedContainer T>
void sum_container(const T& c) { /* ... */ }
// Error when T doesn't satisfy: explains which requirements failed
```

### Show Constraints in Error Output

```cpp
// Template with documented constraints
/**
 * Computes the sum of a container.
 * Constraints:
 *   - T must be a container with begin/end iterators
 *   - T's value type must support operator+
 *   - T's value type must be default-constructible to 0
 */
template<typename T>
    requires std::ranges::range<T>
auto sum(const T& range) {
    using ValueType = std::ranges::range_value_t<T>;
    ValueType total{};
    for (const auto& elem : range) {
        total += elem;
    }
    return total;
}
```

---

## Template Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              TEMPLATE DECISION CHECKLIST                     │
├─────────────────────────────────────────────────────────────┤
│ Template vs Virtual:                                         │
│ □ Type determined at compile time? → Template                │
│ □ Runtime polymorphism needed? → Virtual                     │
│ □ Heterogeneous collections? → Virtual                       │
│ □ Value types without inheritance? → Template                │
│                                                             │
│ Concepts (C++20):                                           │
│ □ Used for semantic constraints (Numeric, Iterable, etc.)  │
│ □ requires clauses for complex constraints                 │
│ □ Standard concepts used when available                    │
│ □ Custom concepts defined for domain types                 │
│                                                             │
│ SFINAE (Pre-C++20 fallback):                                │
│ □ enable_if used instead of requires when needed           │
│ □ decltype used for return type SFINAE                     │
│ □ clear substitution failure explanation                   │
│                                                             │
│ Error Readability:                                          │
│ □ static_assert with descriptive message                   │
│ □ requires clauses explain constraint                       │
│ □ Documentation on constraints                              │
│                                                             │
│ TMP Complexity:                                             │
│ □ Simple traits preferred over complex recursion          │
│ □ constexpr functions over type traits when possible       │
│ □ Clear separation between type-level and value-level      │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Add constraints to my templates"
```
Add C++20 concepts to constrain the template parameters:
- Define appropriate semantic concepts (Numeric, Comparable, etc.)
- Use requires clauses for complex constraints
- Add static_assert with descriptive messages
- Provide fallbacks for C++17 using SFINAE enable_if
```

### "Design a concept for my library"
```
Design concepts for a geometry library:
- Shape concept (requires area(), draw())
- Polygon concept (requires vertices(), perimeter())
- Show both the concept definitions and usage examples
```

### "Convert SFINAE to concepts"
```
Convert the following SFINAE-based template constraints to C++20
concepts while maintaining C++17 compatibility via version gates:
- Show the C++20 concept version
- Show the C++17 fallback
```
