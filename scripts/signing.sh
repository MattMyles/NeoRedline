#!/bin/bash
# Shared by make_installer.sh and make_app_installer.sh (source it, don't run it).
#   SIGN_APP_ID  e.g. "Developer ID Application: Matthew Fisher (69XC9VDMF2)": signs apps and plugins for distribution
#   SIGN_PKG_ID  e.g. "Developer ID Installer: Matthew Fisher (69XC9VDMF2)": signs the .pkg
# Without them everything is signed ad hoc and the installer is unsigned (macOS then warns on first open).
SIGNING_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# sign_bundle <path> [with-entitlements]: re-signs a copy of an app or plug-in
sign_bundle()
{
    if [ -n "${SIGN_APP_ID:-}" ]; then
        local ent=()
        [ "${2:-}" = "app" ] && ent=(--entitlements "$SIGNING_DIR/app.entitlements")
        codesign --force --deep --options runtime --timestamp "${ent[@]}" --sign "$SIGN_APP_ID" "$1" >/dev/null
        codesign --verify --deep --strict "$1"
    else
        codesign --force --deep --sign - "$1" >/dev/null 2>&1 || true
    fi
}

# sign_pkg <unsigned.pkg> <output.pkg>
sign_pkg()
{
    if [ -n "${SIGN_PKG_ID:-}" ]; then
        productsign --sign "$SIGN_PKG_ID" --timestamp "$1" "$2" >/dev/null
    else
        cp "$1" "$2"
    fi
}
