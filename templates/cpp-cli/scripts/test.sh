#!/usr/bin/env bash
# Test script for cpp-cli

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${BUILD_DIR:-${PROJECT_DIR}/build}"

usage() {
    cat <<EOF
Usage: $0 [preset]

Run tests using a specific build preset.

Examples:
    $0              # Run tests with default preset (debug)
    $0 release      # Run tests with release build
    $0 asan         # Run tests with AddressSanitizer

Environment variables:
    BUILD_DIR       Override build directory
EOF
}

main() {
    local preset="${1:-debug}"

    echo "=== Running cpp-cli tests with preset: $preset ==="

    # Build first if not already built
    if [[ ! -d "${BUILD_DIR}/${preset}" ]]; then
        echo "Build directory not found, building first..."
        cmake --preset="$preset" "${PROJECT_DIR}"
        cmake --build --preset="$preset" --parallel "$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"
    fi

    # Run tests
    ctest --preset="$preset" --output-on-failure

    echo ""
    echo "=== Tests complete ==="
}

main "$@"