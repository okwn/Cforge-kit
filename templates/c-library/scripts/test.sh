#!/bin/bash
#
# Test script for mylib
# Usage: ./scripts/test.sh [preset]
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_PRESET="${1:-debug}"

echo "=== mylib Test Script ==="
echo "Project root: $PROJECT_ROOT"
echo "Build preset: $BUILD_PRESET"
echo

cd "$PROJECT_ROOT"

echo "--- Building ---"
cmake --build --preset "$BUILD_PRESET"

echo
echo "--- Running tests ---"
ctest --preset "$BUILD_PRESET" --output-on-failure

echo
echo "=== Tests complete ==="