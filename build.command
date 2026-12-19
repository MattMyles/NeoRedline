#!/bin/bash
# NEO // REDLINE — build the Audio Unit and its macOS installer.
# Double-click this file in Finder (or run it in Terminal).
set -e
cd "$(dirname "$0")"
echo ""
echo "=========================================="
echo "  NEO // REDLINE  //  ネオ・レッドライン"
echo "=========================================="

# 1. Xcode
if ! xcodebuild -version >/dev/null 2>&1; then
  if [ -d /Applications/Xcode.app ]; then
    echo "Pointing command-line tools at Xcode (asks for your password once)..."
    sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
  else
    echo "Xcode is required. Install it from the App Store, then run this again."; exit 1
  fi
fi

# 2. CMake (Homebrew, or a private pip install if Homebrew isn't there)
CMAKE="$(command -v cmake || true)"
if [ -z "$CMAKE" ]; then
  if command -v brew >/dev/null 2>&1; then
    brew install cmake; CMAKE="$(command -v cmake)"
  else
    python3 -m pip install --user --quiet cmake
    CMAKE="$(python3 -c 'import cmake, os; print(os.path.join(cmake.CMAKE_BIN_DIR, "cmake"))')"
  fi
fi
echo "Using $CMAKE"

# 3. Build (downloads JUCE the first time)
"$CMAKE" -B build -G Xcode -DNR_COPY_AFTER_BUILD=OFF
"$CMAKE" --build build --config Release --target NeoRedline_AU RedlineSynth_AU RedlineSynth_Standalone -- -quiet

# 4. NEO REDLINE Helper (one-click DROP MIDI): builds into ~/Applications, no password needed
bash helper/build-helper.command || echo "(helper build failed - DROP MIDI still works by dragging)"

# 5. Installer
PKG="$(scripts/make_installer.sh "build/NeoRedline_artefacts/Release/AU/NEO REDLINE.component" dist "" "build/RedlineSynth_artefacts/Release/AU/REDLINE SYNTH.component" "build/RedlineSynth_artefacts/Release/Standalone/REDLINE SYNTH.app")"
echo ""
echo "Built installer: $PKG"
echo "Opening it now - follow the steps to install into Logic Pro."
open "$PKG"
echo "In Logic: MIDI FX slot -> Audio Units -> Fisher Dynamics -> NEO // REDLINE"
echo "          Instrument slot -> AU Instruments -> Fisher Dynamics -> REDLINE SYNTH"
echo "Standalone app and instructions: /Applications/Fisher Dynamics"
