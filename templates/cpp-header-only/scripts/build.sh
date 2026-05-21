#!/usr/bin/env bash
#
# Build script for mylib header-only library
# Supports: Linux, macOS, Windows (via Git Bash/MSYS2)
#

set -euo pipefail

# Script directory (resolve symlinks)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${BUILD_DIR:-}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

info() { echo -e "${GREEN}[INFO]${NC} $*"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*" >&2; }

usage() {
    cat <<EOF
Usage: $(basename "$0") [PRESET] [--clean]

Build mylib library

Arguments:
    PRESET      Build preset (debug, release, clang-tidy). Default: debug
    --clean      Clean build directory before building

Examples:
    $(basename "$0")                  # Debug build
    $(basename "$0") release           # Release build
    $(basename "$0") clang-tidy        # Build with clang-tidy
    $(basename "$0") --clean          # Clean and build debug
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

# Determine build directory based on preset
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

if ! cmake --preset "$PRESET" "$PROJECT_ROOT" 2>&1; then
    # Fallback: direct configure without preset
    warn "CMake preset not available, using direct configuration"
    cmake "$PROJECT_ROOT" \
        -DCMAKE_BUILD_TYPE="${PRESET^}" \
        -DCMAKE_CXX_STANDARD=20 \
        -DMYLIB_BUILD_TESTS=ON
fi

# Build
info "Building..."
BUILD_PARALLELISM="${BUILD_PARALLELISM:-$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)}"

if ! cmake --build --preset "$PRESET" --parallel "$BUILD_PARALLELISM" 2>&1; then
    # Fallback: direct build without preset
    cmake --build . --parallel "$BUILD_PARALLELISM"
fi

info "Build complete!"
info "Build directory: $BUILD_DIR"

# Print artifact locations
if [[ -d "$BUILD_DIR/lib" ]]; then
    info "Libraries:"
    find "$BUILD_DIR" -name "*.a" -o -name "*.so" -o -name "*.dylib" 2>/dev/null | while read -r lib; do
        echo "  $lib"
    done
fi

if [[ -d "$BUILD_DIR/tests" ]]; then
    if [[ -x "$BUILD_DIR/tests/test_mylib_exe" ]]; then
        info "Test executable: $BUILD_DIR/tests/test_mylib_exe"
    fi
fi