
$ErrorActionPreference = "Stop"

# ----------------------------------
# Configuration
# ----------------------------------

$QtVersion = "6.10.0"
$QtArch = "win64_mingw"

$ProjectRoot = (Resolve-Path "$PSScriptRoot\..").Path
$QtRoot = Join-Path $ProjectRoot ".dependencies\Qt"

$QtInstall = Join-Path $QtRoot "$QtVersion\mingw_64"
$MinGWInstall = Join-Path $QtRoot "Tools\mingw1310_64"

# ----------------------------------
# Check Python
# ----------------------------------

if (!(Get-Command py -ErrorAction SilentlyContinue)) {
    throw "Python 3 is required. Install Python before continuing."
}

Write-Host "Installing aqtinstall..."

py -m pip install --user --upgrade aqtinstall

if ($LASTEXITCODE -ne 0) {
    throw "Failed to install aqtinstall."
}

# ----------------------------------
# Install Qt 6.10.0
# ----------------------------------

if (!(Test-Path "$QtInstall\bin\qmake.exe")) {

    Write-Host "Installing Qt $QtVersion..."

    py -m aqt install-qt `
        windows desktop `
        $QtVersion $QtArch `
        -O $QtRoot

    if ($LASTEXITCODE -ne 0) {
        throw "Qt installation failed."
    }

} else {
    Write-Host "Qt $QtVersion already installed."
}

# ----------------------------------
# Install python vgamepad
# ----------------------------------

Write-Host "Installing python vgamepad module"
py -m pip install vgamepad

# ----------------------------------
# Install MinGW-w64 13.1.0
# ----------------------------------

if (!(Test-Path "$MinGWInstall\bin\g++.exe")) {

    Write-Host "Installing MinGW-w64 13.1.0..."

    py -m aqt install-tool `
        -O $QtRoot `
        windows desktop `
        tools_mingw1310 `
        qt.tools.win64_mingw1310

    if ($LASTEXITCODE -ne 0) {
        throw "MinGW installation failed."
    }

} else {
    Write-Host "MinGW-w64 already installed."
}

# ---------------------------------
# Set g++ path environment variable
# ---------------------------------
Write-Host "Adding g++ path environment variable to current shell"
$env:PATH = "$PWD\.dependencies\Qt\Tools\mingw1310_64\bin;$PWD\.dependencies\Qt\6.10.0\mingw_64\bin;$env:PATH"

# ----------------------------------
# Verify installation
# ----------------------------------

$Gcc = "$MinGWInstall\bin\gcc.exe"
$Gpp = "$MinGWInstall\bin\g++.exe"

if (!(Test-Path $Gcc) -or !(Test-Path $Gpp)) {
    throw "MinGW compiler verification failed."
}

if (!(Test-Path "$QtInstall\lib\cmake\Qt6\Qt6Config.cmake")) {
    throw "Qt CMake configuration was not found."
}

Write-Host ""
Write-Host "=================================="
Write-Host "Qt development environment ready!"
Write-Host "=================================="

Write-Host "Qt: $QtInstall"
Write-Host "MinGW: $MinGWInstall"

Write-Host ""
Write-Host "GCC version:"
& $Gcc --version

Write-Host ""
Write-Host "G++ version:"
& $Gpp --version

Write-Host ""
Write-Host "Installation completed successfully."