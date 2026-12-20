#!/bin/bash
# Build REDLINE SYNTH for iPad (an AUv3 instrument inside a container app), signed with your Apple Developer team.
# usage: [BUNDLE_ID=com.yourname.redlinesynth] scripts/build_ipad.sh <TEAM ID> [device id from "xcrun devicectl list devices" to install on]
# BUNDLE_ID: use your own if you are not Fisher Dynamics (the default one is registered to its team). The AUv3 extension gets
# "<BUNDLE_ID>.redlinesynthAUv3".
# Needs Xcode with its iOS platform installed (Xcode > Settings > Components) and your Apple account signed in
# (Xcode > Settings > Accounts). Only REDLINE SYNTH is built for iPad: Logic Pro for iPad lists Audio Unit
# Extensions as instruments and effects, so NEO // REDLINE (a MIDI FX plugin) is not built there.
set -e
TEAM="${1:?usage: scripts/build_ipad.sh <TEAM ID> [device id]}"; DEVICE="${2:-}"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
B="$HERE/build-ipad"
BID=(); [ -n "${BUNDLE_ID:-}" ] && BID=("-DNR_SYNTH_BUNDLE_ID=$BUNDLE_ID")
cmake -S "$HERE" -B "$B" -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DNR_COPY_AFTER_BUILD=OFF "${BID[@]}" >/dev/null
DEST="generic/platform=iOS"; [ -n "$DEVICE" ] && DEST="id=$DEVICE"
# Xcode may fail the first time with "Build input file cannot be found ... .mobileprovision": it has just created the
# provisioning profile. Running the same command again works.
xcodebuild build -project "$B/NEOREDLINE.xcodeproj" -scheme RedlineSynth_Standalone -configuration Release -destination "$DEST" \
    DEVELOPMENT_TEAM="$TEAM" CODE_SIGN_STYLE=Automatic -allowProvisioningUpdates -allowProvisioningDeviceRegistration -quiet \
  || xcodebuild build -project "$B/NEOREDLINE.xcodeproj" -scheme RedlineSynth_Standalone -configuration Release -destination "$DEST" \
    DEVELOPMENT_TEAM="$TEAM" CODE_SIGN_STYLE=Automatic -allowProvisioningUpdates -allowProvisioningDeviceRegistration -quiet
APP="$B/RedlineSynth_artefacts/Release/Standalone/REDLINE SYNTH.app"
echo "$APP"
if [ -n "$DEVICE" ]; then xcrun devicectl device install app --device "$DEVICE" "$APP"; fi
