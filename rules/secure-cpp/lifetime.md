# C++ Lifetime Safety Rules

Rules and patterns for ensuring safe object lifetimes in C++.

## Core Principle

**Every object must be destroyed exactly once, and no references to it may exist after destruction.**

## Good Patterns

### 1. RAII Resource Management

```cpp
// GOOD: RAII - resource acquired in constructor
class FileHandle {
    std::FILE* file_;
public:
    explicit FileHandle(const char* path, const char* mode) {
        file_ = std::fopen(path, mode);
        if (!file_) throw std::runtime_error("Failed to open file");
    }

    ~FileHandle() {
        if (file_) std::fclose(file_);
    }

    // Non-copyable, movable
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;
    FileHandle(FileHandle&& other) noexcept : file_(other.file_) {
        other.file_ = nullptr;
    }
    FileHandle& operator=(FileHandle&& other) noexcept {
        if (this != &other) {
            if (file_) std::fclose(file_);
            file_ = other.file_;
            other.file_ = nullptr;
        }
        return *this;
    }

    std::FILE* get() const { return file_; }
    explicit operator bool() const { return file_ != nullptr; }
};
```

### 2. Smart Pointers for Heap Allocation

```cpp
// GOOD: unique_ptr for single ownership
class Widget {
    std::unique_ptr<Impl> impl_;
public:
    Widget() : impl_(std::make_unique<Impl>()) {}

    // No raw new/delete - use make_unique/make_shared
    static std::unique_ptr<Widget> create() {
        return std::make_unique<Widget>();
    }
};

// GOOD: shared_ptr for shared ownership
class Cache {
    std::shared_ptr<Data> data_;
public:
    void setData(std::shared_ptr<Data> data) {
        data_ = std::move(data);
    }
    std::shared_ptr<const Data> getData() const {
        return data_;
    }
};
```

### 3. Passing References Safely

```cpp
// GOOD: Pass by reference for non-owning
void processData(const Widget& w);    // Read-only access
void modifyWidget(Widget& w);        // Modification

// GOOD: Return by reference for non-owning
class Container {
    std::vector<int> data_;
public:
    const int& getItem(size_t index) const {
        return data_.at(index);  // Bounds-checked
    }
    int& getItem(size_t index) {
        return data_.at(index);
    }
};

// GOOD: Use span for array access
void processSpan(std::span<const int> data) {
    for (int item : data) {
        // Safe access, no pointer arithmetic
    }
}
```

### 4. Container Safety

```cpp
// GOOD: Bounds-checked access
class SafeBuffer {
    std::vector<uint8_t> data_;
public:
    void setByte(size_t index, uint8_t value) {
        if (index >= data_.size()) {
            throw std::out_of_range("Index out of range");
        }
        data_[index] = value;
    }

    std::optional<uint8_t> getByte(size_t index) const {
        if (index >= data_.size()) {
            return std::nullopt;
        }
        return data_[index];
    }
};
```

## Bad Patterns

### 1. Use-After-Free

```cpp
// BAD: Dangling reference
class Bad {
    std::vector<int> data_;
public:
    int& getFirst() {
        return data_[0];  // Returns reference to internal data
    }
};

void useAfterFree() {
    int* ptr = new int(42);
    int& ref = *ptr;
    delete ptr;
    int x = ref;  // USE-AFTER-FREE!
}
```

### 2. Invalid Pointer from new

```cpp
// BAD: No ownership transfer clarity
Widget* createWidget() {
    return new Widget();  // Who owns this? Caller must delete!
}

// GOOD: Return smart pointer
std::unique_ptr<Widget> createWidget() {
    return std::make_unique<Widget>();
}
```

### 3. Double-Free via Raw Pointer

```cpp
// BAD: Double-free possible
void doubleFree(std::unique_ptr<Widget> ptr) {
    // If something throws, ptr is destroyed twice?
    // No - unique_ptr handles this correctly.
    // This is actually SAFE with unique_ptr.
}
```

### 4. Iterator Invalidation

```cpp
// BAD: Iterator invalidation
std::vector<int> vec = {1, 2, 3};
auto it = vec.begin();
vec.push_back(4);  // Iterator may be invalidated!
int x = *it;       // Undefined behavior!

// GOOD: Re-acquire iterator
auto it = vec.begin();
vec.push_back(4);
it = vec.begin();  // Re-acquire
int x = *it;
```

### 5. use-after-move

```cpp
// BAD: Using moved-from object
std::unique_ptr<Widget> w1 = std::make_unique<Widget>();
std::unique_ptr<Widget> w2 = std::move(w1);
// w1 is now empty (nullptr)
w1->doSomething();  // Undefined behavior!
```

## Static Analysis

### Clang-Tidy Lifetime Checks

```bash
clang-tidy -checks='cppcoreguidelines-pro-type-reinterpret-cast,bugprone-use-after-move,bugprone-undirected-reference' src/*.cpp
```

### AddressSanitizer

```bash
g++ -fsanitize=address -g -O1 program.cpp -o program
./program  # Detects use-after-free, double-free
```

## Guidelines

1. **Use RAII** for all resource management
2. **Prefer unique_ptr** for single ownership
3. **Prefer shared_ptr** only when shared ownership needed
4. **Avoid raw new/delete** - use make_unique/make_shared
5. **Be explicit about lifetime** - document ownership
6. **Don't return references to temporaries**

## Audit Checklist

- [ ] All heap allocations use smart pointers
- [ ] No raw new/delete in code
- [ ] No use-after-move
- [ ] No dangling references
- [ ] Iterator invalidation handled
- [ ] ASan tests pass