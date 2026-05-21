#!/bin/bash
#
# Test script for c_cli
# Usage: ./scripts/test.sh [preset]
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== c_cli Test Script ==="
echo "Project root: $PROJECT_ROOT"
echo "Build preset: $BUILD_PRESET"
echo

cd "$PROJECT_ROOT"

# Build first
echo "--- Building ---"
cmake --build --preset "$BUILD_PRESET"

echo
echo "--- Running tests with CTest ---"
ctest --preset "$BUILD_PRESET" --output-on-failure

echo
echo "=== Tests complete ==="