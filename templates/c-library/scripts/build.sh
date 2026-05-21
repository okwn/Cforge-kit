#!/bin/bash
#
# Build script for mylib
# Usage: ./scripts/build.sh [preset]
#
# Presets: debug (default), release, asan, ubsan, clang-tidy, c23
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== mylib Build Script ==="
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
echo "Libraries: build/$BUILD_PRESET/libmylib.a, build/$BUILD_PRESET/libmylib.so"

if [ -f "build/$BUILD_PRESET/libmylib.so" ]; then
    echo
    echo "--- Shared library info ---"
    ldd "build/$BUILD_PRESET/libmylib.so" 2>/dev/null || file "build/$BUILD_PRESET/libmylib.so"
fi