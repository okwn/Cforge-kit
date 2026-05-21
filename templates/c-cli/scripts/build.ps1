# Build script for c_cli (PowerShell)
# Usage: .\scripts\build.ps1 [-Preset] <preset>
#
# Presets: debug (default), release, asan, ubsan, tsan, clang-tidy, c23

param(
    [string]$Preset = "debug"
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir
$BuildDir = Join-Path $ProjectRoot "build\$Preset"

Write-Host "=== c_cli Build Script ===" -ForegroundColor Cyan
Write-Host "Project root: $ProjectRoot"
Write-Host "Build preset: $Preset"
Write-Host

# Create build directory if needed
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null
}

Push-Location $ProjectRoot

try {
    Write-Host "--- Configuring with CMake ($Preset) ---" -ForegroundColor Yellow
    cmake --preset $Preset

    Write-Host
    Write-Host "--- Building ---" -ForegroundColor Yellow
    cmake --build --preset $Preset

    Write-Host
    Write-Host "=== Build complete ===" -ForegroundColor Green

    $ExePath = Join-Path $BuildDir "c_cli.exe"
    if (Test-Path $ExePath) {
        Write-Host "Executable: $ExePath"
        Write-Host
        Write-Host "--- Quick test ---" -ForegroundColor Yellow
        & $ExePath --help
    }
}
finally {
    Pop-Location
}