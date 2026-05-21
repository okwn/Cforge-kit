#!/bin/bash
#
# Build script for c_cli
# Usage: ./scripts/build.sh [preset]
#
# Presets: debug (default), release, asan, ubsan, tsan, clang-tidy, c23
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== c_cli Build Script ==="
echo "Project root: $PROJECT_ROOT"
echo "Build preset: $BUILD_PRESET"
echo

# Create build directory
BUILD_DIR="$PROJECT_ROOT/build/$BUILD_PRESET"
mkdir -p "$BUILD_DIR"

cd "$PROJECT_ROOT"

echo "--- Configuring with CMake ($BUILD_PRESET) ---"
cmake --preset "$BUILD_PRESET"

echo
echo "--- Building ---"
cmake --build --preset "$BUILD_PRESET"

echo
echo "=== Build complete ==="
echo "Executable: build/$BUILD_PRESET/c_cli"

if [ -f "build/$BUILD_PRESET/c_cli" ]; then
    echo
    echo "--- Quick test ---"
    ./build/$BUILD_PRESET/c_cli --help
fi