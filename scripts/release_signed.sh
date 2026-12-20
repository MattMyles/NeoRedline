#!/bin/bash
# Build the two macOS installers signed with Developer ID, notarize and staple them.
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
NEO_VST3="$NEO/VST3/NEO REDLINE.vst3" SYN_VST3="$SYN/VST3/REDLINE SYNTH.vst3" "$HERE/scripts/make_installer.sh" "$NEO/AU/NEO REDLINE.component" "$OUT" "" "$SYN/AU/REDLINE SYNTH.component" "$SYN/Standalone/REDLINE SYNTH.app"
"$HERE/scripts/make_app_installer.sh" "$SYN/Standalone/REDLINE SYNTH.app" "$OUT"
pkgutil --check-signature "$OUT/NEO-REDLINE-Installer.pkg" | sed -n 1,4p
if [ "${NOTARIZE:-1}" != "0" ]; then "$HERE/scripts/notarize.sh" "$OUT/NEO-REDLINE-Installer.pkg" "$OUT/REDLINE-SYNTH-macOS-Standalone.pkg"; fi
