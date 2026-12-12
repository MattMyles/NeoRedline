#!/bin/bash
# Build the macOS .pkg installer from an already-built Audio Unit.
# usage: scripts/make_installer.sh <path to "NEO REDLINE.component"> <output dir> [version]
set -e
COMP="$1"; OUT="${2:-dist}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
# version: argument, or the one in CMakeLists.txt
VER="${3:-$(sed -nE 's/^project \(NEOREDLINE VERSION ([0-9.]+)\).*/\1/p' "$HERE/CMakeLists.txt")}"
WORK="$(mktemp -d)"
mkdir -p "$WORK/root/Library/Audio/Plug-Ins/Components" "$OUT"
cp -R "$COMP" "$WORK/root/Library/Audio/Plug-Ins/Components/"
# Never let Installer "relocate" the plugin to another copy it finds on the Mac (such as the one in
# the build folder): it must always land in /Library/Audio/Plug-Ins/Components, where Logic looks.
pkgbuild --analyze --root "$WORK/root" "$WORK/components.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Set :0:BundleIsRelocatable false" "$WORK/components.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Set :0:BundleOverwriteAction upgrade" "$WORK/components.plist" 2>/dev/null || true
pkgbuild --root "$WORK/root" --component-plist "$WORK/components.plist" \
         --identifier com.fisherdynamics.neoredline.au --version "$VER" \
         --install-location / --scripts "$HERE/installer/scripts" "$WORK/NEO-REDLINE-AU.pkg" >/dev/null
productbuild --distribution "$HERE/installer/distribution.xml" --package-path "$WORK" \
             --resources "$HERE/installer/resources" "$OUT/NEO-REDLINE-Installer.pkg" >/dev/null
rm -rf "$WORK"
echo "$OUT/NEO-REDLINE-Installer.pkg"
