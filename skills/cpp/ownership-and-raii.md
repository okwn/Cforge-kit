# Ownership and RAII in C++

## Purpose

Guide ownership semantics and RAII patterns in C++. Ensure correct resource management with zero manual cleanup.

---

## RAII — Resource Acquisition Is Initialization

### RAII as Fundamental Pattern

RAII binds resource lifecycle to object lifetime. Constructor acquires, destructor releases.

```cpp
// RAII File Handle
class FileHandle {
    std::FILE* file_;
public:
    explicit FileHandle(const char* path, const char* mode)
        : file_(std::fopen(path, mode)) {
        if (!file_) throw std::runtime_error("Failed to open file");
    }

    ~FileHandle() {
        if (file_) std::fclose(file_);
    }

    // Non-copyable
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    // Movable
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
};

// Usage — file is guaranteed closed
void process_file(const char* path) {
    FileHandle file(path, "r");
    // Work with file
    // Even if exception thrown, file closed in destructor
}  // file automatically closed here
```

### RAII for Lock Management

```cpp
// RAII Mutex Lock
class MutexLock {
    std::mutex& mutex_;
public:
    explicit MutexLock(std::mutex& m) : mutex_(m) { mutex_.lock(); }
    ~MutexLock() noexcept { mutex_.unlock(); }

    MutexLock(const MutexLock&) = delete;
    MutexLock& operator=(const MutexLock&) = delete;
};

// Usage
std::mutex global_mutex;
std::vector<int> shared_data;

void safe_increment() {
    MutexLock lock(global_mutex);  // Acquired here
    shared_data.push_back(1);
}  // Released here — guaranteed even if exception thrown

// Better: std::lock_guard (standard library version)
void safe_increment_better() {
    std::lock_guard<std::mutex> lock(global_mutex);
    shared_data.push_back(1);
}
```

---

## Rule of Zero

### Definition

If a class does not manage any resource directly, let the compiler generate special members (destructor, copy/move constructors, copy/move assignment).

```cpp
// GOOD: Rule of zero — compiler generates everything needed
class Point {
    double x_ = 0.0;
    double y_ = 0.0;
public:
    Point() = default;
    Point(double x, double y) : x_(x), y_(y) {}

    double x() const { return x_; }
    double y() const { return y_; }
};  // Compiler generates ~Point(), copy/move ops

// Usage
Point p1(1.0, 2.0);
Point p2 = p1;  // Compiler-generated copy constructor
Point p3 = std::move(p1);  // Compiler-generated move constructor
```

### Rule of Zero — When All Members Support It

```cpp
// GOOD: All members have proper special members
class DataBuffer {
    std::vector<double> data_;
    std::string label_;
public:
    DataBuffer() = default;
    explicit DataBuffer(std::vector<double> data, std::string label)
        : data_(std::move(data)), label_(std::move(label)) {}

    std::size_t size() const { return data_.size(); }
    const std::string& label() const { return label_; }
};  // No need to define any special members
```

---

## Rule of Five

### When to Use

If you define any of the five special members, you likely need to define all five.

```cpp
// Resource-managing class with rule of five
class FileMapping {
    void* data_ = nullptr;
    std::size_t size_ = 0;

    void close() {
        if (data_) {
            ::munmap(data_, size_);
            data_ = nullptr;
        }
    }
public:
    FileMapping() = default;

    explicit FileMapping(const char* path) {
        int fd = ::open(path, O_RDONLY);
        if (fd < 0) throw std::runtime_error("Failed to open");

        struct stat st;
        if (::fstat(fd, &st) < 0) {
            ::close(fd);
            throw std::runtime_error("Failed to stat");
        }
        size_ = st.st_size;
        data_ = ::mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd, 0);
        ::close(fd);

        if (data_ == MAP_FAILED) {
            data_ = nullptr;
            throw std::runtime_error("Failed to mmap");
        }
    }

    // 1. Destructor
    ~FileMapping() { close(); }

    // 2. Copy constructor
    FileMapping(const FileMapping& other) = delete;  // Non-copyable resource

    // 3. Copy assignment
    FileMapping& operator=(const FileMapping& other) = delete;

    // 4. Move constructor
    FileMapping(FileMapping&& other) noexcept
        : data_(other.data_), size_(other.size_) {
        other.data_ = nullptr;
        other.size_ = 0;
    }

    // 5. Move assignment
    FileMapping& operator=(FileMapping&& other) noexcept {
        if (this != &other) {
            close();
            data_ = other.data_;
            size_ = other.size_;
            other.data_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    void* data() const { return data_; }
    std::size_t size() const { return size_; }
};
```

### Move-Only Types

Many resource-managing types should be move-only (files, locks, unique_ptr):

```cpp
// Move-only is often correct for RAII types
class FileHandle {
    std::FILE* file_ = nullptr;
public:
    // ... constructor that opens file ...

    ~FileHandle() { if (file_) std::fclose(file_); }

    // Delete copy operations (prevents double-close)
    FileHandle(const FileHandle&) = delete;
    FileHandle& operator=(const FileHandle&) = delete;

    // Allow moves (transfer ownership)
    FileHandle(FileHandle&& other) noexcept : file_(other.file_) {
        other.file_ = nullptr;
    }
    FileHandle& operator=(FileMapping&& other) noexcept {
        if (this != &other) {
            if (file_) std::fclose(file_);
            file_ = other.file_;
            other.file_ = nullptr;
        }
        return *this;
    }

    // ... accessor methods ...
};
```

---

## Smart Pointer Decision Tree

```
┌─────────────────────────────────────────────────────────────┐
│              SMART POINTER DECISION TREE                    │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  Does a single object need SINGLE OWNER?                    │
│  │                                                          │
│  ├─ YES ──► Use std::unique_ptr<T>                          │
│  │          (exclusive ownership, zero overhead)            │
│  │                                                          │
│  │   - Default for single ownership                        │
│  │   - Automatic delete on scope exit                     │
│  │   - Cannot be copied, only moved                        │
│  │                                                          │
│  └─ NO ──► Does multiple parts need SHARED OWNERSHIP?     │
│             │                                              │
│             ├─ YES ──► Use std::shared_ptr<T>             │
│             │        (reference-counted, some overhead)   │
│             │                                              │
│             │   - Use make_shared for allocation           │
│             │   - Watch for cycles (use weak_ptr)          │
│             │                                              │
│             └─ NO ──► Use raw pointer OR non-owning view  │
│                         (observer pattern)                  │
│                                                             │
│  Are there CYCLIC REFERENCES?                               │
│  │                                                          │
│  └─ YES ──► Break cycles with std::weak_ptr<T>            │
│                      (parent holding child reference)       │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### std::unique_ptr

```cpp
// Single exclusive owner
#include <memory>

class Resource {
    int value_ = 0;
public:
    void set(int v) { value_ = v; }
};

void unique_ptr_usage() {
    // Direct construction
    std::unique_ptr<Resource> r1(new Resource());

    // PREFER make_unique (exception-safe, single allocation)
    auto r2 = std::make_unique<Resource>();

    // Array specialization
    auto buffer = std::make_unique<int[]>(100);

    // Transfer ownership via move
    std::unique_ptr<Resource> r3 = std::move(r2);

    // r2 is now empty, r3 owns the Resource
    r3->set(42);

    // Memory freed when r3 goes out of scope
}
```

### std::shared_ptr

```cpp
// Shared ownership
void shared_ptr_usage() {
    // PREFER make_shared (single allocation, exception-safe)
    auto shared = std::make_shared<Resource>();

    // Copy creates another shared_ptr to same object
    auto copy = shared;

    // Reference count = 2
    // Both go out of scope → object deleted

    // Shared from raw pointer (avoid when possible)
    Resource* raw = new Resource();
    std::shared_ptr<Resource> from_raw(raw);  // Works but error-prone
    // Never do this: shared may outlive raw pointer use
}
```

### std::weak_ptr

```cpp
// Breaking cycles
class Node {
public:
    std::string name;
    std::weak_ptr<Node> parent;  // weak_ptr — parent doesn't own child
    std::vector<std::shared_ptr<Node>> children;

    explicit Node(std::string n) : name(std::move(n)) {}
};

void weak_ptr_usage() {
    auto root = std::make_shared<Node>("root");
    auto child = std::make_shared<Node>("child");

    root->children.push_back(child);
    child->parent = root;  // No ownership taken

    // Access parent safely
    if (auto p = child->parent.lock()) {
        std::cout << "Parent: " << p->name << "\n";
    } else {
        std::cout << "Parent expired\n";
    }
}  // Both nodes destroyed correctly — no cycle
```

---

## Smart Pointer Gotchas

### shared_from_this

```cpp
// Use enable_shared_from_this correctly
#include <memory>

class Good : public std::enable_shared_from_this<Good> {
public:
    std::shared_ptr<Good> get_shared() {
        return shared_from_this();  // Correct — returns shared_ptr to this
    }
};

// WRONG way — creating shared_ptr from raw this
class Bad : public std::enable_shared_from_this<Bad> {
public:
    std::shared_ptr<Bad> bad_get() {
        return std::shared_ptr<Bad>(this);  // DOUBLE DELETE — two shared_ptrs
    }
};

// Must construct via shared_ptr for enable_shared_from_this to work
auto good = std::make_shared<Good>();
auto also_good = good->get_shared();  // OK
```

### make_shared vs new

```cpp
// PREFER make_shared — exception-safe, single allocation
auto preffered = std::make_shared<Resource>();

// Raw new — two allocations (object + control block)
std::shared_ptr<Resource> raw(new Resource());  // AVOID

// Exception-safety issue with raw new
// process(std::shared_ptr<Resource>(new Resource()), compute_priority());
// If compute_priority() throws after new but before shared_ptr construction,
// memory leaked. make_shared avoids this.
```

### Custom Deleters

```cpp
// Custom deleter with unique_ptr
void file_deleter(FILE* f) { if (f) std::fclose(f); }

using FileHandle = std::unique_ptr<FILE, decltype(&file_deleter)>;

FileHandle open_file(const char* path) {
    return FileHandle(std::fopen(path, "r"), file_deleter);
}

// Custom deleter with shared_ptr
auto deleter = [](FILE* f) { if (f) std::fclose(f); };
std::shared_ptr<FILE> file_ptr(std::fopen("data.txt", "r"), deleter);
```

### Shared Pointer Performance

```
Performance characteristics of shared_ptr:
- Size: 2 pointers (managed object + control block)
- Control block: 2 words (ref count, weak count) + optional deleter
- Atomic operations: Reference count increments/decrements are atomic
- Thread safety: Object can be accessed from multiple threads safely
  (separate from data's thread safety)

Overhead:
- Increment/decrement: Atomic, ~10ns
- Control block allocation: Separate from object if using shared_ptr<T>(new T)
- make_shared combines into single allocation (preferred)
```

---

## When Raw Pointers Are Appropriate

### Non-Owning Observers

```cpp
// Raw pointer for non-owning observation
class Observer {
    const Subject* subject_;  // Observes, does not own
public:
    explicit Observer(const Subject* s) : subject_(s) {}

    void check() const {
        if (subject_) {
            // Read-only access
        }
    }
};

// If observation requires optional, use pointer
Observer* maybe_get_observer() const;  // May return nullptr
```

### Iterators

```cpp
std::vector<int> vec = {1, 2, 3};

// Raw pointer as iterator
for (int* it = vec.data(); it != vec.data() + vec.size(); ++it) {
    process(*it);
}

// Prefer standard iterators for generic code
for (auto it = vec.begin(); it != vec.end(); ++it) {
    process(*it);
}
```

### Non-Owning Optional References

```cpp
// When you need to represent "no value" and T might be expensive
Widget* optional_widget = widget_registry.find("name");
// Returns nullptr if not found, otherwise pointer to existing Widget

// Do NOT use raw pointer when ownership is involved
// Do NOT use raw pointer when null semantics matter semantically
```

---

## Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              OWNERSHIP & RAII CHECKLIST                     │
├─────────────────────────────────────────────────────────────┤
│ RAII:                                                            │
│ □ Constructor acquires resource                               │
│ □ Destructor releases resource                                 │
│ □ Exception safety — no resource leaks                        │
│                                                             │
│ Rule of Zero:                                                 │
│ □ Classes with no resources use default special members      │
│ □ No user-defined destructors when members handle lifetime   │
│                                                             │
│ Rule of Five:                                                 │
│ □ If any special member defined, all five considered        │
│ □ Move-only types explicitly deleted copy ops               │
│                                                             │
│ Smart Pointers:                                              │
│ □ unique_ptr for exclusive ownership                        │
│ □ shared_ptr for shared ownership                            │
│ □ weak_ptr for cycles                                        │
│ □ make_shared preferred over raw new                        │
│ □ enable_shared_from_this used correctly                     │
│                                                             │
│ Raw Pointers:                                                 │
│ □ Non-owning observation only                                │
│ □ Iterator-like access                                       │
│ □ Optional reference (nullable)                              │
│ □ NOT for ownership transfer                                 │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Fix the memory leak"
```
There's a memory leak in my class ImageLoader. The destructor
is not being called for objects created with new. Apply the rule
of five to ensure proper cleanup, or convert to smart pointers
with unique_ptr for exclusive ownership.
```

### "Convert to RAII"
```
Convert this file processing code to use RAII:
- Replace manual fopen/fclose with RAII FileHandle class
- Use std::fopen and std::fclose in constructor/destructor
- Ensure exception safety — file must close even if processing throws
- Use lock_guard for thread safety in concurrent access
```

### "Design shared ownership"
```
Design a parent-child hierarchy where:
- Parent owns children (unique_ptr vector)
- Children reference parent via weak_ptr
- Demonstrate lock() usage to safely access parent
- Show how cycles are prevented
```
