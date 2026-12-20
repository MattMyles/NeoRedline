#!/bin/bash
# Send signed installer(s) to Apple's notary service, wait for the result, and staple the ticket.
# usage: scripts/notarize.sh <file.pkg> [more.pkg ...]
# One-time setup (stores the credentials in your keychain; the app-specific password comes from account.apple.com):
#   xcrun notarytool store-credentials neoredline-notary --apple-id <your Apple ID> --team-id 69XC9VDMF2 --password <app-specific password>
set -e
PROFILE="${NOTARY_PROFILE:-neoredline-notary}"
for f in "$@"; do
    echo "Notarizing $f ..."
    xcrun notarytool submit "$f" --keychain-profile "$PROFILE" --wait
    xcrun stapler staple "$f"
    xcrun stapler validate "$f"
done
