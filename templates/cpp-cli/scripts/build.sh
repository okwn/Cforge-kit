#!/usr/bin/env bash
# Build script for cpp-cli

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${BUILD_DIR:-${PROJECT_DIR}/build}"

usage() {
    cat <<EOF
Usage: $0 [preset]

Build presets:
    debug         Debug build
    release       Release build
    asan          AddressSanitizer build
    ubsan         UndefinedBehaviorSanitizer build
    tsan          ThreadSanitizer build
    clang-tidy    Build with clang-tidy
    cpp23         C++23 build (experimental)
    cpp26         C++26 build (experimental)

Examples:
    $0              # Interactive preset selection
    $0 debug        # Debug build
    $0 release      # Release build

Environment variables:
    BUILD_DIR       Override build directory (default: ./build)
EOF
}

select_preset() {
    echo "Select a build preset:"
    echo "  1) debug"
    echo "  2) release"
    echo "  3) asan"
    echo "  4) ubsan"
    echo "  5) tsan"
    echo "  6) clang-tidy"
    echo "  7) cpp23 (experimental)"
    echo "  8) cpp26 (experimental)"
    read -r -p "Enter choice [1-8]: " choice
    case "$choice" in
        1) echo "debug" ;;
        2) echo "release" ;;
        3) echo "asan" ;;
        4) echo "ubsan" ;;
        5) echo "tsan" ;;
        6) echo "clang-tidy" ;;
        7) echo "cpp23" ;;
        8) echo "cpp26" ;;
        *) echo "release" ;;
    esac
}

main() {
    local preset="${1:-}"
    if [[ -z "$preset" ]]; then
        preset=$(select_preset)
    fi

    echo "=== Building cpp-cli with preset: $preset ==="
    echo "Build directory: $BUILD_DIR"

    if [[ ! -f "${PROJECT_DIR}/CMakePresets.json" ]]; then
        echo "Error: CMakePresets.json not found"
        exit 1
    fi

    cmake --preset="$preset" "${PROJECT_DIR}"
    cmake --build --preset="$preset" --parallel "$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

    echo ""
    echo "=== Build complete ==="
    echo "Executable: ${BUILD_DIR}/${preset}/cpp-cli"
}

main "$@"