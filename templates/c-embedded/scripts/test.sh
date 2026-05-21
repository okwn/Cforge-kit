#!/bin/bash
#
# Test script for c_embedded
# Usage: ./scripts/test.sh [preset]
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== c_embedded Test Script ==="
echo "Project root: $PROJECT_ROOT"
echo "Build preset: $BUILD_PRESET"
echo

cd "$PROJECT_ROOT"

echo "--- Building ---"
cmake --build --preset "$BUILD_PRESET"

echo
echo "--- Running host-based tests ---"

if [ -f "build/$BUILD_PRESET/c_embedded_host_tests" ]; then
    ./build/$BUILD_PRESET/c_embedded_host_tests

    echo
    echo "=== Host tests PASSED ==="
else
    echo "Warning: Host tests executable not found"
    echo "Expected: build/$BUILD_PRESET/c_embedded_host_tests"
fi

echo
echo "=== Test complete ==="