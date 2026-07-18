#!/usr/bin/env bash
# Configures and builds SubLoop in Release mode (Linux/macOS).
# Usage: ./scripts/build.sh [--tests]
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_ROOT/build"

if ! command -v cmake >/dev/null 2>&1; then
    echo "error: cmake not found. Install it first (e.g. 'sudo pacman -S cmake' / 'brew install cmake')." >&2
    exit 1
fi

echo "==> Configuring (Release)"
cmake -B "$BUILD_DIR" -S "$PROJECT_ROOT" -DCMAKE_BUILD_TYPE=Release

echo "==> Building"
cmake --build "$BUILD_DIR" --config Release --parallel

if [[ "${1:-}" == "--tests" ]]; then
    echo "==> Running tests"
    ctest --test-dir "$BUILD_DIR" --output-on-failure -C Release
fi

echo
echo "Done. Binary: $BUILD_DIR/SubLoop"
