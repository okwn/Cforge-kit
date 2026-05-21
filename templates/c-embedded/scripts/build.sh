#!/bin/bash
#
# Build script for c_embedded
# Usage: ./scripts/build.sh [preset]
#
# Presets: debug (default), release, clang-tidy, c23
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== c_embedded Build Script ==="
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

if [ -f "build/$BUILD_PRESET/c_embedded.elf" ]; then
    echo "ELF file: build/$BUILD_PRESET/c_embedded.elf"

    echo
    echo "--- ELF file info ---"
    file "build/$BUILD_PRESET/c_embedded.elf"

    echo
    echo "--- Symbol table (first 20 entries) ---"
    arm-none-eabi-nm "build/$BUILD_PRESET/c_embedded.elf" 2>/dev/null | head -20 || \
        echo "(arm-none-eabi-nm not available, skipping symbol table)"
fi

if [ -f "build/$BUILD_PRESET/c_embedded_host_tests" ]; then
    echo
    echo "--- Host tests executable exists ---"
    ls -la "build/$BUILD_PRESET/c_embedded_host_tests"
fi