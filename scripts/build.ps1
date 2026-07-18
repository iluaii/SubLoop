# Configures and builds SubLoop in Release mode (Windows), then bundles the
# Qt runtime next to the binary via windeployqt so it runs without a system-wide
# Qt install. Run from a "Qt/Developer" prompt where cmake and windeployqt are
# on PATH (or after `jurplel/install-qt-action` in CI).
#
# Usage: .\scripts\build.ps1

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir
$BuildDir = Join-Path $ProjectRoot "build"

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    Write-Error "cmake not found on PATH. Install CMake and/or Qt (with 'Add to PATH') first."
}

Write-Host "==> Configuring (Release)"
cmake -B $BuildDir -S $ProjectRoot -DCMAKE_BUILD_TYPE=Release

Write-Host "==> Building"
cmake --build $BuildDir --config Release --parallel

$ExePath = Join-Path $BuildDir "Release\SubLoop.exe"

if (Get-Command windeployqt.exe -ErrorAction SilentlyContinue) {
    Write-Host "==> Bundling Qt runtime (windeployqt)"
    windeployqt.exe $ExePath --release
} else {
    Write-Warning "windeployqt.exe not found on PATH — the build will only run on machines that already have Qt installed."
}

Write-Host ""
Write-Host "Done. Binary: $ExePath"
