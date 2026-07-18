# Builds (if needed) and installs SubLoop for the current user on Windows:
# files -> %LOCALAPPDATA%\Programs\SubLoop, plus a Start Menu shortcut.
# No admin rights required — everything goes under the user's own profile.
#
# Usage: .\scripts\install.ps1

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptDir
$BuildDir = Join-Path $ProjectRoot "build"
$DeployedExe = Join-Path $BuildDir "Release\SubLoop.exe"

$InstallDir = Join-Path $env:LOCALAPPDATA "Programs\SubLoop"
$StartMenuDir = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs"
$ShortcutPath = Join-Path $StartMenuDir "SubLoop.lnk"

if (-not (Test-Path $DeployedExe)) {
    Write-Host "==> No existing build found, building first"
    & "$ScriptDir\build.ps1"
}

Write-Host "==> Installing to $InstallDir"
New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null
# Copy the whole deployed Release folder (windeployqt already dropped the Qt
# DLLs and plugins next to the exe), not just the binary itself.
Copy-Item -Path (Join-Path $BuildDir "Release\*") -Destination $InstallDir -Recurse -Force

Write-Host "==> Creating Start Menu shortcut"
$WshShell = New-Object -ComObject WScript.Shell
$Shortcut = $WshShell.CreateShortcut($ShortcutPath)
$Shortcut.TargetPath = Join-Path $InstallDir "SubLoop.exe"
$Shortcut.WorkingDirectory = $InstallDir
$Shortcut.Description = "SubLoop — local, private subscription tracker"
$Shortcut.Save()

Write-Host ""
Write-Host "Installed. Find SubLoop in the Start Menu, or run:"
Write-Host "  $InstallDir\SubLoop.exe"
