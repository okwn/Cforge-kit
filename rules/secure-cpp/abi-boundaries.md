# C++ ABI Stability Rules

Rules and patterns for maintaining stable Application Binary Interfaces.

## Core Principle

**Once a library is released with a stable ABI, changes must maintain binary compatibility or use version gating.**

## Good Patterns

### 1. Opaque Types for ABI Stability

```cpp
// GOOD: Opaque handle
// mylib.h
#ifdef MYLIB_EXPORTS
#define MYLIB_API __declspec(dllexport)
#else
#define MYLIB_API __declspec(dllimport)
#endif

// Forward declaration - binary layout not exposed
struct MyLib_Impl;

class MYLIB_API MyLib {
public:
    MyLib();
    ~MyLib();

    // No copying - handle semantics
    MyLib(const MyLib&) = delete;
    MyLib& operator=(const MyLib&) = delete;

    // Move semantics
    MyLib(MyLib&& other) noexcept;
    MyLib& operator=(MyLib&& other) noexcept;

    void operation();
    int query() const;

private:
    std::unique_ptr<MyLib_Impl> impl_;  // Opaque implementation
};

// mylib.cpp
struct MyLib_Impl {
    int internal_state;
    // Implementation details not exposed in header
};
```

### 2. Virtual Destructors in Base Classes

```cpp
// GOOD: Virtual destructor for polymorphic deletion
class MYLIB_API IWidget {
public:
    virtual ~IWidget() = default;  // CRITICAL for ABI
    virtual void render() = 0;
    virtual int getValue() const = 0;
};

// GOOD: Override in derived
class MYLIB_API ConcreteWidget : public IWidget {
public:
    ~ConcreteWidget() override = default;
    void render() override;
    int getValue() const override;
};
```

### 3. Stable Enums

```cpp
// GOOD: enum class with underlying type
enum class MYLIB_API ErrorCode : uint8_t {
    Success = 0,
    InvalidInput = 1,
    NotFound = 2,
    InternalError = 255
};
```

### 4. Constexpr for Compile-Time API

```cpp
// GOOD: Constexpr for stable API
class MYLIB_API Constants {
public:
    static constexpr size_t MAX_BUFFER_SIZE = 4096;
    static constexpr uint32_t VERSION = 1 << 16 | 0 << 8 | 1;  // 1.0.1
};
```

### 5. Pimpl Idiom

```cpp
// GOOD: Pimpl for stable ABI
// widget.h
class Widget {
public:
    Widget();
    ~Widget();

    void setSize(int w, int h);
    int getWidth() const;
    int getHeight() const;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl_;  // Opaque pointer
};

// widget.cpp
class Widget::Impl {
public:
    int width_ = 0;
    int height_ = 0;
};

Widget::Widget() : pImpl_(std::make_unique<Impl>()) {}
Widget::~Widget() = default;  // Must be defined here for unique_ptr<Impl>

void Widget::setSize(int w, int h) {
    pImpl_->width_ = w;
    pImpl_->height_ = h;
}
```

## Bad Patterns

### 1. Missing Virtual Destructor

```cpp
// BAD: No virtual destructor
class Base {
public:
    virtual void operation() = 0;
};

class Derived : public Base {
    ~Derived() { /* cleanup */ }
};

// delete through base pointer - undefined behavior!
Base* ptr = new Derived();
delete ptr;  // Base destructor called, not Derived!
```

### 2. Exposing Implementation Details

```cpp
// BAD: Exposes internal structure
struct MYLIB_API BadWidget {
    int width;      // Exposed in ABI!
    int height;
    InternalImpl* impl;  // Exposed!
};

// GOOD: Hide implementation
class MYLIB_API GoodWidget {
private:
    std::unique_ptr<InternalImpl> impl_;  // Opaque
};
```

### 3. Non-Versioned APIs

```cpp
// BAD: No versioning
class Widget {
public:
    void method();  // What if we need to change this?
};
```

### 4. Exception Specifications in Headers

```cpp
// BAD: Exception specifications limit future changes
class Widget {
public:
    virtual void operation() throw(std::bad_alloc);  // Limits future changes
};
```

## Versioning Strategy

### Header Guards with Version

```cpp
// widget.h
#define WIDGET_VERSION 2

#if WIDGET_VERSION >= 2
    #define WIDGET_API __declspec(dllexport)
#else
    #define WIDGET_API __declspec(dllimport)
#endif
```

### Compatibility Macros

```cpp
// Compatibility layer
#if !defined(WIDGET_VERSION) || WIDGET_VERSION < 2
// Provide old API compatibility
inline void LegacyMethod() {
    // Call new method
}
#endif
```

## Export Annotations

### Windows

```cpp
#ifdef _WIN32
    #ifdef MYLIB_EXPORTS
        #define MYLIB_API __declspec(dllexport)
    #else
        #define MYLIB_API __declspec(dllimport)
    #endif
#else
    #define MYLIB_API __attribute__((visibility("default")))
#endif
```

### Linux

```cpp
#define MYLIB_API __attribute__((visibility("default")))
```

## Static Analysis

### Clang-Tidy

```bash
clang-tidy -checks='cppcoreguidelines-special-member-functions,google-explicit-constructor' src/*.cpp
```

### ABI Compliance Checker

```bash
# Use abi-compliance-checker for library updates
abi-compliance-checker -lib mylib -old mylib_v1.so -new mylib_v2.so
```

## Best Practices

1. **Minimize exported symbols** - Only export what's needed
2. **Use Pimpl idiom** - Hide implementation details
3. **Virtual destructor on polymorphic types** - Critical
4. **Stable enums** - Use enum class with explicit type
5. **Avoid inline functions in headers** - Changes require recompilation
6. **Version your API** - Use version macros

## Audit Checklist

- [ ] All exported classes have virtual destructors
- [ ] Implementation details hidden via Pimpl
- [ ] No inline functions in public headers
- [ ] API versioning strategy documented
- [ ] Symbol visibility controlled
- [ ] ABI compliance checker passes between versions