#!/usr/bin/env bash
# Builds (if needed) and installs SubLoop for the current user on Linux:
# binary -> ~/.local/bin, icon -> ~/.local/share/icons, app-menu entry -> ~/.local/share/applications.
# No sudo required — everything goes under $HOME, nothing touches the system.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build"
BIN_PATH="$BUILD_DIR/SubLoop"

BIN_DEST_DIR="$HOME/.local/bin"
ICON_DEST_DIR="$HOME/.local/share/icons"
DESKTOP_DEST_DIR="$HOME/.local/share/applications"

if [[ ! -x "$BIN_PATH" ]]; then
    echo "==> No existing build found, building first"
    "$SCRIPT_DIR/build.sh"
fi

mkdir -p "$BIN_DEST_DIR" "$ICON_DEST_DIR" "$DESKTOP_DEST_DIR"

echo "==> Installing binary to $BIN_DEST_DIR"
cp "$BIN_PATH" "$BIN_DEST_DIR/SubLoop"
chmod +x "$BIN_DEST_DIR/SubLoop"

echo "==> Installing icon"
# The app icon is an SVG resource baked into the binary; a plain copy of the
# source SVG is enough for desktop environments that read icon themes.
cp "$PROJECT_ROOT/resources/icons/app.svg" "$ICON_DEST_DIR/subloop.svg"

echo "==> Installing app-menu entry"
sed "s|__EXEC_PATH__|$BIN_DEST_DIR/SubLoop|" "$PROJECT_ROOT/packaging/subloop.desktop" > "$DESKTOP_DEST_DIR/subloop.desktop"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$DESKTOP_DEST_DIR" >/dev/null 2>&1 || true
fi

echo
echo "Installed. SubLoop should now show up in your application menu."
echo "Make sure $BIN_DEST_DIR is on your PATH to also run it as 'SubLoop' from a terminal."
