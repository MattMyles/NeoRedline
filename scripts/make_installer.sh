#!/bin/bash
# Build the macOS .pkg installer from an already-built Audio Unit.
# usage: scripts/make_installer.sh <path to "NEO REDLINE.component"> <output dir> [version]
set -e
COMP="$1"; OUT="${2:-dist}"; VER="${3:-1.0.0}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$(mktemp -d)"
mkdir -p "$WORK/root/Library/Audio/Plug-Ins/Components" "$OUT"
cp -R "$COMP" "$WORK/root/Library/Audio/Plug-Ins/Components/"
pkgbuild --root "$WORK/root" --identifier com.fisherdynamics.neoredline.au --version "$VER" \
         --install-location / --scripts "$HERE/installer/scripts" "$WORK/NEO-REDLINE-AU.pkg" >/dev/null
productbuild --distribution "$HERE/installer/distribution.xml" --package-path "$WORK" \
             --resources "$HERE/installer/resources" "$OUT/NEO-REDLINE-Installer.pkg" >/dev/null
rm -rf "$WORK"
echo "$OUT/NEO-REDLINE-Installer.pkg"
