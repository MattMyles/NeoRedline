#!/bin/bash
# Builds NEO REDLINE Helper.app into ~/Applications and registers its neoredline:// URL scheme.
set -e
cd "$(dirname "$0")"
pkill -x NeoRedlineHelper 2>/dev/null || true
APP="$HOME/Applications/NEO REDLINE Helper.app"
rm -rf build-helper && mkdir -p build-helper
swiftc -O -target arm64-apple-macos11 -o build-helper/NeoRedlineHelper NeoRedlineHelper.swift -framework Cocoa -framework ApplicationServices
mkdir -p "$HOME/Applications"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS"
cp Info.plist "$APP/Contents/Info.plist"
cp build-helper/NeoRedlineHelper "$APP/Contents/MacOS/"
xattr -cr "$APP"
# Sign with a stable local identity so the Accessibility permission survives rebuilds
# (ad-hoc signatures change every build, and macOS then forgets the permission).
CERT="NEO REDLINE Local Signing"
if ! security find-certificate -c "$CERT" >/dev/null 2>&1; then
  echo "Creating local signing certificate: $CERT"
  T=$(mktemp -d)
  cat > "$T/cfg" <<EOT
[req]
distinguished_name=dn
prompt=no
[dn]
CN=$CERT
[ext]
keyUsage=critical,digitalSignature
extendedKeyUsage=critical,codeSigning
basicConstraints=critical,CA:false
EOT
  /usr/bin/openssl req -x509 -newkey rsa:2048 -nodes -keyout "$T/key.pem" -out "$T/cert.pem" -days 3650 -config "$T/cfg" -extensions ext 2>/dev/null
  /usr/bin/openssl pkcs12 -export -inkey "$T/key.pem" -in "$T/cert.pem" -out "$T/id.p12" -passout pass:neoredline
  security import "$T/id.p12" -k "$HOME/Library/Keychains/login.keychain-db" -P neoredline -T /usr/bin/codesign
  rm -rf "$T"
fi
if codesign --force --sign "$CERT" --identifier com.fisherdynamics.neoredline.helper "$APP" 2>/tmp/nr_cs.txt; then
  echo "Signed with $CERT"
else
  cat /tmp/nr_cs.txt; echo "Falling back to ad-hoc signing (re-allow Accessibility after each rebuild)"
  codesign --force --sign - --identifier com.fisherdynamics.neoredline.helper "$APP"
fi
codesign -dr - "$APP" 2>&1 | tail -1
LSR=/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister
"$LSR" -f -R -trusted "$APP"
open -g "$APP"   # first launch registers the neoredline:// scheme (and asks for Accessibility if needed)
echo "Installed: $APP"
echo "First use: allow 'NEO REDLINE Helper' in System Settings > Privacy & Security > Accessibility."
