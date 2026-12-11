#!/bin/bash
# NEO // REDLINE — build & install the Audio Unit MIDI FX for Logic Pro.
# Double-click this file in Finder (or run it in Terminal).
set -e
cd "$(dirname "$0")"
echo ""
echo "=========================================="
echo "  NEO // REDLINE  //  ネオ・レッドライン  build"
echo "=========================================="

# 1. Xcode
if ! xcodebuild -version >/dev/null 2>&1; then
  if [ -d /Applications/Xcode.app ]; then
    echo "Pointing command-line tools at Xcode (asks for your password once)…"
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

# 3. Build (downloads JUCE the first time if it isn't bundled)
"$CMAKE" -B build -G Xcode
"$CMAKE" --build build --config Release --target NeoRedline_AU -- -quiet

# 4. Make sure Logic sees the new component
COMP="$HOME/Library/Audio/Plug-Ins/Components/NEO REDLINE.component"
if [ ! -d "$COMP" ]; then
  cp -R "build/NeoRedline_artefacts/Release/AU/NEO REDLINE.component" "$HOME/Library/Audio/Plug-Ins/Components/"
fi
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

echo ""
echo "Validating with Apple's auval…"
if auval -v aumi Nrdl Mtts | tail -5 | grep -q "AU VALIDATION SUCCEEDED"; then
  echo "AU VALIDATION SUCCEEDED"
else
  auval -v aumi Nrdl Mtts | tail -20
fi
echo ""
echo "Installed: $COMP"
echo "In Logic: on a software-instrument track, click the MIDI FX slot → Audio Units → Matt → NEO // REDLINE."
echo "(If it isn't listed, open Logic Pro > Settings > Plug-in Manager and click Reset & Rescan Selection.)"
