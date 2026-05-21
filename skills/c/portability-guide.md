# Portability Guide — Cross-Platform C Development

## Purpose

This file defines conventions for writing portable C code that works across different platforms (Linux, macOS, Windows, embedded systems). It covers standard compliance, compiler detection, platform detection, data type models, byte order, and platform-specific considerations. Agents must follow these guidelines to ensure cross-platform compatibility.

## Standard Compliance Levels

### Rule: Use feature test macros to verify available features

```c
/**
 * @file standards.h
 * @brief C standard compliance checking.
 *
 * Use __STDC_VERSION__ to check C standard version.
 * Use feature test macros to check for specific features.
 */

/* C23: __STDC_VERSION__ == 202311L */
/* C17/C18: __STDC_VERSION__ == 201710L */
/* C11: __STDC_VERSION__ == 201112L */
/* C99: __STDC_VERSION__ == 199901L */

/* Check standard version */
#if defined(__STDC_VERSION__)
    #if __STDC_VERSION__ >= 202311L
        #define IS_C23 1
        #define IS_C17_OR_C23 1
    #elif __STDC_VERSION__ >= 201710L
        #define IS_C17 1
        #define IS_C17_OR_C23 1
    #elif __STDC_VERSION__ >= 201112L
        #define IS_C11 1
    #elif __STDC_VERSION__ >= 199901L
        #define IS_C99 1
    #endif
#else
    #define IS_C89_OR_C90 1  /* Pre-C99 */
#endif

/**
 * Standard library features.
 */

/* C99 or later */
#if __STDC_VERSION__ >= 199901L
    #define HAS_STDBOOL 1
    #define HAS_STDINT_H 1
    #define HAS_STDALIGN_H 1  /* C11 */
    #define HAS_C99_FEATURES 1
#endif

/* C11 or later */
#if __STDC_VERSION__ >= 201112L
    #define HAS_ATOMICS 1
    #define HAS_THREADS 1
    #define HAS_MAX_ALIGN_T 1
#endif

/* C23 or later */
#if __STDC_VERSION__ >= 202311L
    #define HAS_C23_FEATURES 1
    /* nullptr, typeof, nullptr_t, etc. */
#endif

/**
 * Portable way to check for C11 _Alignas and aligned_alloc.
 */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
    #include <stdalign.h>
    #define HAS_ALIGNAS 1
    #define HAS_ALIGNED_ALLOC 1
#elif defined(__GNUC__) || defined(__clang__)
    /* GCC/Clang have these as extensions */
    #define HAS_ALIGNAS 1
    #define HAS_ALIGNED_ALLOC 1
    #define alignas(x) __attribute__((aligned(x)))
    #define aligned_alloc(align, size) memalign(align, size)
#else
    /* Need manual implementation */
#endif
```

### Feature Detection Examples

```c
/**
 * Portable sized types.
 */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
    #include <stdint.h>
    typedef int64_t i64;
    typedef int32_t i32;
    typedef int16_t i16;
    typedef int8_t i8;
    typedef uint64_t u64;
    typedef uint32_t u32;
    typedef uint16_t u16;
    typedef uint8_t u8;
#else
    /* Need manual typedefs for older standards */
    typedef unsigned char uint8_t;
    typedef unsigned short uint16_t;
    typedef unsigned int uint32_t;
    #ifdef _MSC_VER
        typedef unsigned __int64 uint64_t;
    #else
        typedef unsigned long long uint64_t;
    #endif
#endif

/**
 * Portable byte order checking.
 */
#if __STDC_VERSION__ >= 202311L
    #include <stdbit.h>
    #define IS_LITTLE_ENDIAN _stdbit_endian() == 0  /* implementation-defined */
#else
    /* Runtime or compile-time detection */
    extern const int g_is_little_endian;
#endif

/**
 * Portable NULL.
 */
#if __STDC_VERSION__ >= 199901L
    #define HAS_STDBOOL 1
#else
    #define NULL ((void*)0)
    #define bool int
    #define true 1
    #define false 0
    #define HAS_STDBOOL 0
#endif
```

## Compiler Detection

### Preprocessor Symbols for Compiler Detection

```c
/**
 * @file compiler_detection.h
 * @brief Compiler detection macros.
 *
 * Use these to detect compiler and provide workarounds.
 */

#ifndef COMPILER_DETECTION_H
#define COMPILER_DETECTION_H

/* GCC */
#if defined(__GNUC__) && !defined(__clang__)
    #define COMPILER_GCC 1
    #define COMPILER_GCC_VERSION (__GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__)
    #define COMPILER_IS_GCC 1
#endif

/* Clang (must check before GCC, because Clang defines __GNUC__) */
#if defined(__clang__)
    #define COMPILER_CLANG 1
    #define COMPILER_CLANG_VERSION (__clang_major__ * 10000 + __clang_minor__ * 100 + __clang_patchlevel__)
    #define COMPILER_IS_CLANG 1
    /* Clang also defines __GNUC__ for GCC compatibility */
#endif

/* MSVC */
#if defined(_MSC_VER)
    #define COMPILER_MSVC 1
    #define COMPILER_MSVC_VERSION _MSC_VER
    #define COMPILER_IS_MSVC 1
    /* _MSC_VER values: 1900=VS2015, 1910=VS2017, 1920=VS2019, etc. */
#endif

/* Intel C++ */
#if defined(__INTEL_COMPILER)
    #define COMPILER_INTEL 1
    #define COMPILER_INTEL_VERSION __INTEL_COMPILER
#endif

/* ARM/Keil */
#if defined(__ARMCC_VERSION)
    #define COMPILER_ARMCC 1
    #define COMPILER_ARMCC_VERSION __ARMCC_VERSION
#endif

/**
 * Compiler-specific attributes.
 */
#if COMPILER_IS_GCC || COMPILER_IS_CLANG
    #define NORETURN __attribute__((noreturn))
    #define UNUSED __attribute__((unused))
    #define ALIGNED(n) __attribute__((aligned(n)))
    #define PACKED __attribute__((packed))
    #define SECTION(name) __attribute__((section(name)))
    #define LIKELY(x) __builtin_expect(!!(x), 1)
    #define UNLIKELY(x) __builtin_expect(!!(x), 0)
    #define PREFETCH_READ(ptr) __builtin_prefetch((ptr), 0, 3)
    #define PREFETCH_WRITE(ptr) __builtin_prefetch((ptr), 1, 3)
#elif COMPILER_IS_MSVC
    #define NORETURN __declspec(noreturn)
    #define UNUSED
    #define ALIGNED(n) __declspec(align(n))
    #define PACKED
    /* MSVC uses different syntax for pragmas */
    #define LIKELY(x) (x)
    #define UNLIKELY(x) (x)
    #define PREFETCH_READ(ptr) _mm_prefetch((ptr), _MM_HINT_T0)
    #define PREFETCH_WRITE(ptr) _mm_prefetch((ptr), _MM_HINT_T1)
#else
    /* Fallback definitions */
    #define NORETURN
    #define UNUSED
    #define ALIGNED(n)
    #define PACKED
    #define LIKELY(x) (x)
    #define UNLIKELY(x) (x)
#endif

/**
 * Function inlining.
 */
#if COMPILER_IS_GCC || COMPILER_IS_CLANG
    #define INLINE static inline __attribute__((always_inline))
#elif COMPILER_IS_MSVC
    #define INLINE static __forceinline
#else
    #define INLINE static inline
#endif

/**
 * Branch prediction hints — use with caution.
 */
#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)

/**
 * Suppress warnings about unused parameters.
 */
#define UNUSED_PARAM(x) ((void)(x))

#endif /* COMPILER_DETECTION_H */
```

## Platform Detection

```c
/**
 * @file platform_detection.h
 * @brief Operating system and hardware detection.
 */

#ifndef PLATFORM_DETECTION_H
#define PLATFORM_DETECTION_H

/*
 * OS Detection
 */

/* Linux */
#if defined(__linux__) || defined(__linux)
    #define PLATFORM_LINUX 1
    #define PLATFORM_UNIX_LIKE 1
#endif

/* macOS / Darwin */
#if defined(__APPLE__) && defined(__MACH__)
    #define PLATFORM_MACOS 1
    #define PLATFORM_UNIX_LIKE 1
    #include <TargetConditionals.h>
    #if TARGET_OS_IPHONE
        #define PLATFORM_IOS 1
    #endif
#endif

/* Windows */
#if defined(_WIN32) || defined(_WIN64)
    #define PLATFORM_WINDOWS 1
    #if defined(_WIN64)
        #define PLATFORM_WINDOWS_64 1
    #else
        #define PLATFORM_WINDOWS_32 1
    #endif
    /* Windows is NOT Unix-like */
#endif

/* Android */
#if defined(__ANDROID__)
    #define PLATFORM_ANDROID 1
    #define PLATFORM_LINUX 1  /* Android is Linux-based */
#endif

/* BSD */
#if defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__) || defined(__DragonFly__)
    #define PLATFORM_BSD 1
    #define PLATFORM_UNIX_LIKE 1
#endif

/* Embedded / bare-metal */
#if defined(__embedded__) || defined(__baremetal__) || !defined(PLATFORM_LINUX) && !defined(PLATFORM_WINDOWS) && !defined(PLATFORM_MACOS)
    #define PLATFORM_EMBEDDED 1
#endif

/*
 * Architecture Detection
 */

#if defined(__x86_64__) || defined(_M_X64)
    #define ARCH_X86_64 1
    #define ARCH_LP64 1  /* 64-bit model: Long and Pointer are 64-bit */
#elif defined(__i386__) || defined(_M_IX86)
    #define ARCH_X86 1
    #define ARCH_ILP32 1
#elif defined(__aarch64__) || defined(_M_ARM64)
    #define ARCH_ARM64 1
    #define ARCH_LP64 1
#elif defined(__arm__) || defined(_M_ARM)
    #define ARCH_ARM 1
    #define ARCH_ILP32 1
#elif defined(__riscv) || defined(__riscv__)
    #define ARCH_RISCV 1
    #if __riscv_xlen == 64
        #define ARCH_LP64 1
    #else
        #define ARCH_ILP32 1
    #endif
#elif defined(__s390x__) || defined(__s390__)
    #define ARCH_S390 1
    #define ARCH_LP64 1
#endif

/*
 * Data Type Models
 *
 * ILP32:  int=32, long=32, pointer=32 (x86 32-bit)
 * LP64:   int=32, long=64, pointer=64 (x86_64, ARM64)
 * LLP64:  int=32, long=32, longlong=64, pointer=64 (Windows x64)
 * ILP64:  int=64, long=64, pointer=64 (very rare)
 */

/* Standard fixed-width types (use these instead of assumptions) */
#include <stdint.h>

/* Check type sizes */
_Static_assert(sizeof(int) == 4, "int must be 32 bits");
_Static_assert(sizeof(long) >= 4, "long must be at least 32 bits");
_Static_assert(sizeof(void*) >= 4, "pointer must be at least 32 bits");

#endif /* PLATFORM_DETECTION_H */
```

## Type Models and Portable Types

### Rule: Always use `<stdint.h>` types, never assume `long` size

```c
/**
 * Portable type usage:
 *
 * NEVER assume:
 * - int is 32 bits (it's guaranteed to be at least 16 bits)
 * - long is 32 bits (it's 32 on Windows, 64 on Unix)
 * - pointer is same size as int (it's not on 64-bit Windows)
 *
 * ALWAYS use stdint.h types:
 * - int32_t, uint32_t for 32-bit signed/unsigned
 * - int64_t, uint64_t for 64-bit signed/unsigned
 * - intptr_t, uintptr_t for pointer-sized integers
 * - size_t for sizes and array indices
 */

/* BAD: Assumes 32-bit int and long */
void bad_function(long size) {
    char* buf = malloc(size * 4);  /* What if long is 64-bit? */
    /* ... */
}

/* GOOD: Use proper types */
void good_function(size_t count) {
    uint32_t* buf = malloc(count * sizeof(uint32_t));
    /* Use size_t for memory sizes, proper fixed-width for API */
}

/**
 * Pointer to integer conversion — use intptr_t/uintptr_t.
 */
void pointer_conversion(void* ptr) {
    /* On Windows x64, (int)ptr truncates the pointer */
    intptr_t i = (intptr_t)ptr;  /* Safe on all platforms */
    void* p2 = (void*)i;         /* Round-trip safe */
}

/**
 * Size printing — use correct format specifiers.
 */
#include <inttypes.h>

void print_sizes(size_t s, int64_t big) {
    /* Use PRIuPTR, PRId64, etc. for portable printing */
    printf("size=%zu, ptr=%" PRIuPTR ", i64=%" PRId64 "\n",
           s, (uintptr_t)NULL, big);
}
```

## Byte Order (Endianness)

### Runtime Detection

```c
/**
 * @file endian.h
 * @brief Byte order detection and handling.
 */

#ifndef ENDIAN_H
#define ENDIAN_H

#include <stdint.h>
#include <stdbool.h>

/**
 * Detect byte order at compile time when possible.
 */
#if defined(__BYTE_ORDER__)
    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        #define IS_LITTLE_ENDIAN 1
        #define IS_BIG_ENDIAN 0
    #elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        #define IS_LITTLE_ENDIAN 0
        #define IS_BIG_ENDIAN 1
    #endif
#elif defined(__LITTLE_ENDIAN__) || defined(_MIPSEL) || defined(__MIPSEL)
    #define IS_LITTLE_ENDIAN 1
    #define IS_BIG_ENDIAN 0
#elif defined(__BIG_ENDIAN__) || defined(_MIPSEB) || defined(__MIPSEB)
    #define IS_LITTLE_ENDIAN 0
    #define IS_BIG_ENDIAN 1
#else
    /* Runtime detection needed */
    #define IS_LITTLE_ENDIAN 0  /* Unknown */
    #define IS_BIG_ENDIAN 0     /* Unknown */
#endif

/**
 * Runtime detection function.
 */
static inline bool detect_little_endian(void) {
    const uint32_t test = 0x01020304;
    const unsigned char* bytes = (const unsigned char*)&test;
    return bytes[0] == 0x04;  /* LSB at lowest address */
}

/**
 * Byte swapping functions.
 */
static inline uint16_t byte_swap16(uint16_t x) {
    return (x << 8) | (x >> 8);
}

static inline uint32_t byte_swap32(uint32_t x) {
    return ((x & 0x000000FF) << 24) |
           ((x & 0x0000FF00) <<  8) |
           ((x & 0x00FF0000) >>  8) |
           ((x & 0xFF000000) >> 24);
}

static inline uint64_t byte_swap64(uint64_t x) {
    return ((x & 0x00000000000000FFULL) << 56) |
           ((x & 0x000000000000FF00ULL) << 40) |
           ((x & 0x0000000000FF0000ULL) << 24) |
           ((x & 0x00000000FF000000ULL) <<  8) |
           ((x & 0x000000FF00000000ULL) >>  8) |
           ((x & 0x0000FF0000000000ULL) >> 24) |
           ((x & 0x00FF000000000000ULL) >> 40) |
           ((x & 0xFF00000000000000ULL) >> 56);
}

/**
 * Convert between big-endian and host byte order.
 */
#if IS_LITTLE_ENDIAN
    #define BE_TO_HOST16(x) byte_swap16(x)
    #define HOST_TO_BE16(x) byte_swap16(x)
    #define BE_TO_HOST32(x) byte_swap32(x)
    #define HOST_TO_BE32(x) byte_swap32(x)
    #define BE_TO_HOST64(x) byte_swap64(x)
    #define HOST_TO_BE64(x) byte_swap64(x)
#else
    /* Big-endian host: no conversion needed */
    #define BE_TO_HOST16(x) (x)
    #define HOST_TO_BE16(x) (x)
    #define BE_TO_HOST32(x) (x)
    #define HOST_TO_BE32(x) (x)
    #define BE_TO_HOST64(x) (x)
    #define HOST_TO_BE64(x) (x)
#endif

/**
 * Read big-endian value from byte buffer.
 */
static inline uint32_t read_be32(const uint8_t* buf) {
    return ((uint32_t)buf[0] << 24) |
           ((uint32_t)buf[1] << 16) |
           ((uint32_t)buf[2] <<  8) |
           ((uint32_t)buf[3] <<  0);
}

static inline void write_be32(uint8_t* buf, uint32_t val) {
    buf[0] = (uint8_t)(val >> 24);
    buf[1] = (uint8_t)(val >> 16);
    buf[2] = (uint8_t)(val >>  8);
    buf[3] = (uint8_t)(val >>  0);
}

#endif /* ENDIAN_H */
```

## Portability Checklist Per Platform

### Linux

```c
/**
 * Linux-specific considerations:
 *
 * - POSIX-compliant (use POSIX functions when available)
 * - GCC/Clang usually available
 * - Standard directories: /tmp, /var, ~/.config
 * - Use getenv("HOME") for home directory
 * - Signal numbers: standard POSIX
 * - File paths: /proc filesystem for system info
 */

/* Linux path handling */
#include <limits.h>
#include <unistd.h>

char* get_config_path(void) {
    const char* xdg = getenv("XDG_CONFIG_HOME");
    if (xdg && xdg[0]) {
        return concat_path(xdg, "myapp.conf");
    }
    return concat_path(getenv("HOME"), ".config/myapp.conf");
}

/* Linux-specific: use GNU extensions if available */
#ifdef __GNU__
    #define HAS_GNU_EXTENSIONS 1
#endif
```

### macOS

```c
/**
 * macOS-specific considerations:
 *
 * - BSD-based, most Linux patterns apply
 * - Xcode may use libc (not glibc)
 * - Framework-style headers (#include <Foundation/Foundation.h>)
 * - Homebrew installed in /usr/local or /opt/homebrew
 * - Default stack size is larger than Linux
 */

/* Darwin-specific */
#if defined(__APPLE__) && defined(__MACH__)
    #include <mach-o/dyld.h>

    /* Get executable path */
    char* get_executable_path(void) {
        char path[PATH_MAX];
        uint32_t size = sizeof(path);
        _NSGetExecutablePath(path, &size);
        return strdup(path);
    }
#endif

/* macOS network APIs are BSD-compliant */
#include <sys/socket.h>
#include <netinet/in.h>
/* Same as Linux */
```

### Windows

```c
/**
 * Windows-specific considerations:
 *
 * - Not POSIX-compliant (no fork, different socket API)
 * - MSVC or MinGW-w64 compiler
 * - Directories: %APPDATA%, %LOCALAPPDATA%, %TEMP%
 * - Path separator is \\, not /
 * - DLL main() instead of shared library constructors
 * - Different calling convention for exported functions
 */

/* Windows path handling */
#ifdef PLATFORM_WINDOWS
    #include <windows.h>
    #include <shlobj.h>

    char* get_config_path(void) {
        char* path = NULL;
        if (SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, path) == S_OK) {
            return concat_path(path, "myapp.conf");
        }
        return "myapp.conf";  /* Fallback to current directory */
    }

    /* Path separator helper */
    #define PATH_SEPARATOR "\\"
    #define PATH_SEPARATOR_CHAR '\\'
#else
    #define PATH_SEPARATOR "/"
    #define PATH_SEPARATOR_CHAR '/'
#endif

/**
 * Windows DLL export macro.
 */
#ifdef PLATFORM_WINDOWS
    #ifdef BUILDING_DLL
        #define DLL_EXPORT __declspec(dllexport)
    #else
        #define DLL_EXPORT __declspec(dllimport)
    #endif
#else
    #define DLL_EXPORT
#endif

/**
 * Windows calling convention.
 */
#ifdef PLATFORM_WINDOWS
    #define CALLING_CONVENTION __cdecl
#else
    #define CALLING_CONVENTION
#endif
```

### Embedded Systems

```c
/**
 * Embedded-specific considerations:
 *
 * - No standard library (or minimal stub)
 * - No OS features (no files, no processes)
 * - Direct hardware access
 * - Limited stack and memory
 * - May need custom memory layout
 */

/* For embedded, use -ffreestanding and provide own headers */
#ifdef PLATFORM_EMBEDDED
    /* No standard library */
    #define NO_MALLOC 1

    /* Use linker-defined symbols for memory layout */
    extern uint32_t _sidata[];
    extern uint32_t _sdata[];
    extern uint32_t _edata[];
    extern uint32_t _sbss[];
    extern uint32_t _ebss[];
    extern uint32_t _estack[];
#endif
```

## Cross-Platform Build Patterns

### Conditional Compilation

```c
/**
 * @file platform_utils.h
 * @brief Cross-platform utility macros.
 */

#ifndef PLATFORM_UTILS_H
#define PLATFORM_UTILS_H

/* Path utilities */
#ifdef PLATFORM_WINDOWS
    #define PATH_JOIN(a, b) a "\\" b
    #define PATH_EXISTS(p) GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES
#else
    #define PATH_JOIN(a, b) a "/" b
    #include <unistd.h>
    #define PATH_EXISTS(p) access(p, F_OK) == 0
#endif

/* File operations */
#ifdef PLATFORM_WINDOWS
    #include <stdio.h>
    typedef FILE* FileHandle;
    #define FILE_OPEN_MODE "rb"
#else
    typedef int FileHandle;
    #define FILE_OPEN_MODE "rb"
#endif

/* Thread and synchronization */
#ifdef PLATFORM_WINDOWS
    #include <windows.h>
    typedef HANDLE ThreadHandle;
    typedef CRITICAL_SECTION Mutex;
    #define mutex_init(m) InitializeCriticalSection(m)
    #define mutex_lock(m) EnterCriticalSection(m)
    #define mutex_unlock(m) LeaveCriticalSection(m)
    #define mutex_destroy(m) DeleteCriticalSection(m)
#else
    #include <pthread.h>
    typedef pthread_t ThreadHandle;
    typedef pthread_mutex_t Mutex;
    #define mutex_init(m) pthread_mutex_init(m, NULL)
    #define mutex_lock(m) pthread_mutex_lock(m)
    #define mutex_unlock(m) pthread_mutex_unlock(m)
    #define mutex_destroy(m) pthread_mutex_destroy(m)
#endif

/* Sleep functions */
#ifdef PLATFORM_WINDOWS
    #include <synchapi.h>
    #define sleep_ms(ms) Sleep(ms)
#else
    #include <unistd.h>
    #define sleep_ms(ms) usleep((ms) * 1000)
#endif

#endif /* PLATFORM_UTILS_H */
```

## Checklist

- [ ] `stdint.h` used for all integer types (not `int`, `long` for sizes)
- [ ] `size_t` used for array indices and memory sizes
- [ ] `intptr_t`/`uintptr_t` used for pointer/integer conversion
- [ ] `PRI*` format macros from `<inttypes.h>` used for `printf`
- [ ] Compiler detected before using compiler-specific features
- [ ] Platform detected before using platform-specific features
- [ ] Endianness handled explicitly in network/protocol code
- [ ] Path separators handled per platform
- [ ] Thread/mutex abstractions used for cross-platform threading
- [ ] Build system can target multiple platforms (CMake toolchain files)
- [ ] Conditional compilation isolated in dedicated headers
- [ ] All platform-specific code compiles on all target platforms

## Example Prompt Snippets

**Creating a cross-platform library:**
```
Create a cross-platform library at /projects/serial/
- Support Linux, macOS, and Windows
- Use stdint.h types throughout
- Abstract platform differences in platform.h
- Handle both little and big endian systems
- Test compilation on Linux (GCC) and macOS (Clang)
```

**Adding Windows support:**
```
Add Windows support to /projects/network/
- Replace POSIX socket calls with abstraction layer
- Add Windows-compatible threading
- Use CreateFile, not fopen for serial ports
- Test with MinGW-w64 cross-compiler
```

**Fixing portability issues:**
```
Fix portability issues in /projects/crypto/
- Replace all long types with int64_t or size_t
- Add format specifier fixes for int64_t
- Handle Windows LLP64 model
- Test with -std=c17 on all platforms
```