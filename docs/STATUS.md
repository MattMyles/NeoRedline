# Status — where things stand

*Last updated: 19 December 2026.*

## Released

**v1.0.0**, published 11 Dec 2026: https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0

## On `main`, not yet released (planned v1.1.0)

| Feature | Engine tests | Built in CI | Verified in Logic |
|---|---|---|---|
| Sidechain dropdown: Gate / Pump (CC11, CC7) / Trigger | ✅ | ✅ | not yet |
| SAVE / LOAD `.nrseq` sequences, preset bar (top middle) with demos | ✅ (save/load round trip in Snapshot) | ✅ | not yet |
| Demo 1 – Test Sequence, Demo 2 – Rhythm Variation (Matt's own sequences) | ✅ | ✅ | not yet |
| Space starts/stops the sequence preview; Play Chord removed; select slots without interrupting the loop | ✅ (audition handoff and timing) | not yet | not yet |
| DROP MIDI **drag** onto the timeline | ✅ (export) | ✅ | ✅ worked from the DEV build; unreliable from some plugin windows |
| DROP MIDI **click** via NEO REDLINE Helper (playhead, or after an existing region) | n/a | ✅ | ✅ dropped on Inst 1 at bar 1, 11 Dec 12:36 |
| REC TAKE captures the real performance on host playback; TAKE READY offers placement or export | ✅ (capture and MIDI smoke tests) | pending; local AU build passed | New workflow not tried yet. Previous native same-track recording was audible but captured only Musical Typing, not NEO. |
| APPLY TO: SEQUENCE / SLOT / ↺ (octave, velocity, voicing, inversion per slot) | ✅ | ✅ | not yet |
| Full-width 6-octave keyboard (SLOT OCT box removed) | n/a | ✅ | not yet |
| OUTPUT column: MIX (wet/dry), LEVEL (VIA VEL/CC7/CC11), CHANNEL; window 1280×900 | ✅ (mix maths) | ✅ (MIX/LEVEL commit); VIA switch commit `748366c` was running at handoff | MIX and the faders seen by Matt; LEVEL via CC7 did nothing on Massive X, which led to VIA VEL. VIA VEL not yet tried |
| Transitions: CUT, GLITCH, SLIDE, FADE, STRUM, TAPE STOP (double-click the diamond) | ✅ | ✅ | not yet |
| "?" info popup next to DROP MIDI | n/a | ✅ | not yet |
| Arpeggiator (Up, Down, Up-Down, Random) in the sidechain dropdown, both plugins | ✅ (order, timing, gate, octaves, restarts, block sizes, run under ASan; plus a plugin-level check from the dropdown's parameter through `processBlock`) | not yet | not yet |
| Transition curve editor: draggable length and amount dots; SLIDE amount (AUTO or semitones) and curve; CURVE for TAPE STOP and FADE | ✅ (curves, amounts, handoff; the popup's dragging, AUTO chip and type switch driven with mouse events in a test, and checked in snapshot images) | not yet | not yet |
| **REDLINE SYNTH**: separate instrument plugin (AU `aumu`, VST3, macOS standalone) with a built-in synth, SEQUENCER \| SYNTH tabs and 36 factory sounds | ✅ (synth checks; plugin-level test of every sound and the sequencer path; `auval -v aumu Nrsy Fsdy` passed locally) | not yet (CI updated, not run) | Matt listened to the WAV previews of the first 21 sounds and said they sound good (19 Dec). The 15 added later (Synthwave sets 2 to 4, Outrun sets 1 and 2) have only been measured. Not yet tried inside Logic |

"Verified in Logic" means seen working in Matt's Logic, not just compiled. Installed on his Mac at the time of writing: a 1.1.0 build with the OUTPUT column but without the LEVEL VIA switch. The code for the switch is pulled into `~/Documents/DEV/NeoRedLine`; to install it, Matt runs `build.command` (password), then quits Logic with ⌘Q and reopens it.

## Next steps

**REDLINE SYNTH check:** listen to the previews first (`dist/synth-previews/*.wav`, made by `RedlineSynthRender`), then install `dist/synth-test/NEO-REDLINE-Installer.pkg` (installs both Audio Units, plus the app and instructions in `/Applications/Fisher Dynamics`), restart Logic, and open **Instrument slot → AU Instruments → Fisher Dynamics → REDLINE SYNTH**. Check that a sound plays when you click a chord slot with Logic stopped, that the sequencer plays it in Logic, and that the sounds suit their style names. Tell me which sounds to change. The synth is our own design and has never been compared with a real Juno by ear.

**Live take check:** Arm **REC TAKE** with Logic stopped, start Logic playback with Cycle off, change a chord, then stop. Check **TAKE READY → Place take on selected Logic track** with the playhead returned to the starting bar. Verify the editable MIDI region contains both the original and edited chords. **Save take as MIDI file** is the fallback if the helper is unavailable.

1. Matt runs `build.command`, restarts Logic, and tries LEVEL with VIA VEL on Massive X, plus APPLY TO, transitions and the ? popup. Fix whatever comes up.
   Also try the new playback controls with Logic stopped: click a filled slot, press Space, click another slot while the sequence loops, then press Space again to stop.
2. Check that the transition popup (a `CallOutBox` inside the plugin window) opens, closes on Esc and on clicking outside, inside Logic's out-of-process plugin window.
3. Check SLIDE and TAPE STOP with an instrument whose pitch-bend range is known (Logic's instruments default to ±2; many synths can be set to ±12).
4. Cut release v1.1.0 once Matt is happy: move CHANGELOG "Unreleased" to `[1.1.0]`, then publish a GitHub release tagged `v1.1.0` on `main`.
5. Other ideas are listed in `ROADMAP.md`.

## Known issues and gotchas

- **LEVEL is MIDI-only.** NEO only outputs MIDI, so LEVEL can't change audio volume directly. It works through the VIA switch:
  - VEL (default) scales note velocity. Some sounds also get darker, and patches with velocity turned off (organs, some pads) don't respond.
  - CC7 and CC11 only work on instruments that respond to them. Massive X, Serum and Vital ignore them unless MIDI-learned.
  - On 12 Dec Matt declined an audio plugin inside NEO. On 19 Dec he asked for a separate synth instrument built from the same code (not started; name undecided). NEO // REDLINE itself remains MIDI-only. For a pure volume change, use Logic's channel fader.
- **Plugin settings "not changing" when switching tracks** is Logic's plugin-window **Link** button (the chain icon at the top right of the plugin window), not a bug. With Link off, the window stays on the track it was opened from. Turned on for Matt on 11 Dec, and confirmed working.
- **Live recording:** NEO now captures its own output with **REC TAKE**, independent of Logic's record tap. Placement uses the existing helper at the current playhead (or after an overlapping region); it doesn't silently mute NEO on a helper launch. Choose standby after verifying placement. A take is session-only until saved or placed.
- **The flow is "build it, drop it, or record it live"** (Matt, 12 Dec). Keep it that simple; no extra switches. The parameter is still called `printed` internally, for saved-state compatibility.
- **Looping:** the sequence loops while Logic plays (unless ON TIMELINE), or while NEO's sequence preview runs. Space toggles that preview when NEO has focus and Logic is stopped; the SEQUENCE button is the fallback if Logic takes the shortcut.

- **Fixed 11 Dec: the installer could install into the wrong copy.** Installer packages are relocatable by default, so Installer updated the freshly built copy in `build/` instead of `/Library/Audio/Plug-Ins/Components`. A non-relocatable package then failed with "no software found to install". The installer now ships the plugin as a zip in `/Library/Application Support/Fisher Dynamics/NEO REDLINE/`, and `installer/scripts/postinstall` unpacks it into `/Library/Audio/Plug-Ins/Components`, so Installer's bundle logic is out of the way. To check what Logic will load, look at the date of `/Library/Audio/Plug-Ins/Components/NEO REDLINE.component`.

- **CI macOS job sometimes hits the 15-minute timeout.** Two runs were cancelled on 11 Dec; later runs passed unchanged. If it repeats, raise `timeout-minutes` for the macOS job in `.github/workflows/build.yml`.
- **Dragging out of the plugin window** depends on how Logic hosts the plugin (out of process), and didn't drop reliably from the release plugin. That's why the click path through the helper exists.
- **The helper drives Logic's UI.** It relies on Logic's Accessibility tree: track headers `Track N “name”`, regions with help text `Region starts at X bars … ends at Y`, the control-bar "Playhead Position" sliders, the File → Import → MIDI File… dialog and its Go To sheet. A Logic update could change these; check `~/Library/Logs/NEO REDLINE Helper.log` first. It only sends keys while Logic's Import dialog has keyboard focus, and it gives up after 60 seconds.
- **The Accessibility permission for the helper** is tied to its signature. It's signed with the local "NEO REDLINE Local Signing" certificate, so rebuilds keep it. If it breaks: `helper/reset-permission.command`, then Matt switches the helper on.
- **REDLINE SYNTH is a second plugin, not a mode** (19 Dec). Its Audio Unit type is `aumu`, NEO // REDLINE's is `aumi`, and JUCE fixes one type per build, so Logic lists them in different slots. Both are built from the same `Source/` files; `NR_SYNTH=1` selects the synth build, and `SynthPanel.cpp` is only compiled into it. The synth's parameters all start with `s_` and are skipped when a sequence or demo is loaded, so a sequence never overwrites the sound.
- **Synth sounds are measured, not heard.** `RedlineSynthRender` checks level, brightness, attack and release for each sound, and the levels were matched by peak (0.5 on the sound's own test phrase). Whether "City Pop" sounds like city pop needs a listener.
- **iPad distribution decision (20 Dec, Matt):** the AUv3 stays free and on GitHub only, as source (`scripts/build_ipad.sh`, README). No App Store and no TestFlight for now, because of the AGPL/JUCE licence question (see HISTORY). Configure with a custom bundle ID was checked; a full build with another team or a free Apple ID was **not** tried.
- **iPad pop-up menus (20 Dec):** fixed (drawn inside the editor on iPad) and confirmed by Matt on his iPad. File dialogs (SAVE, LOAD, EXPORT, IMPORT) on iPad are not reported yet; they may need the same treatment.
- **iPad AUv3 (19 Dec):** REDLINE SYNTH builds and signs for iPad (team 69XC9VDMF2) and is installed on Matt's iPad Pro 12.9" (6th gen, iPadOS 27.3). The extension's plist says `aumu` / `Nrsy` / `Fsdy`, arm64, iPadOS 16+. **Not yet checked:** that it launches, that Logic Pro for iPad lists it, any sound, touch behaviour, and the window scaling. The iPad was locked when I tried to launch it. Touch has no right-click, so the right-click shortcuts (clear a slot by right-click, reset a SLOT value, cycle some buttons backwards) have no iPad equivalent yet. There's no CI job for the iPad build yet.
- **Test keyboard and IMPORT .MID (19 Dec):** checked with engine tests (importing a sequence's own MIDI gives the same notes in every slot; 239/239) and headless UI tests (a key click on the SYNTH page leaves the chord unchanged; EDIT NOTES makes it edit; a test key sounds and goes quiet when released). **Not yet tried by hand** in the standalone app: the file dialog, holding keys with a real mouse, and importing MIDI files from other software.
- **Signing (20 Dec):** Matt's Developer ID Application and Developer ID Installer certificates (team 69XC9VDMF2) are in his login keychain. `NOTARIZE=0 scripts/release_signed.sh` produced installers that `pkgutil` reports as signed, with the app signed with the hardened runtime; the signed app launched and ran for 8 s. Apple's check says "Unnotarized Developer ID" until the installers are notarized, which needs the notarytool credentials (Apple ID + app-specific password, `scripts/notarize.sh`) and has **not** been done. GitHub's builds stay unsigned.
- **DAW guides (20 Dec):** five PDFs in `docs/guides/`. Facts about each DAW come from its own documentation and vendor/forum answers (Live manual ch. 25, FL Studio manual, Avid Pro Tools Help, Steinberg forum). **Nobody has run the plugins inside Live, FL Studio, Cubase or Pro Tools.** Open questions the guides flag: FL Studio port routing for NEO // REDLINE, the DROP MIDI drag in non-Logic DAWs, Windows and Linux behaviour. The full Mac installer now installs the VST3s too (tested by unpacking its postinstall into temporary folders, not by running the installer).
- **Not verified locally:** the Windows and Linux builds (CI only), playing the standalone app with audio hardware and a MIDI keyboard (it launched and quit cleanly for 12 seconds from a temporary copy, and nobody has played it), the rewritten installer script on CI, and `auval` for the rebuilt NEO // REDLINE (the synth passed `auval -v aumu Nrsy Fsdy`). The chorus rates, the triangle wave and the SPREAD detune are our own choices, not Juno specifications.
- **Pitch bend range:** SLIDE and TAPE STOP send pitch bend. The plugin can't read the instrument's bend range, so the user sets "Bend range" to match.
- **FADE and Pump share the controller** (CC11, or CC7 with Pump CC7); their levels multiply.
- **Transitions are skipped in sidechain Trigger mode.** DROP MIDI renders Trigger mode as held chords.

## Matt's environment

- Mac: Apple Silicon MacBook Pro running macOS 26, with Logic Pro and Xcode installed. There's no Apple Developer signing identity, so the helper uses the local self-signed one.
- Logic test project: `~/Music/Logic/Project 2.logicx`. As of 12 Dec, Track 1 "Inst 1" has NEO // REDLINE in its MIDI FX slot and Native Instruments **Massive X** as its instrument. Earlier it was Super 8, which isn't activated, so don't activate Super 8. Track 2 "Deluxe Classic" also has NEO // REDLINE on it.
- Plugins install to `/Library/Audio/Plug-Ins/Components/NEO REDLINE.component` (release, via the installer) and `~/Library/Audio/Plug-Ins/Components` (DEV build).
