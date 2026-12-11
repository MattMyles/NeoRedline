#!/bin/bash
# Sends the captured 4-bar sequence to NEO REDLINE Helper exactly like the plugin's DROP MIDI button does.
cd "$(dirname "$0")"
exec > >(tee test-drop.log) 2>&1
echo "before: $(pgrep -lx NeoRedlineHelper)"
pkill -x NeoRedlineHelper; sleep 0.5
MID="../sequences/NEO REDLINE - Captured 2026-12-11 0335.mid"
B64=$(base64 < "$MID" | tr -d '\n=' | tr '+/' '-_')
open -a "Logic Pro"
sleep 1
open -g -a "$HOME/Applications/NEO REDLINE Helper.app" "neoredline://drop?len=4&name=NEO%20REDLINE%20test%20drop&midi=$B64"
echo "open exit: $?"
sleep 2
echo "after: $(pgrep -lx NeoRedlineHelper)"
sleep 20
tail -12 ~/Library/Logs/"NEO REDLINE Helper.log"
