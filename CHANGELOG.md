# Changelog

All notable changes to NEO // REDLINE. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

- **iPad (AUv3) stays free and source-only.** `scripts/build_ipad.sh` takes `BUNDLE_ID` (the new CMake option `NR_SYNTH_BUNDLE_ID`) so anyone can build and sign it with their own Apple developer team; the README explains how. It is not on the App Store and not in the release downloads.

- **iPad: pop-up menus work.** The preset lists, the arpeggio/sidechain dropdown and the REC TAKE menu didn't open on iPad, because an app extension can't open its own windows. On iPad they are now drawn inside the plugin's window. Desktop is unchanged. Checked by Matt on his iPad Pro (standalone container app, and in Logic Pro for iPad).

## [1.1.4] - 2026-12-20

- **Guides for other DAWs** (PDF, 7 pages each, in the style of the app): **Ableton Live**, **FL Studio**, **Cubase**, **Pro Tools** and **Any VST3 Host** (`docs/guides/`, built by `docs/tutorial/build_daw_guides.py`). Each says what works in that DAW, how to install and find the plugins, how to set up, how to bring the chords in as MIDI, and troubleshooting. They were written from each DAW's own documentation and have **not been tested inside the DAWs**; the guides say so. In short: REDLINE SYNTH works as an instrument in Live, FL Studio and Cubase; NEO // REDLINE (MIDI effect) can't be used live in Live or Cubase, and in FL Studio only through wrapper ports (untried); Pro Tools loads AAX only, so its guide uses MIDI files.
- **The full Mac installer now also installs the VST3 versions** of both plugins (`/Library/Audio/Plug-Ins/VST3`, signed) and the DAW guides (`/Applications/Fisher Dynamics/DAW Guides`). The standalone-app installer is unchanged: no DAW guides.
- **Windows and Linux: one suite zip each** (`NEO-REDLINE-Suite-Windows-VST3.zip`, `NEO-REDLINE-Suite-Linux-VST3.zip`) replaces the four separate zips. Each holds both `.vst3` plugins, `INSTALL.txt` and `DAW Guides` (all five on Windows; only the generic guide on Linux, because those DAWs don't run on Linux). There is still no Windows or Linux installer.
- **Signed and notarized Mac installers.** The two Mac installers are signed with Developer ID (app, plugins and VST3s with the hardened runtime; `.pkg` with Developer ID Installer) and notarized by Apple, so macOS opens them without the "unidentified developer" warning. Tooling: `scripts/release_signed.sh`, `signing.sh`, `notarize.sh`. GitHub's own builds stay unsigned; the signed installers are made on Matt's Mac and uploaded to the release.

## [1.1.3] - 2026-12-20

- Version bump while the signing work was finished; no change for users of the plugins.

## [1.1.2] - 2026-12-19

- **One download for the standalone app.** `REDLINE-SYNTH-macOS-Standalone.pkg` (the old `REDLINE-SYNTH-App-Installer.pkg`, renamed) is now the only standalone download; the separate `REDLINE-SYNTH-macOS-Standalone.zip` is gone. The installer puts the app and both PDFs (`REDLINE SYNTH App Guide.pdf` and `REDLINE SYNTH Instructions.pdf`) in `/Applications/Fisher Dynamics`.

- **`REDLINE SYNTH App Guide.pdf`**, a 13-page guide to the standalone app for people who don't use a DAW: SYNTH tab first (choose a sound, test notes), then SEQUENCER (build a progression), then playing, arpeggio, glides, saving and MIDI import/export. Both Mac installers put it in `/Applications/Fisher Dynamics` next to `REDLINE SYNTH Instructions.pdf` (the Logic Pro guide).

## [1.1.1] - 2026-12-19

New in this version: the SYNTH page's test keyboard, IMPORT .MID in the standalone app, the updated instructions PDF, and the iPad (AUv3) source (not in the downloads). The entries below that mention these were first listed under 1.1.0.

## [1.1.0] - 2026-12-19

### Added
- **Arpeggiator**, in the sidechain dropdown (now titled SIDECHAIN + ARP): **Arp Up**, **Down**, **Up-Down** and **Random**, with RATE, GATE and OCTAVES (1 to 3). It plays the chord's notes one at a time, starts again at each slot, and is included in DROP MIDI and REC TAKE. In both plugins.
- **Curve editor for transitions.** The transition popup now draws SLIDE, TAPE STOP and FADE as a curve with two draggable dots (left/right sets the length, up/down the amount or depth), and sketches GLITCH, STRUM and CUT.
  - **SLIDE (glide):** a new **AMOUNT** (AUTO to the next root, or a fixed number of semitones, which also works into the same chord or a rest) and a new **CURVE** (Smooth, Linear, Sharp, Early, Late, Dive). Slots without a choice use **Smooth** for SLIDE, so slides now ease in and out; TAPE STOP and FADE keep the curves they had.
  - **TAPE STOP** and **FADE** also take a CURVE.
- **REDLINE SYNTH**, a second plugin: NEO // REDLINE's chord sequencer with a built-in synthesizer, as an Audio Unit instrument, a VST3 and (on macOS) a standalone app. NEO // REDLINE itself is unchanged and stays a MIDI FX plugin.
  - **SEQUENCER | SYNTH** tabs in the header. The SYNTH page has a 16-voice Juno-style synth: saw, pulse, triangle, sub and noise; PWM from hand, LFO or envelope; detune SPREAD; high-pass and 24 dB/oct resonant low-pass; two ADSR envelopes; LFO; and chorus I, II and I+II.
  - **36 factory sounds**, each with a Japanese sub-label, in sets of a Lead, a Chord and a Bass: four Synthwave sets, two Outrun sets, and one each for City Pop, Chip Tune, Italo Disco, Future Funk, Darksynth and Vaporwave. An EDITED tag shows when you've changed a loaded sound.
  - Responds to velocity, pitch bend, mod wheel, sustain pedal, and CC7 and CC11 (so LEVEL via CC, FADE and PUMP work).
  - Loading a sequence or demo leaves the sound alone. Sounds are saved with the project.
  - The macOS installer now installs both Audio Units.
  - **Standalone app with an icon.** The installer also puts **REDLINE SYNTH.app** (Intel and Apple Silicon) and **REDLINE SYNTH Instructions.pdf** into **/Applications/Fisher Dynamics**. The app has a new icon (`assets/AppIcon.svg`: a crimson sun over a grid, with the // from the wordmark). The app is signed ad hoc, not notarized.
  - **App-only installer**, `REDLINE-SYNTH-macOS-Standalone.pkg`: installs just the app and the instructions into `/Applications/Fisher Dynamics`, with no Audio Units (`scripts/make_app_installer.sh`). The full `NEO-REDLINE-Installer.pkg` stays the one that installs all the NEO plugins (and the app too). Built by GitHub Actions and attached to releases next to it.
  - **iPad (AUv3), first version.** REDLINE SYNTH also builds as an Audio Unit extension for Logic Pro for iPad (`scripts/build_ipad.sh <TEAM ID>`; iPad only, iPadOS 16 or later). The window scales to the space Logic gives it. On iPad, DROP MIDI opens the Export MIDI dialog instead. Only the instrument is built for iPad, because Apple's guide lists Audio Unit Extensions under instruments and effects, not MIDI FX. Right-click shortcuts have no touch equivalent yet. It is signed and installs on an iPad, but it has not yet been tried in Logic Pro for iPad, and it is not part of the release downloads.
  - **Test keyboard on the SYNTH page.** There, the keyboard now plays the sound while you hold a key (slide across keys to play a run) and never changes the chords. A **PLAY | EDIT NOTES** switch at the top right of the keyboard turns key-clicks back into note edits; the SEQUENCER tab is always in EDIT NOTES.
  - **IMPORT .MID in the standalone app (and iPad)**, in the place of DROP MIDI, which needs Logic's timeline. It reads a MIDI file as a chord sequence (up to 8 bars, 4/4; notes played together become a chord, plain chords are recognised by name, other notes are kept as custom notes; an arpeggio inside a bar becomes one chord; drums skipped) and replaces the current sequence. EXPORT .MID stays.
  - **REDLINE SYNTH Instructions.pdf**, a 15-page guide in the style of the app (`docs/tutorial/build_tutorial.py` builds it).
  - On GitHub Actions the macOS build now passes `CMAKE_OSX_ARCHITECTURES` explicitly: the default set in `CMakeLists.txt` never took effect, so earlier builds were for the build machine's architecture only.
  - 32 new engine checks of the synth, a plugin-level test of every factory sound, and `RedlineSynthRender`, which writes a WAV preview of every factory sound.
- **REC TAKE** captures the actual notes, velocity, pitch bend, and controller changes NEO sends during host playback. Stop Logic, then use **TAKE READY** to place it on the selected track or save it as a MIDI file. This does not require Logic's **Record MIDI to Track Here** setting or a REC signal from the host.
- **Sidechain dropdown** under the chord grid:
  - **Gate:** rhythmic stabs. Rate 1/4. to 1/32, including dotted and triplet values; gate length 5–100%.
  - **Pump (CC11)** and **Pump (CC7):** duck and swell as MIDI expression or volume, with rate, depth and release. The controller resets to 127 when the transport stops.
  - **Trigger:** incoming notes on the track fire the current slot's chord at their velocity, and note-off releases it. Trigger notes don't reach the instrument. While the transport is stopped, the selected slot plays.
  - All sidechain settings are automatable and saved with the project.
- **Preset bar** in the top middle of the header: ◀ ▶ step through presets, and clicking the name opens a menu with the demo sequences, your saved sequences (`~/Music/NEO REDLINE/Sequences`), *Save As…* and *Load from file…*. The current preset's name is saved with the project.
- **SAVE / LOAD** sequences as `.nrseq` files (default folder `~/Music/NEO REDLINE/Sequences`).
- **DROP MIDI** handle: drag the sequence onto a track in the timeline. **EXPORT .MID** saves it as a file. The export uses the playback engine, so gate rhythms and pump CC curves are included.
- **Two demo sequences** built into the plugin for every user:
  - **Demo 1 - Test Sequence:** A 7sus2 → F maj9 → C maj → G maj, with keyboard edits.
  - **Demo 2 - Rhythm Variation:** the same progression with split bars (quarters, halves, quarters, halves).

  Pick them from **LOAD → DEMO SEQUENCES**, or from Logic's plug-in settings menu. They also ship as `.nrseq` files in `presets/`.
- **OUTPUT column** (right edge, window now 1280 px wide):
  - **MIX** (wet/dry) balances NEO's chords against the notes coming into the plugin. In the middle you get both at full; toward the ends each side's velocity fades out.
  - **LEVEL** sets output level. A **VIA** switch under it picks the method:
    - **VEL** (default) scales note velocity, so it works on almost any instrument.
    - **CC7** sends volume.
    - **CC11** sends expression.
    - Many synths (Massive X, Serum, Vital) ignore CC7/CC11 unless you MIDI-learn them, which is why VEL is the default.
  - Double-click either fader to reset it.
  - CHANNEL moves here.
  - Both apply to DROP MIDI too.
- **Transitions between segments.** Each segment has a diamond at its start on the timeline (the first one is the loop wrap). Double-click it to open a popup; click outside or press Esc to close it.
  - **CUT:** a straight change, the default.
  - **GLITCH:** stutters the outgoing chord. Length, Rate.
  - **SLIDE:** pitch-bends toward the next root. Length, Bend range.
  - **FADE:** fades out and back in on CC11. Length, Depth.
  - **STRUM:** rolls the next chord's notes in. Speed, Up/Down.
  - **TAPE STOP:** pitch and volume dive into the change. Length, Bend range.

  Transitions are saved with the project and included in DROP MIDI. They're not applied in sidechain Trigger mode. Fade multiplies with Pump when both are on.
- **?** next to DROP MIDI explains what it does, and how to record a performance with Logic's *Record MIDI to Track Here*.
- **APPLY TO: SEQUENCE | SLOT | ↺** in the SLOT panel's title bar: choose whether the OCTAVE, VELOCITY, VOICING and INVERSION controls change the whole sequence or only the selected slot.
  - In SLOT mode, a slot's own values show a SLOT tag. Right-click one to make it follow the sequence again, or use ↺ to reset all of them.
  - Slots with their own velocity, voicing or inversion are tagged SET on the timeline.
  - Per-slot settings are saved with the project, in `.nrseq` files, and in MIDI exports.
- **One-click DROP MIDI** using the new **NEO REDLINE Helper** app: the region lands on the selected track at the playhead, or right after a region that's in the way. Dragging the handle still works.
- **ON TIMELINE state:** using DROP MIDI switches the plugin to standby while Logic plays, so the dropped region isn't doubled and the loop doesn't run on past it. The status box shows **ON TIMELINE** (formerly PRINTED). Any edit in NEO wakes it again, as does clicking ON TIMELINE.
- NEO no longer goes into standby just because Logic stopped recording; a stop does not prove Logic saved MIDI. For live takes, choose standby after placement if you want to hear only the saved region.
- The **?** guide is laid out as 1 Build it / 2 Drop it / 3 Record it live. It's an automatable parameter and is saved with the project.
- 25 new engine tests (122 in total).

### Fixed
- Improved AU recording-state detection when Logic supplies only the newer transport callback. In Logic testing, Musical Typing recorded, but NEO's audible free-running chords didn't land in the MIDI region. ON TIMELINE passes timeline MIDI through without Trigger intercepting it or MIX/LEVEL scaling it again.
- Switching chord slots during playback no longer queues an audition that can play after you stop. Clicking another slot while stopped replaces the previous audition immediately.
- The macOS installer could "update" a copy of the plugin in the build folder instead of the one in `/Library/Audio/Plug-Ins/Components`, so Logic kept the old version. The installer now carries the plugin as a zip and unpacks it into the Audio Units folder after installing, replacing any older copy.

### Changed
- Version 1.1.0 (Audio Unit and installer), so macOS and Logic pick it up as a new version.
- The velocity control moves in steps of 5.
- The SLOT OCT box is gone; per-slot octave is now OCTAVE in SLOT mode. The keyboard runs the full width and shows 6 octaves (C2–C8).
- **Space** starts and stops the sequence preview; **⌃ Control-Space** or **⇧ Space** restarts it from the top. The **SEQUENCE** button also starts and stops it.
- Removed the **Play Chord** button. With playback stopped, click a chord slot or a key on the piano keyboard to audition it directly.
- The chord grid panel is shorter, to make room for the sidechain strip.

## [1.0.0] - 2026-12-11

First public release: [GitHub release v1.0.0](https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0).

### Added
- MIDI FX chord sequencer: Audio Unit MIDI processor (`aumi`) for Logic Pro, plus VST3 for macOS, Windows and Linux.
- 12 roots × 52 chord types in seven families: triads, 6ths, 7ths, added-tone, 9ths, 11ths, 13ths/altered.
- Chord stacking on one root (shift-click or the STACK button).
- 5-octave virtual keyboard showing the current chord; click to add or remove notes. Edits follow the root.
- Up to 8 bars. Each bar can hold 1, 2 or 4 slots (whole, half or quarter bar).
- Global octave (Logic numbering, C3 = MIDI 60) and a −3…+3 octave shift per slot.
- Voicing (Close / Spread / Bass+), inversion 0–3, velocity and MIDI channel.
- Host-synced playback with sample-accurate slot changes, looping, jump detection and retrigger on live edits.
- Chord audition while stopped. **Space** holds the current chord; **⇧/⌘ Space** plays the whole sequence on an internal clock. ▶ CHORD / ▶ SEQUENCE buttons do the same.
- Copy / paste / clear slots; right-click clears a slot.
- Incoming MIDI passes through to the instrument.
- Pattern and settings are saved with the project.
- Akira-inspired interface in light crimson, with Japanese sub-labels and the window at 90% opacity.
- Listed in Logic under **Audio Units → Fisher Dynamics → NEO // REDLINE**.
- macOS `.pkg` installer and a `build.command` one-click builder.
- `build-dev.command`: a separate **NEO // REDLINE DEV** plugin with on-screen DSP and MIDI counters.
- 97 engine unit tests, and a headless UI snapshot tool.
- GitHub Actions CI on macOS, Windows and Linux, with `auval` validation. Release downloads are attached automatically.

### Fixed during development
- Japanese labels rendered as mojibake; fixed with UTF-8 string literals.
- Windows build failed on `__builtin_popcountll`; replaced with a portable popcount.
- The installer's welcome page showed garbled Japanese; fixed by declaring UTF-8.
- CI moved to `macos-latest` after the `macos-14` runners were retired.

[Unreleased]: https://github.com/MattMyles/NeoRedline/compare/v1.1.4...HEAD
[1.1.4]: https://github.com/MattMyles/NeoRedline/compare/v1.1.3...v1.1.4
[1.1.3]: https://github.com/MattMyles/NeoRedline/compare/v1.1.2...v1.1.3
[1.1.2]: https://github.com/MattMyles/NeoRedline/compare/v1.1.1...v1.1.2
[1.1.1]: https://github.com/MattMyles/NeoRedline/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/MattMyles/NeoRedline/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0
