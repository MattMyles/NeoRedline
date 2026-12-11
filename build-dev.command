#!/bin/bash
# Diagnostic build: installs "NEO // REDLINE DEV" into ~/Library/Audio/Plug-Ins/Components (no password needed).
set -e
cd "$(dirname "$0")"
CMAKE="$(command -v cmake || echo /opt/homebrew/bin/cmake)"
"$CMAKE" -B build-dev -G Xcode -DNR_DEV=ON
"$CMAKE" --build build-dev --config Debug --target NeoRedline_AU -- -quiet
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true
echo ""
echo "Installed NEO // REDLINE DEV to ~/Library/Audio/Plug-Ins/Components"
