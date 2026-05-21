# Build script for mylib (PowerShell)
# Usage: .\scripts\build.ps1 [-Preset] <preset>

param(
    [string]$Preset = "debug"
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir

Write-Host "=== mylib Build Script ===" -ForegroundColor Cyan
Write-Host "Project root: $ProjectRoot"
Write-Host "Build preset: $Preset"
Write-Host

Push-Location $ProjectRoot

try {
    Write-Host "--- Configuring with CMake ($Preset) ---" -ForegroundColor Yellow
    cmake --preset $Preset

    Write-Host
    Write-Host "--- Building ---" -ForegroundColor Yellow
    cmake --build --preset $Preset

    Write-Host
    Write-Host "=== Build complete ===" -ForegroundColor Green
}
finally {
    Pop-Location
}