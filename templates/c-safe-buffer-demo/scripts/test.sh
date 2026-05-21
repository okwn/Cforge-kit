#!/bin/bash
#
# Test script for c_safe_buffer_demo
# Usage: ./scripts/test.sh [preset]
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== c_safe_buffer_demo Test Script ==="
echo "Project root: $PROJECT_ROOT"
echo "Build preset: $BUILD_PRESET"
echo

cd "$PROJECT_ROOT"

echo "--- Building ---"
cmake --build --preset "$BUILD_PRESET"

echo
echo "--- Running tests with CTest ---"
ctest --preset "$BUILD_PRESET" --output-on-failure

echo
echo "=== Tests complete ==="