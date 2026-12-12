#!/bin/bash
# Build the macOS .pkg installer from an already-built Audio Unit.
# usage: scripts/make_installer.sh <path to "NEO REDLINE.component"> <output dir> [version]
#
# The plugin travels inside the package as a zip, and the postinstall script unpacks it into
# /Library/Audio/Plug-Ins/Components. That keeps macOS Installer's bundle "relocation" and
# "upgrade" logic out of the way: it once updated a copy in the build folder instead, and once
# reported "no software found to install". Now the plugin always replaces the one Logic loads.
set -e
COMP="$1"; OUT="${2:-dist}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
VER="${3:-$(sed -nE 's/^project \(NEOREDLINE VERSION ([0-9.]+)\).*/\1/p' "$HERE/CMakeLists.txt")}"
WORK="$(mktemp -d)"
STAGE="$WORK/root/Library/Application Support/Fisher Dynamics/NEO REDLINE"
mkdir -p "$STAGE" "$OUT"
ditto -c -k --keepParent "$COMP" "$STAGE/NEO REDLINE.component.zip"
pkgbuild --root "$WORK/root" --identifier com.fisherdynamics.neoredline.au --version "$VER" \
         --install-location / --scripts "$HERE/installer/scripts" "$WORK/NEO-REDLINE-AU.pkg" >/dev/null
productbuild --distribution "$HERE/installer/distribution.xml" --package-path "$WORK" \
             --resources "$HERE/installer/resources" "$OUT/NEO-REDLINE-Installer.pkg" >/dev/null
rm -rf "$WORK"
echo "$OUT/NEO-REDLINE-Installer.pkg"
