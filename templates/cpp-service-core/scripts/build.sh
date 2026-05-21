#!/usr/bin/env bash
#
# Build script for myService
# Supports: Linux, macOS, Windows (via Git Bash/MSYS2)
#

set -euo pipefail

# Script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${BUILD_DIR:-}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info() { echo -e "${GREEN}[INFO]${NC} $*"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*" >&2; }

usage() {
    cat <<EOF
Usage: $(basename "$0") [PRESET] [--clean]

Build myService

Arguments:
    PRESET      Build preset (debug, release, asan, ubsan, tsan, clang-tidy)
    --clean     Clean build directory before building

Examples:
    $(basename "$0")              # Debug build
    $(basename "$0") release      # Release build
    $(basename "$0") asan         # Address sanitizer build
    $(basename "$0") --clean       # Clean and build debug
EOF
}

# Parse arguments
PRESET="${1:-debug}"
CLEAN=0
if [[ "${2:-}" == "--clean" ]]; then
    CLEAN=1
fi

# Detect platform
detect_platform() {
    case "$(uname -s)" in
        Linux*)     echo "linux";;
        Darwin*)    echo "macos";;
        MINGW*|MSYS*|CYGWIN*) echo "windows";;
        *)          echo "unknown";;
    esac
}

PLATFORM="$(detect_platform)"
info "Platform: $PLATFORM"
info "Build preset: $PRESET"

# Verify CMake is available
if ! command -v cmake &> /dev/null; then
    error "CMake is required but not installed"
    exit 1
fi

# Determine build directory
if [[ -z "$BUILD_DIR" ]]; then
    BUILD_DIR="$PROJECT_ROOT/build/$PRESET"
fi

# Create build directory
mkdir -p "$BUILD_DIR"

# Clean if requested
if [[ $CLEAN -eq 1 ]]; then
    info "Cleaning build directory: $BUILD_DIR"
    rm -rf "$BUILD_DIR"/*
fi

# Configure
info "Configuring with preset: $PRESET"
cd "$BUILD_DIR"

if cmake --preset "$PRESET" "$PROJECT_ROOT" 2>&1; then
    :
else
    warn "CMake preset not available, using direct configuration"
    CMAKE_BUILD_TYPE="Debug"
    case "$PRESET" in
        release) CMAKE_BUILD_TYPE="Release";;
        asan) CMAKE_BUILD_TYPE="Debug";;
        ubsan) CMAKE_BUILD_TYPE="Debug";;
        tsan) CMAKE_BUILD_TYPE="Debug";;
    esac

    cmake "$PROJECT_ROOT" \
        -DCMAKE_BUILD_TYPE="$CMAKE_BUILD_TYPE" \
        -DCMAKE_CXX_STANDARD=20
fi

# Build
info "Building..."
BUILD_PARALLELISM="${BUILD_PARALLELISM:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)}"

cmake --build --preset "$PRESET" --parallel "$BUILD_PARALLELISM" 2>&1 || \
    cmake --build . --parallel "$BUILD_PARALLELISM"

info "Build complete!"
info "Build directory: $BUILD_DIR"

# Print executable location
if [[ -f "$BUILD_DIR/myService" ]]; then
    info "Executable: $BUILD_DIR/myService"
fi