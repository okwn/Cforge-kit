# Linux Installation Guide

Complete setup instructions for C++ development on Linux (Debian/Ubuntu, Fedora, Arch).

## Table of Contents

- [Build Essentials](#build-essentials)
- [CMake](#cmake)
- [Git](#git)
- [Clang](#clang)
- [Conan](#conan)
- [vcpkg](#vcpkg)
- [Ninja](#ninja)
- [IDE Setup](#ide-setup)
- [System Dependencies](#system-dependencies)
- [Verification](#verification)

## Build Essentials

### Debian/Ubuntu

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config
```

### Fedora

```bash
sudo dnf install @development-tools cmake ninja-build
```

### Arch Linux

```bash
sudo pacman -S base-devel cmake ninja
```

### Verify Installation

```bash
gcc --version
g++ --version
cmake --version
ninja --version
```

## CMake

Most distribution packages include CMake 3.21+, but for the latest features, use the official installer:

```bash
# Download the latest CMake binary
wget https://github.com/Kitware/CMake/releases/download/v3.28.0/cmake-3.28.0-linux-x86_64.sh
chmod +x cmake-3.28.0-linux-x86_64.sh
sudo ./cmake-3.28.0-linux-x86_64.sh --prefix=/usr/local --skip-license
rm cmake-3.28.0-linux-x86_64.sh

# Verify
cmake --version
```

Or via pip (recommended):

```bash
pip install --user cmake
export PATH="$HOME/.local/bin:$PATH"
```

## Git

```bash
# Debian/Ubuntu
sudo apt install git

# Verify
git --version
```

Configure:

```bash
git config --global user.name "Your Name"
git config --global user.email "you@example.com"
```

## Clang

Clang provides excellent C++20 support and is recommended over GCC for modern C++.

### Debian/Ubuntu

```bash
# Install LLVM 18 (latest stable)
wget https://apt.llvm.org/llvm.sh
chmod +x llvm.sh
sudo ./llvm.sh 18
rm llvm.sh

# Verify
clang++-18 --version
```

### Fedora

```bash
sudo dnf install clang
```

### Set as Default

```bash
export CC=clang-18
export CXX=clang++-18
```

### GCC vs Clang Comparison

| Feature | GCC | Clang |
|---------|-----|-------|
| C++20 support | GCC 11+ | Clang 16+ |
| Modules | GCC 14+ (limited) | Clang 16+ (good) |
| Concepts | GCC 10+ | Clang 16+ |
| Ranges | GCC 10+ | Clang 16+ |
| Coroutines | GCC 10+ | Clang 16+ |
| Build time | Slower | Faster |

## Conan

Conan is a decentralized package manager for C/C++.

### Install via pip (recommended)

```bash
pip install --user conan
export PATH="$HOME/.local/bin:$PATH"

# Verify
conan --version
```

### Install via official script

```bash
curl -Ls https://getconan.io | bash
```

### Initial Configuration

```bash
# Initialize Conan with default settings
conan profile detect

# List available profiles
conan profile list
```

### Example: Install Dependencies

```bash
# Create a new project with Conan
mkdir myproject && cd myproject
conan install .. --build=missing
```

## vcpkg

vcpkg is Microsoft's C++ library manager.

### Installation

```bash
# Clone the repository
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg

# Run the bootstrap script
./bootstrap-vcpkg.sh

# Integrate globally (requires sudo on Linux)
sudo ./vcpkg integrate install

# Verify
./vcpkg version
```

### Usage

```bash
# Install libraries
./vcpkg install nlohmann-json spdlog

# Create a manifest file
cat > vcpkg.json << 'EOF'
{
    "dependencies": [
        "nlohmann-json",
        "spdlog"
    ]
}
EOF

# Build with manifest mode
cmake -B build -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake
```

## Ninja

Ninja is a fast build system that works great with CMake.

### Install

```bash
# Debian/Ubuntu
sudo apt install ninja-build

# Fedora
sudo dnf install ninja-build

# Or via pip
pip install ninja
```

### Verify

```bash
ninja --version
```

### CMake with Ninja

```bash
cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
ninja -C build
```

## IDE Setup

### VSCode

#### Required Extensions

- **CMake** (ms-vscode.cmake-tools) - CMake language support and debugging
- **C/C++** (ms-vscode.cpptools) - IntelliSense and code navigation
- **Clang-Format** (xaver.clang-format) - Code formatting
- **Clang-Tidy** (notskm.clang-tidy) - Static analysis

#### Install from command line

```bash
code --install-extension ms-vscode.cmake-tools
code --install-extension ms-vscode.cpptools
code --install-extension xaver.clang-format
code --install-extension notskm.clang-tidy
```

#### CMake Tools Configuration

```json
{
    "cmake.configureOnOpen": true,
    "cmake.configureSettings": {
        "CMAKE_BUILD_TYPE": "Debug"
    },
    "C_Cpp.defaultConfiguration": {
        "compilerPath": "/usr/bin/clang++-18",
        "cppStandard": "c++20"
    }
}
```

### CLion

JetBrains CLion has built-in CMake support and native C++20 features.

- File > Settings > Build > CMake
- Set toolchain to Clang or GCC
- Enable C++20 in CMake options

## System Dependencies

### Common Libraries

For packages that require system libraries:

```bash
# Debian/Ubuntu
sudo apt install \
    libssl-dev \
    libcurl4-openssl-dev \
    libncurses-dev \
    libreadline-dev \
    zlib1g-dev \
    libbz2-dev \
    libsqlite3-dev \
    libboost-all-dev
```

### OpenSSL

```bash
sudo apt install libssl-dev
```

### Protocol Buffers

```bash
sudo apt install protobuf-compiler libprotobuf-dev
```

### MPI (for parallel computing)

```bash
# Debian/Ubuntu
sudo apt install libopenmpi-dev openmpi-bin
```

## Verification

### Quick Command Reference

```bash
# Verify all tools
echo "=== GCC ===" && gcc --version | head -1
echo "=== G++ ===" && g++ --version | head -1
echo "=== Clang ===" && clang++-18 --version | head -1
echo "=== CMake ===" && cmake --version | head -1
echo "=== Ninja ===" && ninja --version | head -1
echo "=== Git ===" && git --version | head -1
echo "=== Conan ===" && conan --version | head -1
```

### CMake Configuration Test

```bash
# Create a minimal CMake project
mkdir -p /tmp/cmake-test && cd /tmp/cmake-test
cat > CMakeLists.txt << 'EOF'
cmake_minimum_required(VERSION 3.21)
project(test CXX)
add_executable(hello src/main.cpp)
EOF

mkdir src && cat > src/main.cpp << 'EOF'
#include <iostream>
int main() { std::cout << "Hello" << std::endl; }
EOF

cmake -G Ninja -B build
cmake --build build
./build/hello
```

### C++20 Feature Test

```bash
cat > /tmp/cpp20-test.cpp << 'EOF'
#include <concepts>
#include <ranges>
#include <span>
#include <format>

int main() {
    static_assert(std::integral<int>);
    std::format("C++20: {}", 42);
    return 0;
}
EOF

clang++-18 -std=c++20 -o /tmp/cpp20-test /tmp/cpp20-test.cpp && echo "C++20 features work"
```

## Troubleshooting

### Permission Denied Errors

```bash
# If pip install fails with permission error
pip install --user cmake

# Add to PATH in ~/.bashrc or ~/.zshrc
export PATH="$HOME/.local/bin:$PATH"
```

### Conan Authentication Issues

```bash
# Login to Conan remotes
conan remote login <remote_name> <username>

# Check existing remotes
conan remote list
```

### Clang Standard Library

```bash
# On older systems, Clang may need explicit stdlib setting
clang++-18 -std=c++20 -stdlib=libc++ your_file.cpp
# Or
clang++-18 -std=c++20 -stdlib=libstdc++ your_file.cpp
```