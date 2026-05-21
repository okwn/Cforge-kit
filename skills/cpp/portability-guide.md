# Cross-Platform C++ Portability Guide

## Purpose

Guide cross-platform C++ development. Covers compiler detection, standard compliance, platform detection, type sizes, byte order, and ABI compatibility.

---

## Compiler Detection

### Predefined Macros

```cpp
// Complete compiler detection
#if defined(__GNUC__)
    #define COMPILER_GCC __GNUC__
    #define COMPILER_GCC_MAJOR __GNUC__
    #define COMPILER_GCC_MINOR __GNUC_MINOR__
    #define COMPILER_NAME "GCC"
    #define COMPILER_VERSION __GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__
#elif defined(__clang__)
    #define COMPILER_CLANG 1
    #define COMPILER_NAME "Clang"
    #define COMPILER_VERSION (__clang_major__ * 10000 + __clang_minor__ * 100 + __clang_patchlevel__)
#elif defined(_MSC_VER)
    #define COMPILER_MSVC _MSC_VER
    #define COMPILER_NAME "MSVC"
    #define COMPILER_VERSION _MSC_VER
#elif defined(__INTEL_COMPILER)
    #define COMPILER_INTEL __INTEL_COMPILER
    #define COMPILER_NAME "Intel"
#else
    #define COMPILER_NAME "Unknown"
#endif

// GCC/Clang version
#if defined(__GNUC__) || defined(__clang__)
    #define COMPILER_IS_GCC_LIKE 1
#endif

// MSVC version helpers
#if defined(_MSC_VER)
    #define MSVC_VERSION _MSC_VER  // Example: 1930 for VS2022 17.0
    #define MSVC_PRE_2017 (_MSC_VER < 1910)
    #define MSVC_2017_OR_NEWER (_MSC_VER >= 1910)
#endif
```

### Compiler Feature Detection

```cpp
// C++ standard version
#if __cplusplus >= 202302L
    #define CXX_STANDARD 23
    #define CXX_STANDARD_NAME "C++23"
#elif __cplusplus >= 202002L
    #define CXX_STANDARD 20
    #define CXX_STANDARD_NAME "C++20"
#elif __cplusplus >= 201703L
    #define CXX_STANDARD 17
    #define CXX_STANDARD_NAME "C++17"
#elif __cplusplus >= 201402L
    #define CXX_STANDARD 14
    #define CXX_STANDARD_NAME "C++14"
#elif __cplusplus >= 201103L
    #define CXX_STANDARD 11
    #define CXX_STANDARD_NAME "C++11"
#else
    #define CXX_STANDARD 98
    #define CXX_STANDARD_NAME "C++98"
#endif

// MSVC uses _MSVC_LANG instead of __cplusplus (before VS2022 17.2)
#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
    #undef CXX_STANDARD
    #define CXX_STANDARD _MSVC_LANG
#endif
```

### Feature Test Macros

```cpp
// Library feature test macros
#if __cpp_lib_variant >= 202102L
    #define HAS_STD_VARIANT 1
#else
    #define HAS_STD_VARIANT 0
#endif

#if __cpp_lib_optional >= 202106L
    #define HAS_STD_OPTIONAL 1
#else
    #define HAS_STD_OPTIONAL 0
#endif

#if __cpp_lib_string_view >= 201803L
    #define HAS_STD_STRING_VIEW 1
#else
    #define HAS_STD_STRING_VIEW 0
#endif

#if __cpp_lib_span >= 202002L
    #define HAS_STD_SPAN 1
#else
    #define HAS_STD_SPAN 0
#endif

#if __cpp_lib_format >= 202207L
    #define HAS_STD_FORMAT 1
#else
    #define HAS_STD_FORMAT 0
#endif

// Missing features fallback headers
#if !HAS_STD_OPTIONAL
    #include <boost/optional.hpp>
    namespace std { using boost::optional; }
#endif
```

---

## Platform Detection

### Operating System

```cpp
// Operating system detection
#if defined(_WIN32) || defined(_WIN64)
    #define OS_WINDOWS 1
    #if defined(_WIN64)
        #define OS_WINDOWS_64 1
    #else
        #define OS_WINDOWS_32 1
    #endif
    #define OS_NAME "Windows"
#elif defined(__linux__)
    #define OS_LINUX 1
    #if defined(__ANDROID__)
        #define OS_ANDROID 1
    #endif
    #define OS_NAME "Linux"
#elif defined(__APPLE__) && defined(__MACH__)
    #include <TargetConditionals.h>
    #if TARGET_OS_MAC
        #define OS_MACOS 1
        #define OS_NAME "macOS"
    #endif
    #if TARGET_OS_IPHONE
        #define OS_IOS 1
        #define OS_NAME "iOS"
    #endif
#elif defined(__FreeBSD__)
    #define OS_FREEBSD 1
    #define OS_NAME "FreeBSD"
#elif defined(__OpenBSD__)
    #define OS_OPENBSD 1
    #define OS_NAME "OpenBSD"
#elif defined(__sun)
    #define OS_SOLARIS 1
    #define OS_NAME "Solaris"
#else
    #define OS_NAME "Unknown"
#endif

// Windows API
#if OS_WINDOWS
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#endif
```

### Architecture

```cpp
// CPU architecture detection
#if defined(__x86_64__) || defined(_M_X64)
    #define ARCH_X86_64 1
    #define ARCH_NAME "x86_64"
    #define ARCH_64BIT 1
#elif defined(__i386__) || defined(_M_IX86)
    #define ARCH_X86 1
    #define ARCH_NAME "x86"
    #define ARCH_32BIT 1
#elif defined(__aarch64__) || defined(_M_ARM64)
    #define ARCH_ARM64 1
    #define ARCH_NAME "ARM64"
    #define ARCH_64BIT 1
#elif defined(__arm__) || defined(_M_ARM)
    #define ARCH_ARM 1
    #define ARCH_NAME "ARM"
    #define ARCH_32BIT 1
#elif defined(__riscv) || defined(__riscv__)
    #define ARCH_RISCV 1
    #define ARCH_NAME "RISC-V"
#elif defined(__powerpc__) || defined(_M_PPC)
    #define ARCH_PPC 1
    #define ARCH_NAME "PowerPC"
#else
    #define ARCH_NAME "Unknown"
#endif
```

---

## Type Sizes

### Fixed Width Integer Types

```cpp
// Always use fixed-width types for portable data
#include <cstdint>

// Fixed-width integers
std::int8_t   // Exactly 8 bits
std::int16_t  // Exactly 16 bits
std::int32_t  // Exactly 32 bits
std::int64_t  // Exactly 64 bits

std::uint8_t  // Exactly 8 bits
std::uint16_t // Exactly 16 bits
std::uint32_t // Exactly 32 bits
std::uint64_t // Exactly 64 bits

// intptr_t / uintptr_t for pointer-sized values
std::intptr_t  // Signed, same size as pointer
std::uintptr_t // Unsigned, same size as pointer

// Use for:
uint8_t  byte_data;    // Network protocols, binary formats
uint16_t port_number;  // Port numbers
uint32_t ipv4_address; // IPv4 address
uint64_t timestamp_ms; // Millisecond timestamps

// AVOID using: int, long, long long for fixed-size data
// sizeof(int) is 4 on some platforms, 2 on others (old 16-bit)
```

### Size and Pointer Difference Types

```cpp
#include <cstddef>

// For array indices and sizes (platform-native size)
std::size_t   // unsigned, sufficient to represent any object size
std::ptrdiff_t // signed, result of pointer subtraction

// For file sizes (can exceed 4GB on 32-bit)
uint64_t file_size_bytes;

// For memory offsets (64-bit on 64-bit platforms)
uint64_t memory_offset;

// Container sizes
std::vector<int>::size_type container_size = vec.size();
std::string::size_type string_length = str.size();
```

### Floating Point Portability

```cpp
// IEEE 754 compliance (most platforms)
// float: 32-bit IEEE 754
// double: 64-bit IEEE 754
// long double: 80-bit extended precision on x86 (80 bits = 12-16 bytes with padding)

// Use for portable binary formats
uint32_t encode_float(float f) {
    static_assert(sizeof(float) == 4, "float must be 32-bit IEEE 754");
    uint32_t bits;
    std::memcpy(&bits, &f, sizeof(float));
    return bits;
}

float decode_float(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, sizeof(float));
    return f;
}
```

---

## Byte Order (Endianness)

### Detection

```cpp
// Compile-time endianness detection
#include <cstdint>

union EndianCheck {
    uint32_t value;
    uint8_t bytes[4];
};

constexpr bool is_little_endian() {
    EndianCheck check;
    check.value = 0x01020304;
    return check.bytes[0] == 0x04;  // LSB first
}

constexpr bool is_big_endian() {
    EndianCheck check;
    check.value = 0x01020304;
    return check.bytes[0] == 0x01;  // MSB first
}

#if defined(__BYTE_ORDER__)
    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        #define ENDIAN_LITTLE 1
    #elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        #define ENDIAN_BIG 1
    #endif
#elif defined(__LITTLE_ENDIAN__) || defined(_MIPSEL) || defined(__MIPSEL)
    #define ENDIAN_LITTLE 1
#elif defined(__BIG_ENDIAN__) || defined(_MIPSEB) || defined(__MIPSEB)
    #define ENDIAN_BIG 1
#else
    // Runtime detection needed
    inline bool detect_endianness() {
        uint32_t test = 1;
        return reinterpret_cast<uint8_t*>(&test)[0] == 1;
    }
#endif
```

### Byte Order Conversion Functions

```cpp
#include <cstdint>

// Host to network byte order (big-endian)
uint16_t htons(uint16_t value);  // Already standard in <arpa/inet.h>
uint32_t htonl(uint32_t value);

// Network to host byte order
uint16_t ntohs(uint16_t value);
uint32_t ntohl(uint32_t value);

// Generic byte swap
template<typename T>
T byteswap(T value, std::true_type /* is_integral */) {
    static_assert(sizeof(T) == 1 || sizeof(T) == 2 ||
                  sizeof(T) == 4 || sizeof(T) == 8, "Unsupported size");

    if (sizeof(T) == 1) return value;
    if (sizeof(T) == 2) {
        uint16_t v = static_cast<uint16_t>(value);
        return static_cast<T>( ((v & 0x00FF) << 8) |
                               ((v & 0xFF00) >> 8) );
    }
    // ... similar for 4 and 8 byte
    return value;
}

// Portable network protocol functions
uint16_t read_u16_be(const uint8_t* data) {
    return static_cast<uint16_t>(data[0]) << 8 |
           static_cast<uint16_t>(data[1]);
}

uint16_t read_u16_le(const uint8_t* data) {
    return static_cast<uint16_t>(data[1]) << 8 |
           static_cast<uint16_t>(data[0]);
}

void write_u16_be(uint8_t* out, uint16_t value) {
    out[0] = static_cast<uint8_t>(value >> 8);
    out[1] = static_cast<uint8_t>(value & 0xFF);
}

void write_u16_le(uint8_t* out, uint16_t value) {
    out[0] = static_cast<uint8_t>(value & 0xFF);
    out[1] = static_cast<uint8_t>(value >> 8);
}
```

---

## ABI Compatibility

### Name Mangling

```cpp
// C++ name mangling is compiler-specific
// GCC/Clang: _Z<len><name>
// MSVC: ?<name>@<class>@... (undocumented)

// For C linkage, use extern "C"
extern "C" {
    void c_function(int x);
    int c_data;
}

// C++ functions callable from C
extern "C" {
    // C++ implementation with C linkage
    int cpp_to_c(int x) { return x * 2; }
}

// C++ calling C code
extern "C" void c_library_function(void* data, int size);
void call_c() {
    c_library_function(buffer, buffer_size);
}
```

### Calling Conventions (Windows)

```cpp
#if defined(_WIN32)
    // Default calling convention (32-bit): __cdecl
    // 64-bit: Not specified (compiler chooses)

    // Explicit calling conventions
    __cdecl      // Caller stack cleanup (default for C)
    __stdcall   // Callee stack cleanup (WinAPI)
    __fastcall   // ECX/EDX registers (32-bit only)
    __vectorcall // Vector registers (MSVC 2013+)

    // In function pointer typedefs
    typedef void (__stdcall *WinApiFunc)(int param);

    // Template for portable function pointers
    #ifdef _WIN32
        #define CALLING_CONVENTION __stdcall
    #else
        #define CALLING_CONVENTION  // No convention on non-Windows
    #endif

    using FuncPtr = void (CALLING_CONVENTION*)(int);
#endif
```

### Struct Packing

```cpp
#include <packpush.h>

// Default packing may vary
#pragma pack(push, 1)  // 1-byte alignment

struct NetworkHeader {
    uint32_t magic;      // 4 bytes, offset 0
    uint16_t version;    // 2 bytes, offset 4
    uint16_t type;       // 2 bytes, offset 6
    uint32_t length;     // 4 bytes, offset 8
    uint32_t checksum;   // 4 bytes, offset 12
    // Total: 16 bytes
};  // sizeof(NetworkHeader) == 16

#pragma pack(pop)

// Portable struct for binary file formats
static_assert(sizeof(NetworkHeader) == 16, "NetworkHeader must be 16 bytes");

// For cross-platform: explicit padding in struct
struct ExplicitPadding {
    uint32_t magic;
    uint16_t version;    // 2 bytes padding after
    uint32_t length;    // Aligned to 4-byte boundary
} __attribute__((packed));
```

### Struct Layout

```cpp
// Struct layout is platform-dependent due to alignment
// Always use static_assert for size-critical structures

struct SizeCritical {
    uint8_t flag;
    uint64_t value;  // May be aligned to 8 on some platforms

    // GCC/Clang: 16 bytes (7 bytes padding after flag)
    // MSVC x64: 16 bytes
    // Some embedded: 9 bytes (no padding)
};

// To ensure consistent layout, reorder members
struct ReorderedCritical {
    uint64_t value;  // 8 bytes, offset 0
    uint8_t flag;   // 1 byte, offset 8
    // Pad to 16 bytes for alignment
};

// BEST: Use alignas
struct AlignedCritical {
    alignas(8) uint64_t value;
    uint8_t flag;
};
```

### Export/Import Declarations

```cpp
// DLL export/import for Windows
#if defined(_WIN32)
    #if defined(MYLIB_EXPORTS)  // Build DLL
        #define MYLIB_API __declspec(dllexport)
    #else  // Use DLL
        #define MYLIB_API __declspec(dllimport)
    #endif
#else
    #define MYLIB_API  // No-op on non-Windows
#endif

// Use in class/function declarations
class MYLIB_API Widget {
public:
    Widget();
    virtual ~Widget();

    virtual void render() = 0;
};

MYLIB_API void initialize_library();
MYLIB_API int compute_value(int input);
```

---

## Portability Checklist

```
┌─────────────────────────────────────────────────────────────┐
│              PORTABILITY CHECKLIST                           │
├─────────────────────────────────────────────────────────────┤
│ Compiler Detection:                                          │
│ □ __GNUC__, __clang__, _MSC_VER macros used                │
│ □ Version checks for feature support                        │
│ □ Feature test macros (__cpp_lib_xxx) checked               │
│                                                             │
│ Platform Detection:                                         │
│ □ _WIN32 for Windows, __linux__ for Linux, __APPLE__      │
│ □ Architecture detection (__x86_64__, __aarch64__, etc.)   │
│ □ OS-specific code isolated behind macros                   │
│                                                             │
│ Type Usage:                                                 │
│ □ Fixed-width types from <cstdint> for binary data        │
│ □ intptr_t/uintptr_t for pointer-sized integers            │
│ □ size_t for container sizes and indices                   │
│ □ No assumptions about sizeof(int) = 4                    │
│                                                             │
│ Byte Order:                                                 │
│ □ Explicit byte order for network protocols                │
│ □ No assumptions about host endianness                     │
│ □ Use htonl/ntohl or explicit conversion functions         │
│                                                             │
│ ABI Compatibility:                                         │
│ □ extern "C" for C interoperability                        │
│ □ No raw function pointers across DLL boundaries           │
│ □ Struct packing explicitly controlled                     │
│ □ Export macros for shared library symbols                 │
│                                                             │
│ Testing:                                                    │
│ □ Test on multiple platforms (Linux, Windows, macOS)      │
│ □ CI/CD with multiple compiler versions                   │
│ □ Static_assert for size-critical structures               │
└─────────────────────────────────────────────────────────────┘
```

---

## Example Prompts

### "Add cross-platform support"
```
Add cross-platform support to my C++ library:
- Add compiler detection macros (__GNUC__, __clang__, _MSC_VER)
- Add platform detection (Windows, Linux, macOS)
- Create platform abstraction layer for:
  - File system operations
  - Threading primitives
  - Network sockets
- Add compile-time asserts for struct sizes
- Ensure portable types (int64_t, uint32_t) for binary formats
```

### "Fix portability issues"
```
Fix the following code for cross-platform compatibility:
- Replace platform-specific types with portable equivalents
- Fix any endianness issues in binary serialization
- Add proper extern "C" linkage for C interop
- Ensure struct layout is consistent across compilers
- Add static_assert for size-critical structures
```

### "Create portable build"
```
Create a portable build configuration for my project:
- Support GCC, Clang, MSVC
- Detect C++ standard version and enable features accordingly
- Add proper warning flags for each compiler
- Handle Windows DLL export/import
- Generate compile_commands.json for IDE support
```