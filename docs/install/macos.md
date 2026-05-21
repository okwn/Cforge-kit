# macOS Installation Guide

Setup instructions for C++ development on macOS using Homebrew.

## Table of Contents

- [Xcode Command Line Tools](#xcode-command-line-tools)
- [Homebrew](#homebrew)
- [CMake](#cmake)
- [Clang](#clang)
- [Conan](#conan)
- [vcpkg](#vcpkg)
- [Ninja](#ninja)
- [Intel vs Apple Silicon](#intel-vs-apple-silicon)
- [IDE Setup](#ide-setup)
- [Verification](#verification)

## Xcode Command Line Tools

Required for all development on macOS. This provides the core toolchain.

```bash
# Install command line tools
xcode-select --install

# Verify installation
xcodebuild -version
```

If you already have Xcode installed, you can set the active developer directory:

```bash
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
```

## Homebrew

Homebrew is the package manager for macOS.

### Installation

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### Post-Installation Setup

For Apple Silicon (M1/M2/M3), add to your shell profile (~/.zshrc or ~/.bash_profile):

```bash
eval "$(/opt/homebrew/bin/brew shellenv)"  # Apple Silicon
# OR for Intel Macs:
eval "$(/usr/local/bin/brew shellenv)"
```

Then reload your shell:

```bash
source ~/.zshrc  # or source ~/.bash_profile
```

### Verify Installation

```bash
brew doctor
brew --version
```

## CMake

### Install via Homebrew (recommended)

```bash
brew install cmake
```

### Verify

```bash
cmake --version
```

### CMake GUI

Download from https://cmake.org/download/ if you prefer the graphical application.

### VSCode CMake Tools Integration

CMake Tools extension handles CMake preset detection automatically.

## Clang

macOS ships with Apple Clang, but it has some limitations compared to upstream LLVM.

### Apple Clang Limitations

| Feature | Apple Clang | Upstream LLVM Clang |
|---------|-------------|---------------------|
| C++20 | Partial (Xcode 13+) | Full (Clang 16+) |
| Modules | Limited | Full (Clang 16+) |
| Coroutines | No | Yes (Clang 16+) |
| Standard Library | libc++ (Apple) | libc++ or libstdc++ |

### Install Upstream Clang

For full C++20 support (recommended):

```bash
brew install llvm@18

# Add to PATH (add to ~/.zshrc)
export PATH="/opt/homebrew/opt/llvm@18/bin:$PATH"
export LDFLAGS="-L/opt/homebrew/opt/llvm@18/lib"
export CPPFLAGS="-I/opt/homebrew/opt/llvm@18/include"
```

### Check Clang Version

```bash
# Apple Clang
clang++ --version

# Upstream LLVM (after PATH update)
llvm@18/bin/clang++ --version
```

### Compiler Selection in CMake

```bash
# Use LLVM Clang 18
cmake -G Ninja -B build \
      -DCMAKE_C_COMPILER=/opt/homebrew/opt/llvm@18/bin/clang \
      -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm@18/bin/clang++ \
      -DCMAKE_BUILD_TYPE=Release
```

## Conan

### Install via pip (recommended)

```bash
pip3 install --user conan
export PATH="$HOME/Library/Python/3.11/bin:$PATH"
```

### Verify

```bash
conan --version
```

### Initial Configuration

```bash
conan profile detect
```

## vcpkg

### Installation

```bash
# Clone vcpkg
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg

# Bootstrap
./bootstrap-vcpkg.sh

# Integrate with macOS (does not require sudo for user-local)
./vcpkg integrate install
```

### Usage

```bash
# Install libraries
./vcpkg install nlohmann-json spdlog

# Or use manifest mode
cat > vcpkg.json << 'EOF'
{
    "dependencies": ["nlohmann-json", "spdlog"]
}
EOF

cmake -B build -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake
```

## Ninja

### Install via Homebrew

```bash
brew install ninja
```

### Verify

```bash
ninja --version
```

## Intel vs Apple Silicon

### Architecture Detection

```bash
# Check architecture
uname -m
# x86_64 = Intel
# arm64  = Apple Silicon (M1/M2/M3)
```

### Homebrew Location

| Architecture | Location | Prefix |
|--------------|----------|--------|
| Intel (x86_64) | /usr/local | /usr/local/Homebrew |
| Apple Silicon | /opt/homebrew | /opt/homebrew |

### Rosetta 2

Rosetta 2 allows running Intel binaries on Apple Silicon. It is automatically installed when you first run an Intel program.

```bash
# Check if Rosetta is installed
pgrep -q oahd && echo "Rosetta installed"
```

### Universal Binaries

Some packages offer universal builds for both architectures:

```bash
# Install a universal formula
brew install --universal package-name
```

### Cross-Compilation

```bash
# Build for Apple Silicon from Intel machine
cmake -G Ninja -B build \
      -DCMAKE_OSX_ARCHITECTURES=arm64

# Build for Intel from Apple Silicon machine
cmake -G Ninja -B build \
      -DCMAKE_OSX_ARCHITECTURES=x86_64
```

### Compiler Differences

| Aspect | Intel Mac | Apple Silicon |
|--------|-----------|---------------|
| Compiler | GCC/Clang | GCC/Clang (native) |
| Performance | Fast | Native fast |
| Rosetta 2 | N/A | Intel app translation |
| Homebrew | /usr/local | /opt/homebrew |

## IDE Setup

### VSCode

#### Install

```bash
brew install --cask visual-studio-code
```

#### Required Extensions

```bash
code --install-extension ms-vscode.cmake-tools
code --install-extension ms-vscode.cpptools
code --install-extension xaver.clang-format
```

#### Apple Silicon Considerations

Some extensions may require Rosetta 2:

```bash
# Install Rosetta for VSCode extensions
softwareupdate --install-rosetta
```

### Xcode

Xcode has native CMake support via CMake presets.

#### Open Project

```bash
# Generate an Xcode project from CMake
cmake -G Xcode -B build
open myproject.xcodeproj
```

#### Build from Command Line

```bash
xcodebuild -project myproject.xcodeproj -scheme myapp -configuration Debug build
```

### CLion

JetBrains CLion is available as a native Apple Silicon app.

```bash
brew install --cask clion
```

Configure toolchain:
- Settings > Build > Toolchains
- Select Apple Clang or LLVM
- Set C++ standard to C++20

## Verification

### Quick Command Reference

```bash
echo "=== Xcode ===" && xcodebuild -version | head -2
echo "=== Clang ===" && clang++ --version | head -1
echo "=== CMake ===" && cmake --version | head -1
echo "=== Ninja ===" && ninja --version | head -1
echo "=== Git ===" && git --version | head -1
echo "=== Brew ===" && brew --version | head -1
echo "=== Conan ===" && conan --version 2>/dev/null | head -1
```

### C++20 Feature Test

```bash
cat > /tmp/cpp20-test.cpp << 'EOF'
#include <concepts>
#include <ranges>
int main() {
    static_assert(std::integral<int>);
    return 0;
}
EOF

# Test with Apple Clang
clang++ -std=c++20 -o /tmp/cpp20-test /tmp/cpp20-test.cpp && echo "Apple Clang: C++20 works"

# Test with LLVM (if installed)
/opt/homebrew/opt/llvm@18/bin/clang++ -std=c++20 -o /tmp/cpp20-test /tmp/cpp20-test.cpp && echo "LLVM Clang: C++20 works"
```

### CMake Build Test

```bash
mkdir -p /tmp/cmake-test && cd /tmp/cmake-test
cat > CMakeLists.txt << 'EOF'
cmake_minimum_required(VERSION 3.21)
project(test CXX)
add_executable(hello src/main.cpp)
EOF

mkdir src && cat > src/main.cpp << 'EOF'
#include <iostream>
int main() { std::cout << "Hello macOS" << std::endl; }
EOF

cmake -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
ninja -C build
./build/hello
```

## Troubleshooting

### Command Line Tools Not Found

```bash
# Reset Xcode developer directory
sudo xcode-select --reset
```

### Homebrew Permission Issues

```bash
# Fix permissions on Homebrew directories
sudo chown -R $(whoami) /usr/local/Homebrew  # Intel
sudo chown -R $(whoami) /opt/homebrew         # Apple Silicon
```

### C++20 on Apple Clang

Apple Clang in Xcode 14/15 has limited C++20 features. For full support:

```bash
# Install LLVM Clang
brew install llvm@18

# Use in CMake
cmake -G Ninja -B build \
      -DCMAKE_CXX_COMPILER=/opt/homebrew/opt/llvm@18/bin/clang++
```

### vcpkg Bootstrap Issues on Apple Silicon

```bash
# Ensure Rosetta is installed
softwareupdate --install-rosetta

# Or use x86_64 architecture
arch -x86_64 /bin/bash ./bootstrap-vcpkg.sh
```