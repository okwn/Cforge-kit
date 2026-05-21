# C++ Architecture Patterns Guide

## Purpose

Guide architectural decisions for C++ projects. Covers project structure, module organization, type design, and dispatch strategies.

---

## Layered Architecture

### Project Types

#### Headers-Only Library

A headers-only library distributes code entirely in header files. No compiled binary distribution needed.

```
Advantages:
- No linking required
- Easy integration (single include)
- Enables aggressive inlining

Disadvantages:
- Increased compile times
- Code bloat if not carefully designed
- Must be header-complete (all implementations in .h)

Suitable for:
- Template libraries (Ranges, Eigen, pybind11)
- Small utilities
- DSL implementations
```

```cpp
// header_only_library.hpp
#ifndef HEADER_ONLY_LIBRARY_HPP
#define HEADER_ONLY_LIBRARY_HPP

namespace mylib {

template<typename T>
T add(T a, T b) { return a + b; }  // Implementation in header

class Calculator {
public:
    template<typename T>
    T calculate(T a, T b) { return a + b; }
};

}  // namespace mylib

#endif
```

#### Compiled Modules Library

A compiled library has separate .cpp implementation files compiled into .a/.so/.dll binaries.

```
Advantages:
- Faster compile times for consumers
- Reduced code duplication (single instantiation)
- ABI stability possible

Disadvantages:
- Requires correct linking
- Harder to debug
- ABI compatibility constraints

Suitable for:
- Large frameworks (Qt, Boost.Component)
- Plugins and extensions
- Performance-critical libraries
```

### Hybrid Approach

```cpp
// mylib/export.h — public API declarations
#pragma once

#if defined(_WIN32) && defined(MYLIB_EXPORTS)
    #define MYLIB_API __declspec(dllexport)
#elif defined(_WIN32)
    #define MYLIB_API __declspec(dllimport)
#else
    #define MYLIB_API
#endif

namespace mylib {
    MYLIB_API void initialize();
    MYLIB_API int compute(int x);
}
```

```cpp
// mylib/impl.cpp — compiled implementation
#include "export.h"
#include <cmath>

namespace mylib {
    void initialize() { /* setup */ }
    int compute(int x) { return x * 2 + 1; }
}
```

---

## Header Organization

### Standard Directory Structure

```
project/
├── include/
│   └── project_name/
│       ├── api.h              # Public API declarations
│       ├── types.h            # Public types and concepts
│       └── detail/            # Private implementation details
│           └── implementation.h
├── src/
│   ├── api.cpp                # Implementation of exported functions
│   └── internal.cpp           # Internal compilation units
├── tests/
│   ├── test_api.cpp
│   └── test_types.cpp
└── CMakeLists.txt
```

### Public vs Private Headers

```cpp
// include/mylib/public_api.h — PUBLIC
#pragma once
#include <string>
#include <memory>

namespace mylib {

// PUBLIC: Part of stable API
class PublicClass {
public:
    explicit PublicClass(const std::string& name);
    ~PublicClass();

    // No copying
    PublicClass(const PublicClass&) = delete;
    PublicClass& operator=(const PublicClass&) = delete;

    // Move allowed
    PublicClass(PublicClass&&) noexcept;
    PublicClass& operator=(PublicClass&&) noexcept;

    void do_work();

private:
    // PUBLIC: Forward declared type (pimpl)
    struct Impl;
    std::unique_ptr<Impl> pimpl_;
};

// PUBLIC: Factory function in API
std::unique_ptr<PublicClass> create_public_class(const std::string& name);

}  // namespace mylib
```

```cpp
// include/mylib/detail/private_impl.h — PRIVATE (not part of public API)
#pragma once

namespace mylib::detail {

// PRIVATE: Implementation detail, may change
class PrivateHelper {
public:
    void assist();
};

}  // namespace mylib::detail
```

---

## Opaque Types and Pimpl Idiom

### When to Use Pimpl

Use the pimpl (pointer to implementation) idiom when:

- ABI stability is required across library versions
- Compile-time decoupling is needed
- Cyclic dependencies exist between classes
- You want to hide implementation details from public headers

```cpp
// widget.h — Public header
#pragma once
#include <memory>
#include <string>
#include <vector>

class Widget {
public:
    Widget();
    ~Widget();

    // Move support (required for unique_ptr)
    Widget(Widget&&) noexcept;
    Widget& operator=(Widget&&) noexcept;

    void set_title(const std::string& title);
    void add_child(std::unique_ptr<Widget> child);

    // API
    void render();
    std::size_t child_count() const;

private:
    // Pimpl — hides all private members
    struct Impl;
    std::unique_ptr<Impl> pimpl_;
};
```

```cpp
// widget.cpp — Implementation file
#include "widget.h"
#include "detail/child_impl.h"    // Private header
#include "detail/platform_gl.h"   // Private platform code
#include <algorithm>

struct Widget::Impl {
    std::string title;
    std::vector<std::unique_ptr<Widget>> children;
    RenderContext* ctx = nullptr;  // Hides platform-specific type

    void render_impl() {
        // Full implementation here
        ctx->draw_text(title);
        for (auto& child : children) {
            child->render();
        }
    }
};

Widget::Widget() : pimpl_(std::make_unique<Impl>()) {}
Widget::~Widget() = default;  // unique_ptr handles destruction
Widget::Widget(Widget&&) noexcept = default;
Widget& Widget::operator=(Widget&&) noexcept = default;

void Widget::set_title(const std::string& title) {
    pimpl_->title = title;
}

void Widget::render() {
    pimpl_->render_impl();
}

std::size_t Widget::child_count() const {
    return pimpl_->children.size();
}
```

### Pimpl with std::unique_ptr vs std::shared_ptr

```cpp
// PREFER unique_ptr unless shared ownership is genuinely needed
struct Widget::Impl {
    // Private implementation
};

std::unique_ptr<Impl> pimpl_;  // Exclusive ownership, no overhead

// Only use shared_ptr if:
// 1. The object genuinely has shared ownership semantics
// 2. You need enable_shared_from_this
// 3. The API requires shared_ptr (e.g., COM interfaces)
std::shared_ptr<Impl> pimpl_shared_;
```

---

## Value Semantics vs Reference Semantics

### Decision Tree

```
                    ┌─────────────────────────────┐
                    │ Is the type cheap to copy?  │
                    │ (POD, small structs, etc.) │
                    └─────────────┬───────────────┘
                                  │
                    ┌─────────────▼───────────────┐
                    │ YES: Use value semantics    │
                    │ Pass by value, store by value│
                    └─────────────────────────────┘

                    ┌─────────────────────────────┐
                    │ NO: Is it expensive to copy │
                    │ but cheap to move?          │
                    └─────────────┬───────────────┘
                                  │
                    ┌─────────────▼───────────────┐
                    │ Pass by const ref          │
                    │ Store by value (moved)     │
                    └─────────────────────────────┘

                    ┌─────────────────────────────┐
                    │ Does caller need to modify  │
                    │ the object?                 │
                    └─────────────┬───────────────┘
                                  │
                    ┌─────────────▼───────────────┐
                    │ YES: Pass by ref (non-const)│
                    │ NO: Pass by const ref       │
                    └─────────────────────────────┘
```

### When to Use Value Semantics

```cpp
// GOOD: Value semantics for cheap-to-copy types
void process_point(Point p);  // Point is 8-16 bytes, copy is cheap

std::vector<Point> points = generate_points();
for (const auto& p : points) {  // const ref for iteration (no copy)
    process_point(p);  // Copy on pass (Point is small)
}

// GOOD: Store by value when ownership transfer is clear
class Container {
    std::vector<std::string> items_;  // Value — owns the strings
public:
    void add(std::string item) { items_.push_back(std::move(item)); }
    std::string get(std::size_t i) const { return items_[i]; }  // Copy returned
};
```

### When to Use Reference Semantics

```cpp
// GOOD: Const ref for expensive-to-copy parameters
void process_large_buffer(const LargeBuffer& buf);  // No copy

// GOOD: Non-const ref for output parameters
void parse_config(Config& cfg);  // Modifies cfg

// GOOD: Shared ownership via shared_ptr
class Parent {
    std::shared_ptr<Child> child_;  // Shared ownership
};
```

### Anti-Patterns

```cpp
// BAD: Unnecessary const ref for primitive types
void bad_function(const int& x);  // Overly cautious, int is always cheap to copy

// BAD: Returning const value (forces copy on move in some cases)
const Vector3 get_position();  // Return by value instead
Vector3 get_position();  // Better

// BAD: Taking pointer when ref is more appropriate
void process_data(Data* data);  // Ambiguous: does function own it? NULL allowed?
void process_data(Data& data);  // Clearer: NULL not allowed
```

---

## CRTP vs Virtual Dispatch vs Tag Dispatch

### Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│                DISPATCH STRATEGY DECISION                    │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  Does behavior vary per TYPE at COMPILE TIME?               │
│  │                                                          │
│  ├─ YES ───────────────────┬───────────────────────────┐   │
│  │                         │                           │   │
│  │  Is the relationship    │  NO ──► Use TEMPLATE      │   │
│  │  fixed at compile time? │       (static polymorphism)│   │
│  │                         │                           │   │
│  │  ├─ YES ──► Use CRTP    │                           │   │
│  │  │      (curiously      │                           │   │
│  │  │       recurring      │                           │   │
│  │  │       template       │                           │   │
│  │  │       pattern)       │                           │   │
│  │  │                      │                           │   │
│  │  NO ──► Use TAG         │                           │   │
│  │        DISPATCH         │                           │   │
│  │        (overload        │                           │   │
│  │         resolution)      │                           │   │
│  │                          │                           │   │
│  NO ────────────────────────┼───────────────────────────┘   │
│                             │                               │
│  Does behavior vary per TYPE at RUN TIME?                   │
│  │                                                          │
│  │  YES ──► Use VIRTUAL DISPATCH (interface + inheritance)  │
│  │          (interface-based polymorphism)                  │
│  │                                                          │
│  │  NO ──► Use SIMPLE FUNCTION (no dispatch needed)         │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### CRTP — Static Polymorphism

Use CRTP when the base class behavior can be determined at compile time and you want zero runtime overhead.

```cpp
// CRTP example: Static polymorphism
template<typename Derived>
class Base {
public:
    void interface() {
        // Call derived implementation
        static_cast<Derived*>(this)->implementation();
    }
};

class Derived : public Base<Derived> {
public:
    void implementation() {
        std::cout << "Derived implementation\n";
    }
};

// Usage: No virtual function overhead
Derived d;
d.interface();  // Direct call to Derived::implementation
```

### CRTP for Policy-Based Design

```cpp
// CRTP for policy injection
template<typename Implementation>
class Serializer {
public:
    std::string serialize() const {
        return static_cast<const Implementation*>(this)->serialize_impl();
    }
};

template<typename T>
class JsonSerializer : public Serializer<JsonSerializer<T>> {
    const T& value_;
public:
    explicit JsonSerializer(const T& v) : value_(v) {}
    std::string serialize_impl() const { return "JSON:" + std::to_string(value_); }
};

template<typename T>
class XmlSerializer : public Serializer<XmlSerializer<T>> {
    const T& value_;
public:
    explicit XmlSerializer(const T& v) : value_(v) {}
    std::string serialize_impl() const { return "<value>" + std::to_string(value_) + "</value>"; }
};
```

### Virtual Dispatch — Runtime Polymorphism

Use virtual dispatch when the type is determined at runtime and you need runtime flexibility.

```cpp
// Virtual dispatch example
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

class Rectangle : public Shape {
    double width_, height_;
public:
    Rectangle(double w, double h) : width_(w), height_(h) {}
    double area() const override { return width_ * height_; }
    void draw() const override { /* ... */ }
};

// Runtime decision
std::unique_ptr<Shape> shape = std::make_unique<Circle>(1.0);
double a = shape->area();  // Virtual call
```

### Tag Dispatch — Compile-Time Overload Resolution

Use tag dispatch when different implementations are needed based on compile-time properties.

```cpp
// Tag dispatch example
#include <type_traits>

// Tags
struct IovecIterator {};
struct LegacyIterator {};

// Implementation 1: for contiguous iterator
template<typename Iterator>
constexpr auto distance_helper(IovecIterator, Iterator first, Iterator last, std::true_type)
    -> std::ptrdiff_t {
    return last - first;  // O(1) for random access
}

// Implementation 2: for non-contiguous iterator
template<typename Iterator>
constexpr auto distance_helper(LegacyIterator, Iterator first, Iterator last, std::false_type)
    -> std::ptrdiff_t {
    std::ptrdiff_t n = 0;
    while (first != last) { ++first; ++n; }
    return n;  // O(n) iteration
}

// Public API: Tag dispatch based on iterator category
template<typename Iterator>
std::ptrdiff_t distance(Iterator first, Iterator last) {
    using is_random_access = std::is_base_of<
        std::random_access_iterator_tag,
        typename std::iterator_traits<Iterator>::iterator_category
    >;
    return distance_helper(IovecIterator{}, first, last, is_random_access{});
}
```

---

## Architecture Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              ARCHITECTURE DECISION CHECKLIST                │
├─────────────────────────────────────────────────────────────┤
│ □ Project structure: Header-only vs compiled modules        │
│ □ Public headers: in include/project_name/                 │
│ □ Private headers: in include/project_name/detail/         │
│ □ Pimpl used: for ABI stability or compile-time decoupling │
│ □ Value semantics: Used for cheap-to-copy types           │
│ □ Const ref: Used for expensive-to-copy read parameters    │
│ □ Dispatch strategy: CRTP for static, virtual for runtime │
│ □ Tag dispatch: Used for compile-time overload resolution  │
│ □ No cyclic dependencies: Use forward declarations        │
│ □ Opaque types: Implementation hidden via pimpl           │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Design a plugin architecture"
```
Design a plugin architecture using virtual dispatch (abstract base
class / interface). Include:
- PluginBase abstract class with virtual methods
- Concrete plugin example
- Plugin registry using shared_ptr
- Lifetime management with unique_ptr
```

### "Convert to Pimpl"
```
Convert class LargeWidget to use the pimpl idiom:
- Move all private members to Impl struct
- Use unique_ptr for forward declaration
- Ensure move semantics work correctly
- Provide .cpp file with implementation
```

### "Choose dispatch strategy"
```
For a math library with type-specific optimizations:
- Determine whether to use CRTP (for static type-based dispatch),
  tag dispatch (for property-based dispatch), or virtual dispatch
  (for runtime polymorphism).
- Recommend based on compilation time, runtime performance,
  and code organization tradeoffs.
```
