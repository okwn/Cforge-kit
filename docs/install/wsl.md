# WSL Setup Guide

Setup instructions for developing C++ projects in Windows Subsystem for Linux (WSL2).

## Table of Contents

- [WSL2 Installation](#wsl2-installation)
- [Ubuntu Setup](#ubuntu-setup)
- [CMake and Compilers](#cmake-and-compilers)
- [Conan](#conan)
- [vcpkg](#vcpkg)
- [VSCode Remote Development](#vscode-remote-development)
- [Performance Notes](#performance-notes)
- [CMake for Windows Targets](#cmake-for-windows-targets)
- [Docker in WSL](#docker-in-wsl)

## WSL2 Installation

### Enable WSL2

Open PowerShell as Administrator and run:

```powershell
wsl --install
```

### Restart and Configure

1. Restart your computer
2. Ubuntu will launch automatically
3. Create your username and password

### Verify WSL Version

```powershell
# Check WSL version
wsl -l -v

# Ensure Ubuntu is using WSL2
wsl --set-version Ubuntu 2
```

### Update WSL Kernel

For latest features, update the WSL kernel:

```powershell
wsl --update
```

## Ubuntu Setup

### Update Package Lists

```bash
sudo apt update
sudo apt upgrade -y
```

### Install Build Essentials

```bash
sudo apt install build-essential cmake ninja-build pkg-config git
```

### Install Clang (Recommended)

```bash
wget https://apt.llvm.org/llvm.sh
chmod +x llvm.sh
sudo ./llvm.sh 18
rm llvm.sh

# Set as default compiler
export CC=clang-18
export CXX=clang++-18
```

Add to ~/.bashrc for persistence:

```bash
echo 'export CC=clang-18' >> ~/.bashrc
echo 'export CXX=clang++-18' >> ~/.bashrc
```

## CMake and Compilers

### System CMake

```bash
sudo apt install cmake
cmake --version
```

### GCC

```bash
sudo apt install gcc-18 g++-18
update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-18 100
update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-18 100
```

### Clang

```bash
sudo apt install clang-18
```

### Multiple Compiler Versions

Use update-alternatives to switch between GCC versions:

```bash
# List available GCC versions
ls /usr/bin/gcc-*

# Switch GCC version
sudo update-alternatives --config gcc
sudo update-alternatives --config g++
```

## Conan

### Install via pip

```bash
pip install --user conan
export PATH="$HOME/.local/bin:$PATH"
```

### Verify

```bash
conan --version
```

### Configure Default Profile

```bash
conan profile detect
```

### Windows Host Cross-Compilation

For building Windows executables from WSL:

```bash
# Install MinGW for cross-compilation
sudo apt install mingw-w64

# Conan profile for Windows cross-compilation
conan profile new windows-x86_64 --detect
conan profile update settings.os_family=Windows windows-x86_64
conan profile update settings.compiler=clang windows-x86_64
conan profile update settings.compiler.version=18 windows-x86_64
conan profile update settings.arch=x86_64 windows-x86_64
conan profile update settings.compiler.libcxx=libstdc++ windows-x86_64
```

## vcpkg

### Installation

```bash
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh

# Add to PATH
echo 'export PATH="$HOME/vcpkg:$PATH"' >> ~/.bashrc
```

### Usage

```bash
# Install libraries
./vcpkg install nlohmann-json:x64-linux spdlog:x64-linux

# Or use manifest mode
# Create vcpkg.json in your project
```

### Windows Target from WSL

For building Windows executables using vcpkg from WSL:

```bash
# Install vcpkg dependencies for Windows
./vcpkg install nlohmann-json:x64-windows

# Cross-compile using CMake
cmake -B build -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake \
      -DVCPKG_TARGET_TRIPLET=x64-windows
```

## VSCode Remote Development

### Install VSCode Extensions

In VSCode (on Windows):

1. Install **Remote - WSL** extension (ms-vscode-remote.remote-wsl)
2. Install **C/C++** extension (ms-vscode.cpptools)

### Connect to WSL

```bash
# From WSL terminal, open VSCode
code .

# Or from Windows, click "Reopen in WSL" in the Remote Explorer
```

### Recommended Extensions for WSL

```bash
# Install in VSCode (Windows side)
code --install-extension ms-vscode.cmake-tools
code --install-extension ms-vscode.cpptools
code --install-extension xaver.clang-format
code --install-extension ms-vscode.remote-containers
```

### CMake Tools Configuration

In VSCode settings (JSON):

```json
{
    "cmake.configureOnOpen": true,
    "cmake.statusbar.visibility": "hidden",
    "cmake.hideSystemVariables": false,
    "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools"
}
```

### Configure Presets

CMake Presets work automatically in VSCode with the CMake Tools extension.

### Known Issues

- **Path length**: Windows paths accessed from WSL can have issues. Use `/mnt/c/` prefix.
- **Line endings**: WSL uses LF. Ensure Git is configured: `git config --global core.autocrlf input`

## Performance Notes

### WSL2 File System Performance

WSL2 has significantly better file system performance than WSL1, but there are considerations:

| Access Pattern | Performance | Recommendation |
|---------------|--------------|----------------|
| Linux files in WSL | Fast | Work in ~/ directly |
| Windows files from WSL | Slow | Use /mnt/c/project only when necessary |
| Windows files from Windows | Normal | Open project in Windows |

### Best Practices

1. **Keep source code in WSL** for best performance
   - Path: `~/projects/myapp`
   - Open from WSL: `code ~/projects/myapp`

2. **Avoid /mnt/c for source code**
   - Building in /mnt/c/ can be 10x slower
   - If you must share, use a symbolic link

3. **Use symbolic links for shared resources**

```bash
# Create a fast workspace in WSL home
mkdir -p ~/workspace
ln -s /mnt/c/projects/myproject ~/workspace/myproject
cd ~/workspace/myproject
```

### Build Cache

Place build artifacts on the Linux file system for speed:

```bash
# GOOD: Build in WSL
cmake -B build -S .
cmake --build build

# SLOW: Building to Windows path
cmake -B /mnt/c/build -S .
```

## CMake for Windows Targets

### Cross-Compilation Setup

For building Windows executables from WSL:

### Method 1: MinGW Cross-Compilation

```bash
# Install MinGW
sudo apt install mingw-w64

# Create CMake toolchain file: toolchain-w64-mingw.cmake
cat > ~/toolchain-w64-mingw.cmake << 'EOF'
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)

# Search for programs in the build host directories
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
EOF

# Build for Windows
cmake -B build-win -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE=~/toolchain-w64-mingw.cmake \
      -DCMAKE_BUILD_TYPE=Release
ninja -C build-win
```

### Method 2: Clang for Windows (llvm-mingw)

```bash
# Install llvm-mingw
sudo apt install clang

# Or download from https://github.com/mstdong/llvm-mingw/releases
# Extract and add to PATH

# Create toolchain
cat > ~/toolchain-llvm-mingw.cmake << 'EOF'
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-clang)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-clang++)
set(CMAKE_RC_COMPILER llvm-rc)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
EOF
```

### Method 3: Conan for Windows Cross-Compilation

```bash
# Install conan
pip install --user conan

# Create Windows profile
conan profile new windows-x86_64 --detect
conan profile update settings.os=Windows windows-x86_64
conan profile update settings.os_build=Linux windows-x86_64
conan profile update settings.arch=x86_64 windows-x86_64
conan profile update settings.arch_build=x86_64 windows-x86_64
conan profile update settings.compiler=clang windows-x86_64
conan profile update settings.compiler.version=18 windows-x86_64
conan profile update settings.compiler.libcxx=libstdc++ windows-x86_64

# Build for Windows
conan install .. --profile windows-x86_64 --build=missing
```

### Method 4: CMake + vcpkg for Windows

```bash
# Clone vcpkg if not already done
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg

# Install dependencies for Windows target
~/vcpkg/vcpkg install nlohmann-json:x64-windows spdlog:x64-windows

# Create CMake toolchain
cmake -B build-win \
      -G Ninja \
      -DCMAKE_SYSTEM_NAME=Windows \
      -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake \
      -DVCPKG_TARGET_TRIPLET=x64-windows

ninja -C build-win
```

## Docker in WSL

### Enable Docker in WSL

1. Install Docker Desktop for Windows
2. Enable WSL2 integration in Docker Desktop settings
3. In WSL:

```bash
# Verify Docker access
docker ps

# If not working, enable in Docker Desktop:
# Settings > Resources > WSL Integration > Enable
```

### Docker Build Considerations

Building Docker images in WSL is fast, but building inside /mnt/c/ is slow:

```bash
# GOOD: Build from WSL home
cd ~/projects/myapp
docker build -t myapp .

# SLOW: Building from /mnt/c/
cd /mnt/c/projects/myapp
docker build -t myapp .
```

### Docker Desktop with WSL2

Docker Desktop uses WSL2 backend by default. This provides:
- Fast file operations within containers
- Resource isolation
- Shared networking with Windows

### Accessing Docker from Windows

From Windows PowerShell:

```powershell
# Get Docker IP
docker inspect bridge | grep Gateway

# Or use localhost if Docker Desktop is configured
docker run -it myapp bash
```