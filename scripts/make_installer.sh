#!/bin/bash
# Build a macOS .pkg installer from an already-built Audio Unit.
# Environment PKG_KIND: "full" (default) = the two Audio Units plus the standalone app and every guide ->
#   NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg (both guides: the Logic Pro instructions and the app guide, plus the DAW guides);
#   "au" = only the two Audio Units, with the Logic Pro instructions ->  NEO-REDLINE-macOS-AU-Installer.pkg.
# The VST3 versions are not part of either (they are the VST3 zips); set INCLUDE_VST3=1 to put them in the full installer anyway.
# usage: scripts/make_installer.sh <path to "NEO REDLINE.component"> <output dir> [version] [path to "REDLINE SYNTH.component"] [path to "REDLINE SYNTH.app"] [path to the instructions PDF]
#
# With the app (5th argument) the installer also puts a "Fisher Dynamics" folder into /Applications, holding
# REDLINE SYNTH.app, "REDLINE SYNTH Instructions.pdf" (6th argument, default docs/REDLINE SYNTH Instructions.pdf) and, if it sits
# next to that file, "REDLINE SYNTH App Guide.pdf" (the guide for using the app without a DAW), and the folder "DAW Guides"
# (docs/guides, or GUIDES_DIR). Environment: NEO_VST3 / SYN_VST3 = paths to the .vst3 bundles to install into /Library/Audio/Plug-Ins/VST3.
# The app is signed ad hoc on a copy, because the build's own signature doesn't verify.
#
# The plugin travels inside the package as a zip, and the postinstall script unpacks it into
# /Library/Audio/Plug-Ins/Components. That keeps macOS Installer's bundle "relocation" and
# "upgrade" logic out of the way: it once updated a copy in the build folder instead, and once
# reported "no software found to install". Now the plugin always replaces the one Logic loads.
set -e
COMP="$1"; OUT="${2:-dist}"; SYNTH="${4:-}"; APP="${5:-}"
KIND="${PKG_KIND:-full}"
if [ "$KIND" = "au" ]; then APP=""; NAME="NEO-REDLINE-macOS-AU-Installer.pkg"; DIST="installer/distribution-au.xml"; RES="installer/resources-au"
else NAME="NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg"; DIST="installer/distribution.xml"; RES="installer/resources"; fi
HERE="$(cd "$(dirname "$0")/.." && pwd)"
source "$HERE/scripts/signing.sh"
PDF="${6:-$HERE/docs/REDLINE SYNTH Instructions.pdf}"
VER="${3:-$(sed -nE 's/^project \(NEOREDLINE VERSION ([0-9.]+)\).*/\1/p' "$HERE/CMakeLists.txt")}"
WORK="$(mktemp -d)"
STAGE="$WORK/root/Library/Application Support/Fisher Dynamics/NEO REDLINE"
mkdir -p "$STAGE" "$OUT"
# signed copies of the plug-ins (the build's own signature doesn't verify)
mkdir -p "$WORK/signed"
ditto "$COMP" "$WORK/signed/$(basename "$COMP")"; sign_bundle "$WORK/signed/$(basename "$COMP")"
ditto -c -k --keepParent "$WORK/signed/$(basename "$COMP")" "$STAGE/NEO REDLINE.component.zip"
# the VST3 versions (Cubase, FL Studio, Live and others on the Mac use VST3): NEO_VST3 and SYN_VST3 are paths to the .vst3 bundles
for V in "${NEO_VST3:-}" "${SYN_VST3:-}"; do
    [ "${INCLUDE_VST3:-0}" = "1" ] || break
    [ -n "$V" ] && [ -d "$V" ] || continue
    ditto "$V" "$WORK/signed/$(basename "$V")"; sign_bundle "$WORK/signed/$(basename "$V")"
    ditto -c -k --keepParent "$WORK/signed/$(basename "$V")" "$STAGE/$(basename "$V").zip"
done
if [ -n "$SYNTH" ]; then
    ditto "$SYNTH" "$WORK/signed/$(basename "$SYNTH")"; sign_bundle "$WORK/signed/$(basename "$SYNTH")"
    ditto -c -k --keepParent "$WORK/signed/$(basename "$SYNTH")" "$STAGE/REDLINE SYNTH.component.zip"
fi
if [ "$KIND" = "au" ]; then
    # the Audio Unit installer brings the guide to the plugins in Logic Pro, and nothing else
    FD="$WORK/Fisher Dynamics"
    mkdir -p "$FD"
    if [ -f "$PDF" ]; then cp "$PDF" "$FD/REDLINE SYNTH Instructions.pdf"; else echo "warning: $PDF not found, installing without the instructions" >&2; fi
    ditto -c -k --keepParent "$FD" "$STAGE/Fisher Dynamics.zip"
fi
if [ -n "$APP" ]; then
    FD="$WORK/Fisher Dynamics"
    mkdir -p "$FD"
    ditto "$APP" "$FD/$(basename "$APP")"
    sign_bundle "$FD/$(basename "$APP")" app
    if [ -f "$PDF" ]; then cp "$PDF" "$FD/REDLINE SYNTH Instructions.pdf"; else echo "warning: $PDF not found, installing without the instructions" >&2; fi
    GUIDE="$(dirname "$PDF")/REDLINE SYNTH App Guide.pdf"
    if [ -f "$GUIDE" ]; then cp "$GUIDE" "$FD/REDLINE SYNTH App Guide.pdf"; fi
    # guides for other DAWs (Ableton Live, FL Studio, Cubase, Pro Tools, any VST3 host)
    GUIDES="${GUIDES_DIR:-$(dirname "$PDF")/guides}"
    if [ -d "$GUIDES" ]; then mkdir -p "$FD/DAW Guides"; cp "$GUIDES"/*.pdf "$FD/DAW Guides/"; fi
    ditto -c -k --keepParent "$FD" "$STAGE/Fisher Dynamics.zip"
fi
pkgbuild --root "$WORK/root" --identifier com.fisherdynamics.neoredline.au --version "$VER" \
         --install-location / --scripts "$HERE/installer/scripts" "$WORK/NEO-REDLINE-AU.pkg" >/dev/null
sed -E "s/(pkg-ref id=\"[^\"]+\" version=)\"[0-9.]+\"/\1\"$VER\"/" "$HERE/$DIST" > "$WORK/distribution.xml"
productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" \
             --resources "$HERE/$RES" "$WORK/unsigned.pkg" >/dev/null
sign_pkg "$WORK/unsigned.pkg" "$OUT/$NAME"
rm -rf "$WORK"
echo "$OUT/$NAME"
