#!/usr/bin/env pwsh
# Build script for mylib (PowerShell)

param(
    [Parameter(Position = 0)]
    [ValidateSet('debug', 'release', 'asan', 'ubsan', 'tsan', 'clang-tidy', 'shared', 'static', 'cpp23', 'cpp26')]
    [string]$Preset = ''
)

$ErrorActionPreference = 'Stop'

$SCRIPT_DIR = Split-Path -Parent $MyInvocation.MyCommand.Path
$PROJECT_DIR = Split-Path -Parent $SCRIPT_DIR
$BUILD_DIR = if ($env:BUILD_DIR) { $env:BUILD_DIR } else { Join-Path $PROJECT_DIR "build" }

function Show-Usage {
    @"
Usage: $($MyInvocation.MyCommand.Name) [preset]

Build presets:
    debug         Debug build
    release       Release build
    asan          AddressSanitizer build
    ubsan         UndefinedBehaviorSanitizer build
    clang-tidy    Build with clang-tidy
    shared        Shared library build
    static        Static library build
    cpp23         C++23 build (experimental)
    cpp26         C++26 build (experimental)

Examples:
    $($MyInvocation.MyCommand.Name)          # Interactive preset selection
    $($MyInvocation.MyCommand.Name) debug    # Debug build
    $($MyInvocation.MyCommand.Name) shared   # Shared library build

Environment variables:
    BUILD_DIR       Override build directory

"@
}

function Select-Preset {
    Write-Host "Select a build preset:"
    Write-Host "  1) debug"
    Write-Host "  2) release"
    Write-Host "  3) asan"
    Write-Host "  4) ubsan"
    Write-Host "  5) clang-tidy"
    Write-Host "  6) shared"
    Write-Host "  7) static"
    Write-Host "  8) cpp23 (experimental)"
    Write-Host "  9) cpp26 (experimental)"
    $choice = Read-Host "Enter choice [1-9]"
    switch ($choice) {
        '1' { 'debug' }
        '2' { 'release' }
        '3' { 'asan' }
        '4' { 'ubsan' }
        '5' { 'clang-tidy' }
        '6' { 'shared' }
        '7' { 'static' }
        '8' { 'cpp23' }
        '9' { 'cpp26-experimental' }
        default { 'release' }
    }
}

function Main {
    if (-not $Preset) {
        $Preset = Select-Preset
    }

    $buildDir = Join-Path $BUILD_DIR $Preset

    Write-Host "=== Building mylib with preset: $Preset ===" -ForegroundColor Cyan
    Write-Host "Build directory: $buildDir"

    if (-not (Test-Path (Join-Path $PROJECT_DIR "CMakePresets.json"))) {
        Write-Error "CMakePresets.json not found"
        exit 1
    }

    cmake --preset="$Preset" $PROJECT_DIR
    cmake --build --preset="$Preset" --parallel $env:NUMBER_OF_PROCESSORS

    Write-Host ""
    Write-Host "=== Build complete ===" -ForegroundColor Green
    Write-Host "Library: $buildDir/libmylib"
}

Main