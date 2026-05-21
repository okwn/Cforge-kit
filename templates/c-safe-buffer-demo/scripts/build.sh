#!/bin/bash
#
# Build script for c_safe_buffer_demo
# Usage: ./scripts/build.sh [preset]
#
# Presets: debug (default), release, asan, ubsan, clang-tidy, c23
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== c_safe_buffer_demo Build Script ==="
echo "Project root: $PROJECT_ROOT"
echo "Build preset: $BUILD_PRESET"
echo

cd "$PROJECT_ROOT"

echo "--- Configuring with CMake ($BUILD_PRESET) ---"
cmake --preset "$BUILD_PRESET"

echo
echo "--- Building ---"
cmake --build --preset "$BUILD_PRESET"

echo
echo "=== Build complete ==="

if [ -f "build/$BUILD_PRESET/c_safe_buffer_demo" ]; then
    echo "Demo executable: build/$BUILD_PRESET/c_safe_buffer_demo"

    echo
    echo "--- Quick demo ---"
    ./build/$BUILD_PRESET/c_safe_buffer_demo | head -20
fi