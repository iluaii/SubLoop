#!/usr/bin/env bash
# Removes what install.sh put in place. Does not touch app data/settings —
# see the "Данные" section in Settings to export/delete those separately.
set -euo pipefail

rm -f "$HOME/.local/bin/SubLoop"
rm -f "$HOME/.local/share/icons/subloop.svg"
rm -f "$HOME/.local/share/applications/subloop.desktop"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$HOME/.local/share/applications" >/dev/null 2>&1 || true
fi

echo "Uninstalled."
