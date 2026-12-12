# Changelog

All notable changes to NEO // REDLINE. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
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
- **Record it live:** NEO reads Logic's recording state, shows **REC** in the status box, and goes quiet (ON TIMELINE) when a recording it played into stops. This needs a small build-time patch to JUCE's AUv2 wrapper (`cmake/patch_juce.cmake`), which asks the host for `transportStateProc2` and reports `isRecording`.
- The **?** guide is laid out as 1 Build it / 2 Drop it / 3 Record it live. It's an automatable parameter and is saved with the project.
- 25 new engine tests (122 in total).

### Fixed
- The macOS installer could "update" a copy of the plugin in the build folder instead of the one in `/Library/Audio/Plug-Ins/Components`, so Logic kept the old version. The installer now carries the plugin as a zip and unpacks it into the Audio Units folder after installing, replacing any older copy.

### Changed
- Version 1.1.0 (Audio Unit and installer), so macOS and Logic pick it up as a new version.
- The velocity control moves in steps of 5.
- The SLOT OCT box is gone; per-slot octave is now OCTAVE in SLOT mode. The keyboard runs the full width and shows 6 octaves (C2–C8).
- **Space** now stops the sequence while it plays. When the sequence isn't playing, Space still holds the current chord.
- **⌃ Control-Space** (or ⇧ Space) always plays the sequence from the top of the loop, restarting it if it's already playing. It replaces ⌘ Space, which macOS gives to Spotlight.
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

[Unreleased]: https://github.com/MattMyles/NeoRedline/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0
