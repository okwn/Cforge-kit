# Windows Installation Guide

Setup instructions for C++ development on Windows using Visual Studio, CMake, and package managers.

## Table of Contents

- [Visual Studio](#visual-studio)
- [CMake](#cmake)
- [Ninja](#ninja)
- [Conan](#conan)
- [vcpkg](#vcpkg)
- [Clang](#clang)
- [MSVC Specific Notes](#msvc-specific-notes)
- [IDE Setup](#ide-setup)
- [Verification](#verification)

## Visual Studio

### Option 1: Visual Studio Community (Full IDE)

Download from https://visualstudio.microsoft.com/downloads/

During installation, select:
- **Workloads**: "Desktop development with C++"
- **Individual Components**:
  - Windows SDK
  - MSVC v143 (latest)
  - C++ CMake tools
  - Git for Windows

### Option 2: Visual Studio Build Tools (Command Line Only)

For CI/CD or minimal installations:

1. Download Visual Studio Build Tools from https://visualstudio.microsoft.com/downloads/
2. Select "Download Build Tools"
3. During installation, select:
   - **Workloads**: "C++ build tools"
   - **Individual Components**:
     - MSVC v143
     - Windows SDK
     - C++ CMake tools for Windows

### Verify Installation

```powershell
# In Developer Command Prompt or PowerShell
cl.exe
cmake --version
msbuild -version
```

## CMake

### Option 1: Official Installer (Recommended)

1. Download from https://cmake.org/download/
2. Run the installer
3. Select "Add CMake to system PATH for all users"
4. Verify: `cmake --version`

### Option 2: Winget

```powershell
winget install CMake.CMake
```

### Option 3: Chocolatey

```powershell
choco install cmake -y
```

### Option 4: pip

```powershell
pip install cmake
```

## Ninja

### Install via Chocolatey

```powershell
choco install ninja -y
```

### Install via Winget

```powershell
winget install Ninja.Ninja
```

### Verify

```powershell
ninja --version
```

## Conan

### Option 1: pip (Recommended)

```powershell
pip install conan
```

### Option 2: Official Installer

Download from https://docs.conan.io/en/latest/installation.html

### Option 3: Chocolatey

```powershell
choco install conan -y
```

### Verify

```powershell
conan --version
```

### Initial Configuration

```powershell
# Detect default profile
conan profile detect

# List profiles
conan profile list
```

## vcpkg

### Installation

```powershell
# Clone the repository
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg

# Run bootstrap script
.\bootstrap-vcpkg.ps1

# Integrate with Visual Studio (run as Administrator)
.\vcpkg integrate install

# Or for user-local integration (no Admin required)
.\vcpkg integrate powershell
```

### Usage

```powershell
# Install libraries
.\vcpkg install nlohmann-json:x64-windows spdlog:x64-windows

# Or use manifest mode
# Create vcpkg.json in your project root
```

### Manifest Mode Example

```powershell
# Create vcpkg.json
@"
{
    "dependencies": [
        "nlohmann-json",
        "spdlog"
    ]
}
"@ | Out-File -FilePath vcpkg.json -Encoding UTF8

# Configure with CMake
cmake -B build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake
```

## Clang

### Option 1: LLVM Official Binaries

1. Download from https://releases.llvm.org/
2. Select "Download LLVM for Windows"
3. Run installer, select "Add to PATH"

### Option 2: Chocolatey

```powershell
choco install llvm -y
```

### Option 3: Winget

```powershell
winget install LLVM.LLVM
```

### Verify

```powershell
clang++ --version
clang --version
```

### CMake with Clang

```powershell
# Configure using Clang as the compiler
cmake -B build -G Ninja `
      -DCMAKE_C_COMPILER=clang-cl.exe `
      -DCMAKE_CXX_COMPILER=clang-cl.exe `
      -DCMAKE_BUILD_TYPE=Release
```

## MSVC Specific Notes

### Compiler Flags Reference

| Flag | Description | Default |
|------|-------------|---------|
| `/W4` | Warning level 4 (all reasonable warnings) | ON |
| `/W3` | Warning level 3 | |
| `/permissive-` | Enable strict conformance mode | OFF |
| `/Zc:wchar_t` | wchar_t is a native type, not typedef | ON |
| `/utf-8` | Source and execution character set is UTF-8 | OFF |
| `/std:c++20` | C++20 standard (or c++latest) | ON |

### Recommended Settings

```cmake
# In CMakeLists.txt
add_compile_options(/W4 /permissive- /Zc:wchar_t /utf-8)
```

### Strict Conformance Mode

`/permissive-` enables strict conformance mode, which disables many Microsoft extensions. Essential for portable C++.

### String Concatenation with `/Zc:wchar_t`

When `/Zc:wchar_t` is enabled:
- `wchar_t` is a distinct type (12 bytes on Windows)
- String literals have type `const wchar_t[]`
- Use `L"hello"` for wide strings

Without `/Zc:wchar_t`:
- `wchar_t` is a typedef to `unsigned short`
- String literals have type `const unsigned short[]`

### Runtime Library Options

| Flag | Runtime | Notes |
|------|---------|-------|
| `/MD` | DLL, multi-threaded | Default |
| `/MDd` | DLL, debug, multi-threaded | |
| `/MT` | Static, multi-threaded | |
| `/MTd` | Static, debug, multi-threaded | |

For static linking (reduces dependencies):

```powershell
cmake -B build -DCMAKE_CXX_FLAGS="/MT"
```

### Precompiled Headers

MSVC uses precompiled headers by default. CMake enables them automatically.

```cmake
# Disable precompiled headers if needed
add_compile_options(/Y-) /Yc-
```

## IDE Setup

### Visual Studio

Visual Studio has native CMake support since 2017.

1. File > Open Folder > Select your CMake project
2. CMake will auto-detect presets from CMakePresets.json
3. Select configuration from dropdown
4. Build with Ctrl+B

### VSCode with CMake Tools

#### Install Extensions

```powershell
code --install-extension ms-vscode.cmake-tools
code --install-extension ms-vscode.cpptools
```

#### Configuration

```json
{
    "cmake.configureOnOpen": true,
    "cmake.toolsSidekick": "Visual Studio Build Tools",
    "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools"
}
```

#### Select Kit

1. Press F1 and type "CMake: Select a Kit"
2. Choose MSVC, Clang, or Ninja + GCC

### Visual Studio Code with Clang

For better C++20 support, use Clang with VSCode:

```json
{
    "C_Cpp.default.compilerPath": "C:/Program Files/LLVM/bin/clang++.exe",
    "C_Cpp.default.cppStandard": "c++20",
    "C_Cpp.intelliSenseEngine": "clangd"
}
```

## Verification

### Developer Command Prompt Setup

Open "x64 Native Tools Command Prompt for VS" from the Start menu, or run:

```powershell
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
```

### Quick Command Reference

```powershell
# In Developer Command Prompt
cl.exe
cmake --version
ninja --version
git --version
conan --version
.\vcpkg version
```

### C++20 Feature Test

```powershell
# Create test file
@"
#include <concepts>
#include <ranges>
#include <span>
int main() {
    static_assert(std::integral<int>);
    return 0;
}
"@ | Out-File -FilePath test.cpp -Encoding UTF8

# Compile with MSVC
cl /std:c++20 /W4 test.cpp
.\test.exe

# Compile with Clang
clang++ -std=c++20 -o test-clang.exe test.cpp
.\test-clang.exe
```

### CMake Build Test

```powershell
# Create minimal project
New-Item -ItemType Directory -Path testproject
Set-Location testproject
@"
cmake_minimum_required(VERSION 3.21)
project(test CXX)
add_executable(hello main.cpp)
"@ | Out-File -FilePath CMakeLists.txt -Encoding UTF8
@"
#include <iostream>
int main() { std::cout << "Hello Windows" << std::endl; }
"@ | Out-File -FilePath main.cpp -Encoding UTF8

# Configure and build
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\hello.exe
```

### Conan Dependency Test

```powershell
cd testproject
conan install .. --build=missing
```

## Troubleshooting

### "cl.exe is not recognized"

1. Open "x64 Native Tools Command Prompt for VS"
2. Run `where cl.exe` to verify path

### CMake Generator Issues

Use "Ninja" generator for best compatibility:

```powershell
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
```

Or use "Visual Studio 17 2022" for native IDE integration:

```powershell
cmake -G "Visual Studio 17 2022" -A x64 -B build
```

### Conan Remote Authentication

```powershell
conan remote login <remote_name> <username>
conan user -p <password> -r <remote_name> <username>
```

### vcpkg Triplet Selection

Common triplets on Windows:

```powershell
# x64 dynamic (default)
.\vcpkg install package:x64-windows

# x64 static (requires /MT)
.\vcpkg install package:x64-windows-static

# x86
.\vcpkg install package:x86-windows
```

### Long Path Support

Windows has a 260 character path limit. Enable long paths:

```powershell
# System-wide (requires Admin)
New-ItemProperty -Path "HKLM:\SYSTEM\CurrentControlSet\Control\FileSystem" -Name "LongPathsEnabled" -Value 1 -PropertyType DWORD -Force
```

Or in CMake 3.19+:

```cmake
set(CMAKE_SYSTEM_PATH 260)
```