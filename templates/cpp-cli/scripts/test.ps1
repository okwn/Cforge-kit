#!/usr/bin/env pwsh
# Test script for cpp-cli (PowerShell)

param(
    [Parameter(Position = 0)]
    [ValidateSet('debug', 'release', 'asan', 'ubsan', 'tsan', 'clang-tidy')]
    [string]$Preset = 'debug'
)

$ErrorActionPreference = 'Stop'

$SCRIPT_DIR = Split-Path -Parent $MyInvocation.MyCommand.Path
$PROJECT_DIR = Split-Path -Parent $SCRIPT_DIR
$BUILD_DIR = if ($env:BUILD_DIR) { $env:BUILD_DIR } else { Join-Path $PROJECT_DIR "build" }

function Show-Usage {
    @"
Usage: $($MyInvocation.MyCommand.Name) [preset]

Run tests using a specific build preset.

Examples:
    $($MyInvocation.MyCommand.Name)          # Run tests with debug preset
    $($MyInvocation.MyCommand.Name) release   # Run tests with release build
    $($MyInvocation.MyCommand.Name) asan      # Run tests with AddressSanitizer

Environment variables:
    BUILD_DIR       Override build directory

"@
}

function Main {
    $buildDir = Join-Path $BUILD_DIR $Preset

    Write-Host "=== Running cpp-cli tests with preset: $Preset ===" -ForegroundColor Cyan

    # Build first if not already built
    if (-not (Test-Path $buildDir)) {
        Write-Host "Build directory not found, building first..." -ForegroundColor Yellow
        cmake --preset="$Preset" $PROJECT_DIR
        cmake --build --preset="$Preset" --parallel $env:NUMBER_OF_PROCESSORS
    }

    # Run tests
    ctest --preset="$Preset" --output-on-failure

    Write-Host ""
    Write-Host "=== Tests complete ===" -ForegroundColor Green
}

Main