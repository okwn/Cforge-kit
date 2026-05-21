# Playbook: Port Linux C/C++ to Windows

## Context
Porting an existing Linux C/C++ project to Windows.

## Assumptions
- Linux/Unix source code (GCC or Clang)
- CMake build system
- May use POSIX APIs that need Windows equivalents

## Steps

### 1. Cross-Platform Analysis
```
cfk portability-matrix --language cpp
cfk inspect-project --path /path/to/project
```

### 2. Identify POSIX Dependencies

Common POSIX APIs that need Windows equivalents:
- `getopt.h` → Use getopt from compat layer
- `unistd.h` → Windows equivalents in `<io.h>` and `<process.h>`
- `pthread.h` → Use Windows threads or pthreads-win32
- `sys/time.h` → Use `<windows.h>` equivalent

### 3. CMake Toolchain for Windows

#### Option A: MinGW-w64
```cmake
# CMakeLists.txt - MinGW compatible
if(MINGW)
    add_compile_options(-Wall -Wextra)
    add_link_options(-static)
endif()
```

#### Option B: MSVC
```cmake
# CMakeLists.txt - MSVC compatible
if(MSVC)
    add_compile_options(/W4 /permissive- /WX)
    # Disable POSIX deprecation warnings
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()
```

### 4. Handle Path Separators
```cpp
// Use cross-platform path handling
#ifdef _WIN32
    constexpr char PATH_SEP = '\\';
    #define realpath(N, R) _fullpath(R, N, PATH_MAX)
#else
    constexpr char PATH_SEP = '/';
#endif

// Or use std::filesystem (C++17)
#include <filesystem>
namespace fs = std::filesystem;
```

### 5. Threading Abstraction

#### Option A: std::thread (Cross-platform)
```cpp
#include <thread>
#include <mutex>

std::mutex mtx;
std::thread worker([&]() {
    std::lock_guard<std::mutex> lock(mtx);
    // work
});
worker.join();
```

#### Option B: Portable threading layer
```c
// commonthread.h
#ifdef _WIN32
    #include <windows.h>
    typedef HANDLE thread_t;
    typedef CRITICAL_SECTION mutex_t;
#else
    #include <pthread.h>
    typedef pthread_t thread_t;
    typedef pthread_mutex_t mutex_t;
#endif
```

### 6. File I/O Cross-Platform
```cpp
#include <cstdio>

// Binary mode for cross-platform file I/O
FILE* open_file(const char* path, const char* mode) {
#ifdef _WIN32
    // Add 'b' for binary mode on Windows
    char bin_mode[8];
    snprintf(bin_mode, sizeof(bin_mode), "%sb", mode);
    return fopen(path, bin_mode);
#else
    return fopen(path, mode);
#endif
}
```

### 7. Network Socket Abstraction
```cpp
// Cross-platform sockets
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef int socklen_t;
    #define CLOSE_SOCKET closesocket
#else
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <unistd.h>
    #define CLOSE_SOCKET close
#endif
```

### 8. CI Configuration

#### GitHub Actions for Windows
```yaml
jobs:
  windows:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - name: Configure (MSVC)
        run: cmake -B build -G "Visual Studio 17 2022"
      - name: Build
        run: cmake --build build --config Release
      - name: Test
        run: ctest -C Release --output-on-failure

  mingw:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - name: Configure (MinGW)
        run: cmake -B build -G "MinGW Makefiles"
      - name: Build
        run: cmake --build build
      - name: Test
        run: ctest --output-on-failure
```

### 9. Common Porting Issues

#### getopt() on Windows
```c
// Use compat/getopt.c or getopt from MSYS2/MinGW
#ifdef _WIN32
#include "compat/getopt.h"
#endif
```

#### setenv() on Windows
```c
int set_env_var(const char* name, const char* value, int overwrite) {
#ifdef _WIN32
    return _putenv_s(name, value) == 0 ? 0 : -1;
#else
    return setenv(name, value, overwrite);
#endif
}
```

### 10. Testing on Windows
```bash
# PowerShell commands
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
ctest -C Debug --output-on-failure

# Run with sanitizers
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON
```

## Cross-Platform Checklist
- [ ] Path separators abstracted
- [ ] Binary mode for file I/O
- [ ] Threading abstracted (std::thread recommended)
- [ ] Network sockets wrapped
- [ ] getopt() available on Windows
- [ ] Environment variables abstracted
- [ ] Build succeeds with MinGW
- [ ] Build succeeds with MSVC
- [ ] Tests pass on Windows