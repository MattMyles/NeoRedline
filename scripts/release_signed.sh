#!/bin/bash
# Build the three macOS installers (Audio Units, standalone app, full suite) signed with Developer ID, notarize and staple them.
# usage: scripts/release_signed.sh <dir with the built artefacts: "Release" folders of NeoRedline and RedlineSynth> [output dir]
#   e.g. scripts/release_signed.sh build dist/signed        (a universal build: -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
# Needs the "Developer ID Application" and "Developer ID Installer" certificates in your keychain, and (to notarize)
# the notarytool credentials described in scripts/notarize.sh. NOTARIZE=0 builds and signs only.
set -e
B="${1:?usage: scripts/release_signed.sh <build dir> [output dir]}"; OUT="${2:-dist/signed}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
export SIGN_APP_ID="${SIGN_APP_ID:-Developer ID Application: Matthew Fisher (69XC9VDMF2)}"
export SIGN_PKG_ID="${SIGN_PKG_ID:-Developer ID Installer: Matthew Fisher (69XC9VDMF2)}"
NEO="$B/NeoRedline_artefacts/Release"; SYN="$B/RedlineSynth_artefacts/Release"
mkdir -p "$OUT"
PKG_KIND=full "$HERE/scripts/make_installer.sh" "$NEO/AU/NEO REDLINE.component" "$OUT" "" "$SYN/AU/REDLINE SYNTH.component" "$SYN/Standalone/REDLINE SYNTH.app"
PKG_KIND=au "$HERE/scripts/make_installer.sh" "$NEO/AU/NEO REDLINE.component" "$OUT" "" "$SYN/AU/REDLINE SYNTH.component"
"$HERE/scripts/make_app_installer.sh" "$SYN/Standalone/REDLINE SYNTH.app" "$OUT"
pkgutil --check-signature "$OUT/NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg" | sed -n 1,4p
if [ "${NOTARIZE:-1}" != "0" ]; then "$HERE/scripts/notarize.sh" "$OUT/NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg" "$OUT/NEO-REDLINE-macOS-AU-Installer.pkg" "$OUT/REDLINE-SYNTH-macOS-Standalone.pkg"; fi
