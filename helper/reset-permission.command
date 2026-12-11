#!/bin/bash
# Clears macOS's stale Accessibility entry for NEO REDLINE Helper and asks again for the current build.
pkill -x NeoRedlineHelper 2>/dev/null
tccutil reset Accessibility com.fisherdynamics.neoredline.helper
sleep 1
open -g "$HOME/Applications/NEO REDLINE Helper.app"
echo "done"
