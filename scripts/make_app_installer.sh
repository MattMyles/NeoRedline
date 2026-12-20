#!/bin/bash
# Build a macOS .pkg that installs only the standalone REDLINE SYNTH app and its instructions
# into /Applications/Fisher Dynamics (no Audio Units).
# usage: scripts/make_app_installer.sh <path to "REDLINE SYNTH.app"> <output dir> [version] [path to the instructions PDF]
#
# Same approach as make_installer.sh: the files travel as a zip and the postinstall script unpacks them,
# so macOS Installer's bundle "relocation" logic can't redirect the app to some other copy.
# The app is signed ad hoc on a copy, because the build's own signature doesn't verify.
set -e
APP="$1"; OUT="${2:-dist}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
VER="${3:-$(sed -nE 's/^project \(NEOREDLINE VERSION ([0-9.]+)\).*/\1/p' "$HERE/CMakeLists.txt")}"
PDF="${4:-$HERE/docs/REDLINE SYNTH Instructions.pdf}"
[ -d "$APP" ] || { echo "app not found: $APP" >&2; exit 1; }
WORK="$(mktemp -d)"
STAGE="$WORK/root/Library/Application Support/Fisher Dynamics/REDLINE SYNTH App"
FD="$WORK/Fisher Dynamics"
mkdir -p "$STAGE" "$FD" "$OUT"
ditto "$APP" "$FD/$(basename "$APP")"
codesign --force --deep --sign - "$FD/$(basename "$APP")" >/dev/null
if [ -f "$PDF" ]; then cp "$PDF" "$FD/REDLINE SYNTH Instructions.pdf"; else echo "warning: $PDF not found, installing without the instructions" >&2; fi
GUIDE="$(dirname "$PDF")/REDLINE SYNTH App Guide.pdf"
if [ -f "$GUIDE" ]; then cp "$GUIDE" "$FD/REDLINE SYNTH App Guide.pdf"; fi
ditto -c -k --keepParent "$FD" "$STAGE/Fisher Dynamics.zip"
pkgbuild --root "$WORK/root" --identifier com.fisherdynamics.redlinesynth.app --version "$VER" \
         --install-location / --scripts "$HERE/installer-app/scripts" "$WORK/REDLINE-SYNTH-App.pkg" >/dev/null
sed "s/version=\"1.1.0\"/version=\"$VER\"/" "$HERE/installer-app/distribution.xml" > "$WORK/distribution.xml"
productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" \
             --resources "$HERE/installer-app/resources" "$OUT/REDLINE-SYNTH-macOS-Standalone.pkg" >/dev/null
rm -rf "$WORK"
echo "$OUT/REDLINE-SYNTH-macOS-Standalone.pkg"
