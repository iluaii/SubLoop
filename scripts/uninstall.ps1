# Removes what install.ps1 put in place. Does not touch app data/settings —
# use the "Данные" section in Settings to export/delete those separately, and
# disable autostart from Settings before uninstalling if it's turned on
# (otherwise Windows will keep trying to launch a binary that no longer exists).

$ErrorActionPreference = "Stop"

$InstallDir = Join-Path $env:LOCALAPPDATA "Programs\SubLoop"
$ShortcutPath = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\SubLoop.lnk"

if (Test-Path $InstallDir) {
    Remove-Item -Path $InstallDir -Recurse -Force
}
if (Test-Path $ShortcutPath) {
    Remove-Item -Path $ShortcutPath -Force
}

Write-Host "Uninstalled."
