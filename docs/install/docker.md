# Docker Development Guide

Containerized C++ development setup for reproducible builds.

## Table of Contents

- [Base Images](#base-images)
- [Docker Compose Setup](#docker-compose-setup)
- [Volume Mounting](#volume-mounting)
- [Multi-Stage Builds](#multi-stage-builds)
- [Containerized Toolchains](#containerized-toolchains)
- [Docker + CMake Presets](#docker--cmake-presets)
- [Development Workflow](#development-workflow)

## Base Images

### Ubuntu (Recommended)

```dockerfile
FROM ubuntu:24.04

# Install build essentials
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    gcc-14 \
    g++-14 \
    clang-18 \
    git \
    pkg-config \
    && rm -rf /var/lib/apt/lists/*
```

### Fedora

```dockerfile
FROM fedora:41

RUN dnf install -y \
    cmake \
    ninja-build \
    gcc \
    gcc-c++ \
    clang \
    git \
    make \
    && dnf clean all
```

### Alpine (musl libc)

```dockerfile
FROM alpine:3.20

RUN apk add --no-cache \
    cmake \
    ninja \
    gcc \
    g++ \
    musl-dev \
    git \
    pkgconfig
```

### LLVM Official Images

```dockerfile
FROM ghcr.io/llvm/llvm-project:llvmorg-18.1.8-ubuntu24.04

RUN apt-get update && apt-get install -y \
    ninja-build \
    git \
    && rm -rf /var/lib/apt/lists/*
```

## Docker Compose Setup

### Basic C++ Development Environment

```yaml
# docker-compose.yml
name: cpp-dev

services:
  dev:
    image: ubuntu:24.04
    container_name: cpp-dev
    volumes:
      - .:/workspace
    working_dir: /workspace
    command: sleep infinity
    environment:
      - CC=clang-18
      - CXX=clang++-18
    networks:
      - cpp-net

  # Optional: Build environment with specific toolchain
  build-asan:
    image: ubuntu:24.04
    container_name: cpp-build-asan
    volumes:
      - .:/workspace
    working_dir: /workspace
    command: sleep infinity
    environment:
      - CC=clang-18
      - CXX=clang++-18
      - CXXFLAGS=-fsanitize=address
    networks:
      - cpp-net

networks:
  cpp-net:
```

### With Conan

```yaml
services:
  dev:
    image: ubuntu:24.04
    volumes:
      - .:/workspace
      - conan-cache:/root/.conan
    working_dir: /workspace
    environment:
      - CC=clang-18
      - CXX=clang++-18
    command: sleep infinity

volumes:
  conan-cache:
```

### With vcpkg

```yaml
services:
  dev:
    image: ubuntu:24.04
    volumes:
      - .:/workspace
      - vcpkg-cache:/root/.vcpkg
    working_dir: /workspace
    environment:
      - VCPKG_ROOT=/workspace/vcpkg
    command: sleep infinity

volumes:
  vcpkg-cache:
```

## Volume Mounting

### Live Reload Pattern

For live development with live reload:

```yaml
services:
  dev:
    image: ubuntu:24.04
    volumes:
      - .:/workspace
      - /workspace/build  # Mount only source, keep build separate
    tmpfs:
      - /tmp/build:size=100M
    working_dir: /workspace
    command: tail -f /dev/null
```

### Performance Considerations

| Mount Type | Read Speed | Write Speed | Use Case |
|------------|------------|-------------|----------|
| bind mount (Linux) | Fast | Fast | Local development |
| bind mount (Windows) | Medium | Slow | Slow for many files |
| volume | Fast | Fast | Container data |
| tmpfs | Fastest | Fastest | Build cache |

### Best Practices

1. **Keep source code mounted, build artifacts in tmpfs**

```bash
# Run container with tmpfs for build artifacts
docker run --rm \
    -v "$(pwd)":/workspace \
    --tmpfs /workspace/build:size=1G \
    -w /workspace/build \
    ubuntu:24.04 \
    cmake -G Ninja -DCMAKE_BUILD_TYPE=Release ..
```

2. **Use .dockerignore to exclude unnecessary files**

```gitignore
# .dockerignore
build/
*.o
*.a
.git/
node_modules/
.env
```

## Multi-Stage Builds

### Standard Build Pattern

```dockerfile
# Stage 1: Build
FROM ubuntu:24.04 AS builder

WORKDIR /build

# Install dependencies
RUN apt-get update && apt-get install -y \
    clang-18 \
    cmake \
    ninja-build \
    libnlohmann-json-dev \
    libspdlog-dev \
    && rm -rf /var/lib/apt/lists/*

# Copy and build
COPY . .
RUN cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S . -B build && \
    cmake --build build

# Stage 2: Runtime
FROM ubuntu:24.04 AS runtime

RUN apt-get update && apt-get install -y \
    libnlohmann-json3 \
    libspdlog1 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /build/build/myapp .

CMD ["./myapp"]
```

### Minimal Runtime Image

```dockerfile
# Build stage
FROM ubuntu:24.04 AS builder
RUN apt-get update && apt-get install -y clang-18 cmake ninja-build
COPY . .
RUN cmake -G Ninja -B build && cmake --build build

# Runtime stage - minimal
FROM ubuntu:24.04 AS runtime
COPY --from=builder /build/build/myapp /usr/local/bin/
CMD ["myapp"]
```

### Alpine musl Build

For statically linked binaries that work on Alpine:

```dockerfile
FROM ubuntu:24.04 AS builder
RUN apt-get update && apt-get install -y clang-18 cmake ninja-build
COPY . .
RUN cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
         -DCMAKE_EXE_LINKER_FLAGS="-static" \
         -DCMAKE_SHARED_LINKER_FLAGS="-static" \
         -S . -B build && \
    cmake --build build

FROM alpine:3.20 AS runtime
COPY --from=builder /build/build/myapp /usr/local/bin/
CMD ["myapp"]
```

## Containerized Toolchains

### Reproducible Build Image

```dockerfile
# Toolchain image for reproducible builds
FROM ubuntu:24.04
LABEL description="C++20 build toolchain"

# Pin versions for reproducibility
ARG CLANG_VERSION=18
ARG CMAKE_VERSION=3.28.0
ARG NINJA_VERSION=1.12.1

RUN apt-get update && apt-get install -y \
    wget \
    gnupg \
    && rm -rf /var/lib/apt/lists/*

# Install CMake
RUN wget -q https://github.com/Kitware/CMake/releases/download/v${CMAKE_VERSION}/cmake-${CMAKE_VERSION}-linux-x86_64.sh && \
    chmod +x cmake-*.sh && \
    mv cmake-*.sh /usr/bin/cmake && \
    rm cmake-*.sh

# Install Clang
RUN wget -q https://apt.llvm.org/llvm.sh && \
    chmod +x llvm.sh && \
    ./llvm.sh ${CLANG_VERSION} && \
    rm llvm.sh

# Install Ninja
RUN wget -q https://github.com/ninja-build/ninja/releases/download/v${NINJA_VERSION}/ninja-linux.zip && \
    unzip -o ninja-linux.zip -d /usr/bin && \
    rm ninja-linux.zip

# Verify installations
RUN clang-${CLANG_VERSION} --version && \
    cmake --version && \
    ninja --version

# Default compiler
ENV CC=clang-${CLANG_VERSION}
ENV CXX=clang++-${CLANG_VERSION}
```

### Using the Toolchain Image

```dockerfile
# In your project Dockerfile
FROM myregistry/cpp-toolchain:18 AS builder
COPY . .
RUN cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S . -B build
RUN cmake --build build

FROM ubuntu:24.04 AS runtime
COPY --from=builder /build/build/myapp /usr/local/bin/
CMD ["myapp"]
```

## Docker + CMake Presets

### Preset Configuration

In `CMakePresets.json`, add a Docker-specific preset:

```json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "docker-release",
      "hidden": true,
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Release",
        "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
      }
    },
    {
      "name": "docker-asan",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "ENABLE_ASAN": "ON"
      }
    }
  ]
}
```

### Build Command

```bash
# Build using docker
docker run --rm \
    -v "$(pwd)":/workspace \
    -w /workspace \
    ubuntu:24.04 \
    cmake --preset release && \
    cmake --build --preset release
```

### Script for Docker CMake

Create a helper script `docker-cmake.sh`:

```bash
#!/bin/bash
# docker-cmake.sh - Run CMake commands in Docker

set -e

CONTAINER_IMAGE="${CONTAINER_IMAGE:-ubuntu:24.04}"
BUILD_DIR="${BUILD_DIR:-build}"
PRESET="${PRESET:-release}"

docker run --rm \
    -v "$(pwd)":/workspace \
    -w /workspace \
    -e CC="${CC:-clang-18}" \
    -e CXX="${CXX:-clang++-18}" \
    "${CONTAINER_IMAGE}" \
    cmake --preset "${PRESET}" && \
    cmake --build --preset "${PRESET}" "$@"
```

## Development Workflow

### Interactive Development

```bash
# Start dev container
docker compose up -d dev

# Attach to container
docker exec -it cpp-dev bash

# Now in container, build and test
cmake --preset debug
cmake --build --preset debug
ctest --preset debug

# Exit container (container keeps running)
exit

# Stop when done
docker compose down
```

### Build and Test in One Command

```bash
docker compose run --rm dev \
    sh -c "cmake --preset debug && cmake --build --preset debug && ctest --preset debug"
```

### Debugging in Docker

```bash
# Run with debug symbols
docker compose run --rm dev \
    sh -c "cmake --preset debug && cmake --build --preset debug"

# Attach debugger
docker compose up -d dev
docker exec -it cpp-dev bash
gdb /workspace/build/debug/myapp
```

### CI/CD Pattern

```yaml
# docker-compose.yml for CI
services:
  build:
    image: ubuntu:24.04
    volumes:
      - ./:/workspace
    working_dir: /workspace
    environment:
      - CC=clang-18
      - CXX=clang++-18
    command: >
      sh -c "cmake --preset release &&
            cmake --build --preset release &&
            ctest --preset release --output-on-failure"
```

Run CI:

```bash
docker compose run --rm build
```

### Production Deployment

```dockerfile
# Dockerfile.prod
FROM ubuntu:24.04 AS prod

RUN apt-get update && apt-get install -y \
    libnlohmann-json3 \
    libspdlog1 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=builder /workspace/build/release/myapp /usr/local/bin/

# Run as non-root user
USER nobody
CMD ["myapp"]
```

Build and run:

```bash
docker build -f Dockerfile.prod -t myapp:latest .
docker run --rm myapp:latest
```