# Status — where things stand

*Last updated: 12 December 2026, about 00:30 (New York time).*

## Released

**v1.0.0**, published 11 Dec 2026: https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0

## On `main`, not yet released (planned v1.1.0)

| Feature | Engine tests | Built in CI | Verified in Logic |
|---|---|---|---|
| Sidechain dropdown: Gate / Pump (CC11, CC7) / Trigger | ✅ | ✅ | not yet |
| SAVE / LOAD `.nrseq` sequences, preset bar (top middle) with demos | ✅ (save/load round trip in Snapshot) | ✅ | not yet |
| Demo 1 – Test Sequence, Demo 2 – Rhythm Variation (Matt's own sequences) | ✅ | ✅ | not yet |
| Space stops the sequence preview; ⌃ Space (or ⇧ Space) restarts it from the top | n/a | ✅ | not yet |
| DROP MIDI **drag** onto the timeline | ✅ (export) | ✅ | ✅ worked from the DEV build; unreliable from some plugin windows |
| DROP MIDI **click** via NEO REDLINE Helper (playhead, or after an existing region) | n/a | ✅ | ✅ dropped on Inst 1 at bar 1, 11 Dec 12:36 |
| ON TIMELINE standby (was PRINTED) after DROP MIDI or a live recording; any edit wakes it; REC shown while Logic records (12 Dec) | ✅ | pending | not yet. REC detection depends on Logic answering `transportStateProc2` |
| APPLY TO: SEQUENCE / SLOT / ↺ (octave, velocity, voicing, inversion per slot) | ✅ | ✅ | not yet |
| Full-width 6-octave keyboard (SLOT OCT box removed) | n/a | ✅ | not yet |
| OUTPUT column: MIX (wet/dry), LEVEL (VIA VEL/CC7/CC11), CHANNEL; window 1280×900 | ✅ (mix maths) | ✅ (MIX/LEVEL commit); VIA switch commit `748366c` was running at handoff | MIX and the faders seen by Matt; LEVEL via CC7 did nothing on Massive X, which led to VIA VEL. VIA VEL not yet tried |
| Transitions: CUT, GLITCH, SLIDE, FADE, STRUM, TAPE STOP (double-click the diamond) | ✅ | ✅ | not yet |
| "?" info popup next to DROP MIDI | n/a | ✅ | not yet |

"Verified in Logic" means seen working in Matt's Logic, not just compiled. Installed on his Mac at the time of writing: a 1.1.0 build with the OUTPUT column but without the LEVEL VIA switch. The code for the switch is pulled into `~/Documents/DEV/NeoRedLine`; to install it, Matt runs `build.command` (password), then quits Logic with ⌘Q and reopens it.

## Next steps

1. Matt runs `build.command`, restarts Logic, and tries LEVEL with VIA VEL on Massive X, plus APPLY TO, transitions and the ? popup. Fix whatever comes up.
2. Check that the transition popup (a `CallOutBox` inside the plugin window) opens, closes on Esc and on clicking outside, inside Logic's out-of-process plugin window.
3. Check SLIDE and TAPE STOP with an instrument whose pitch-bend range is known (Logic's instruments default to ±2; many synths can be set to ±12).
4. Cut release v1.1.0 once Matt is happy: move CHANGELOG "Unreleased" to `[1.1.0]`, then publish a GitHub release tagged `v1.1.0` on `main`.
5. Other ideas are listed in `ROADMAP.md`.

## Known issues and gotchas

- **LEVEL is MIDI-only.** NEO only outputs MIDI, so LEVEL can't change audio volume directly. It works through the VIA switch:
  - VEL (default) scales note velocity. Some sounds also get darker, and patches with velocity turned off (organs, some pads) don't respond.
  - CC7 and CC11 only work on instruments that respond to them. Massive X, Serum and Vital ignore them unless MIDI-learned.
  - Matt doesn't want a companion audio plugin (12 Dec): NEO stays a single MIDI FX plugin. For a pure volume change, use Logic's channel fader.
- **Plugin settings "not changing" when switching tracks** is Logic's plugin-window **Link** button (the chain icon at the top right of the plugin window), not a bug. With Link off, the window stays on the track it was opened from. Turned on for Matt on 11 Dec, and confirmed working.
- **Recording with R:** Logic never records MIDI FX output by default. The user picks **Record MIDI to Track Here** on NEO's slot once per track, then presses R. NEO detects the end of the recording (if it played notes into it) and goes quiet (ON TIMELINE). The detection needs `cmake/patch_juce.cmake`, which is applied at configure time to the local or fetched JUCE. If Logic doesn't report recording, REC never lights and the user clicks ON TIMELINE by hand. A virtual MIDI port was offered on 12 Dec but not built: it's unclear whether Logic's sandboxed host allows it, and it needs loop protection.
- **The flow is "build it, drop it, or record it live"** (Matt, 12 Dec). Keep it that simple; no extra switches. The parameter is still called `printed` internally, for saved-state compatibility.
- **Looping:** the sequence already loops for as long as Logic (or the ⌃ Space preview) plays. It only stops when it's PRINTED (ON TIMELINE, after DROP MIDI or a live recording) or when Logic stops. A "play once" mode was offered on 12 Dec but not requested.

- **Fixed 11 Dec: the installer could install into the wrong copy.** Installer packages are relocatable by default, so Installer updated the freshly built copy in `build/` instead of `/Library/Audio/Plug-Ins/Components`. A non-relocatable package then failed with "no software found to install". The installer now ships the plugin as a zip in `/Library/Application Support/Fisher Dynamics/NEO REDLINE/`, and `installer/scripts/postinstall` unpacks it into `/Library/Audio/Plug-Ins/Components`, so Installer's bundle logic is out of the way. To check what Logic will load, look at the date of `/Library/Audio/Plug-Ins/Components/NEO REDLINE.component`.

- **CI macOS job sometimes hits the 15-minute timeout.** Two runs were cancelled on 11 Dec; later runs passed unchanged. If it repeats, raise `timeout-minutes` for the macOS job in `.github/workflows/build.yml`.
- **Dragging out of the plugin window** depends on how Logic hosts the plugin (out of process), and didn't drop reliably from the release plugin. That's why the click path through the helper exists.
- **The helper drives Logic's UI.** It relies on Logic's Accessibility tree: track headers `Track N “name”`, regions with help text `Region starts at X bars … ends at Y`, the control-bar "Playhead Position" sliders, the File → Import → MIDI File… dialog and its Go To sheet. A Logic update could change these; check `~/Library/Logs/NEO REDLINE Helper.log` first. It only sends keys while Logic's Import dialog has keyboard focus, and it gives up after 60 seconds.
- **The Accessibility permission for the helper** is tied to its signature. It's signed with the local "NEO REDLINE Local Signing" certificate, so rebuilds keep it. If it breaks: `helper/reset-permission.command`, then Matt switches the helper on.
- **Pitch bend range:** SLIDE and TAPE STOP send pitch bend. The plugin can't read the instrument's bend range, so the user sets "Bend range" to match.
- **FADE and Pump share the controller** (CC11, or CC7 with Pump CC7); their levels multiply.
- **Transitions are skipped in sidechain Trigger mode.** DROP MIDI renders Trigger mode as held chords.

## Matt's environment

- Mac: Apple Silicon MacBook Pro running macOS 26, with Logic Pro and Xcode installed. There's no Apple Developer signing identity, so the helper uses the local self-signed one.
- Logic test project: `~/Music/Logic/Project 2.logicx`. As of 12 Dec, Track 1 "Inst 1" has NEO // REDLINE in its MIDI FX slot and Native Instruments **Massive X** as its instrument. Earlier it was Super 8, which isn't activated, so don't activate Super 8. Track 2 "Deluxe Classic" also has NEO // REDLINE on it.
- Plugins install to `/Library/Audio/Plug-Ins/Components/NEO REDLINE.component` (release, via the installer) and `~/Library/Audio/Plug-Ins/Components` (DEV build).
