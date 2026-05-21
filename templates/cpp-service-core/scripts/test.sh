#!/usr/bin/env bash
#
# Test script for myService
# Supports: Linux, macOS, Windows (via Git Bash/MSYS2)
#

set -euo pipefail

# Script directory
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${BUILD_DIR:-}"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info() { echo -e "${GREEN}[INFO]${NC} $*"; }
warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*" >&2; }

usage() {
    cat <<EOF
Usage: $(basename "$0") [PRESET]

Run myService test suite

Arguments:
    PRESET      Test preset (debug, release). Default: debug

Examples:
    $(basename "$0")          # Run tests (debug)
    $(basename "$0") release  # Run tests (release)
EOF
}

PRESET="${1:-debug}"

# Detect platform
detect_platform() {
    case "$(uname -s)" in
        Linux*)     echo "linux";;
        Darwin*)    echo "macos";;
        MINGW*|MSYS*|CYGWIN*) echo "windows";;
        *)          echo "unknown";;
    esac
}

PLATFORM="$(detect_platform)"
info "Platform: $PLATFORM"
info "Test preset: $PRESET"

# Verify CMake is available
if ! command -v cmake &> /dev/null; then
    error "CMake is required but not installed"
    exit 1
fi

# Determine build directory
if [[ -z "$BUILD_DIR" ]]; then
    BUILD_DIR="$PROJECT_ROOT/build/$PRESET"
fi

# Check if build exists
if [[ ! -d "$BUILD_DIR" ]]; then
    warn "Build directory not found: $BUILD_DIR"
    warn "Running build first..."
    "$SCRIPT_DIR/build.sh" "$PRESET"
fi

cd "$BUILD_DIR"

# Run tests via ctest
if command -v ctest &> /dev/null; then
    info "Running tests via ctest..."
    ctest --output-on-failure --verbose
else
    # Fallback: run test executables directly
    for test_exe in tests/test_*_exe; do
        if [[ -x "$test_exe" ]]; then
            info "Running tests: $test_exe"
            "$test_exe"
        fi
    done
fi

info "Tests complete!"