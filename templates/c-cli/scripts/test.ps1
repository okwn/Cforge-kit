# Test script for c_cli (PowerShell)
# Usage: .\scripts\test.ps1 [-Preset] <preset>

param(
    [string]$Preset = "debug"
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir

Write-Host "=== c_cli Test Script ===" -ForegroundColor Cyan
Write-Host "Project root: $ProjectRoot"
Write-Host "Build preset: $Preset"
Write-Host

Push-Location $ProjectRoot

try {
    Write-Host "--- Building ---" -ForegroundColor Yellow
    cmake --build --preset $Preset

    Write-Host
    Write-Host "--- Running tests with CTest ---" -ForegroundColor Yellow
    ctest --preset $Preset --output-on-failure

    Write-Host
    Write-Host "=== Tests complete ===" -ForegroundColor Green
}
finally {
    Pop-Location
}