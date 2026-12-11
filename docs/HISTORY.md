# Project history

How NEO // REDLINE came to be, and the decisions made along the way. For the release-by-release list of changes, see [CHANGELOG.md](../CHANGELOG.md). For the full record, run `git log`.

## Origin: from transcription to a sequencer

The project started as an attempt to transcribe a short Logic Pro bounce (`hellomidi.mp3`, about 9.5 s) into MIDI and rebuild its sound with Logic instruments. The automatic transcription couldn't reliably separate the chords from a distorted bass, so pitch and timing came out wrong. Rather than keep chasing the transcription, the decision was to build a tool for *writing* chord progressions quickly inside Logic. That tool became NEO // REDLINE.

## Timeline (11 December 2026)

| Time | Milestone |
|---|---|
| 01:52 | First commit: the engine, a 52-type chord table, the editor and tests. Working name **CRIMSON 8**, renamed **NEO // REDLINE** before release. |
| 02:01 | Palette softened from hard red to a lighter crimson (`#d9506a`). |
| 02:02 | macOS `.pkg` installer, so the Audio Unit lands where Logic looks for it. |
| 02:07 | Keyboard control: Space holds the current chord, ⇧/⌘ Space plays the sequence. The window is set to 90% opacity. |
| 02:11 | Installer pages declare UTF-8, so the Japanese subtitle renders. |
| 02:21 | Manufacturer changed to **Fisher Dynamics** (code `Fsdy`). |
| 02:24 | Portable popcount, which fixed the Windows build. |
| 02:28 | CI moved to `macos-latest`. All three platforms pass, including `auval`. |
| 02:49 | DEV diagnostic build with on-screen counters. |
| 03:01 | README troubleshooting section. |
| 03:03 | CI attaches downloads to GitHub releases. **v1.0.0 published.** |

## Key decisions

- **MIDI FX, not an instrument.** The plugin drives whatever instrument the user has already chosen. In Logic it is an Audio Unit MIDI processor (`aumi`), which sits in the MIDI FX slot.
- **A JUCE-free engine.** `SeqEngine.h` and `ChordTable.h` are plain C++, so the timing and chord logic can be unit-tested without a host.
- **Chords stored as bitmasks.** Each slot stores a 64-bit mask of chord types, so stacking is just OR. Keyboard edits are add and remove masks relative to the root, so they follow the root when it changes.
- **Logic octave numbering** (C3 = MIDI 60), to match what Logic users see.
- **Space-bar shortcuts with on-screen buttons as a fallback.** Some hosts keep the space bar for their own transport, so ▶ CHORD / ▶ SEQUENCE buttons do the same thing.
- **Internal clock for sequence preview.** ⇧/⌘ Space plays the pattern at the host tempo without starting Logic's transport.
- **AGPL-3.0 licence**, to match JUCE's open-source licence.
- **Other platforms come later.** VST3 builds for Windows and Linux are already in CI, but Logic is the primary target.

## The "no sound" investigation

After the first install, the plugin seemed silent in Logic. The DEV build showed the plugin was processing and sending note-ons, so the fault was further down the chain:

1. The instrument on the test track (a Native Instruments synth) showed *Product Not Activated*, so it played nothing.
2. Logic's output device was set to an unavailable device, shown in parentheses as `(MacBook Pro Speakers)`.

With a built-in Logic instrument and the output set to *System Setting*, ▶ CHORD raised the track meter from about −18.6 to −8.7 dB, and playback stayed in sync. Both causes are now covered in the README's troubleshooting section.

## Internal names

The C++ classes still use the working name: `Crimson8Processor`, `Crimson8Editor`, namespace `c8`. They are internal only and are kept to avoid churn.
