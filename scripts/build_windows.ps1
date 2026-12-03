# ==========================================
# FightingGameSimulator - Windows Build Script
# ==========================================

$ErrorActionPreference = "Stop"

# ------------------------------------------
# Project paths
# ------------------------------------------

# Script is located in /scripts
# Project root is one directory above it

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

$DependenciesDir = Join-Path $ProjectRoot ".dependencies\Qt"

$QtVersion = "6.10.0"

$QtRoot = Join-Path $DependenciesDir "$QtVersion\mingw_64"
$MinGWRoot = Join-Path $DependenciesDir "Tools\mingw1310_64"

$QtBin = Join-Path $QtRoot "bin"
$MinGWBin = Join-Path $MinGWRoot "bin"

$BuildDir = Join-Path $ProjectRoot "build"

# ------------------------------------------
# Verify dependencies
# ------------------------------------------

Write-Host "`nChecking dependencies..." -ForegroundColor Cyan

$RequiredFiles = @(
    "$MinGWBin\g++.exe",
    "$MinGWBin\gcc.exe",
    "$MinGWBin\mingw32-make.exe",
    "$QtBin\moc.exe",
    "$QtBin\windeployqt.exe"
)

foreach ($File in $RequiredFiles) {
    if (!(Test-Path $File)) {
        throw "Required dependency not found: $File"
    }
}

Write-Host "All required dependencies found." -ForegroundColor Green

# ------------------------------------------
# Configure local environment
# ------------------------------------------

# Add local MinGW and Qt binaries to PATH.
# This only affects this PowerShell process
# and its child processes.

$env:PATH = "$MinGWBin;$QtBin;$env:PATH"

Write-Host "`nUsing MinGW compiler:" -ForegroundColor Cyan

& "$MinGWBin\g++.exe" --version

if ($LASTEXITCODE -ne 0) {
    throw "Unable to execute MinGW compiler."
}

# ------------------------------------------
# Configure CMake
# ------------------------------------------

Write-Host "`nConfiguring CMake..." -ForegroundColor Cyan

cmake -S "$ProjectRoot" `
      -B "$BuildDir" `
      -G "MinGW Makefiles"

if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed."
}

# ------------------------------------------
# Build project
# ------------------------------------------

Write-Host "`nBuilding FightingGameSimulator..." -ForegroundColor Cyan

cmake --build "$BuildDir" --parallel

if ($LASTEXITCODE -ne 0) {
    throw "Project build failed."
}

# ------------------------------------------
# Completion
# ------------------------------------------

Write-Host "`n==========================================" -ForegroundColor Green
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host "==========================================" -ForegroundColor Green