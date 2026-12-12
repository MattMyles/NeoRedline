# Project history

How NEO // REDLINE came to be, and the decisions made along the way. For the release-by-release list of changes, see [CHANGELOG.md](../CHANGELOG.md). For the full record, run `git log`.

## Origin: from transcription to a sequencer

The project started as an attempt to transcribe a short Logic Pro bounce (`hellomidi.mp3`, about 9.5 s) into MIDI and rebuild its sound with Logic instruments. The automatic transcription couldn't reliably separate the chords from a distorted bass, so pitch and timing came out wrong. Rather than keep chasing the transcription, the decision was to build a tool for *writing* chord progressions quickly inside Logic. That tool became NEO // REDLINE.

## Timeline (11 December 2026, New York time)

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
| 03:12 | Project moved to `~/Documents/DEV/NeoRedLine`, with docs added: changelog, history, architecture, roadmap. |
| 03:20 | Sidechain dropdown (Gate, Pump, Trigger); SAVE/LOAD sequences; MIDI export and drag-to-timeline; Space / ⌃ Space behaviour. |
| 03:29 | Matt's sequence saved as a built-in preset; at 03:40 both of his sequences become the demos "Demo 1 – Test Sequence" and "Demo 2 – Rhythm Variation". |
| 03:43 | Preset bar in the header (◀ name ▼ ▶). |
| 04:11 | DROP MIDI and the PRINTED standby state. |
| 04:17–04:52 | NEO REDLINE Helper built to place regions at the playhead through Logic's Accessibility interface. |
| 12:36 | First successful one-click DROP MIDI in Logic: the region landed on Inst 1 at bar 1. |
| 23:29 | APPLY TO: SEQUENCE / SLOT (per-slot octave, velocity, voicing, inversion). |
| 23:33 | Full-width 6-octave keyboard. |
| 23:45 | Transitions between segments (glitch, slide, fade, strum, tape stop) and the DROP MIDI ? guide. AGENTS.md and STATUS.md added for other IDEs and agents. |
| late | Installer fix: the plugin ships as a zip and the postinstall script unpacks it into `/Library/Audio/Plug-Ins/Components`. Before this, Installer updated the copy in `build/`, so Logic kept the old plugin. Version 1.1.0 confirmed installed. |
| late | "Settings don't change when I switch tracks": this was Logic's plugin-window Link button being off. Turned on, and confirmed. |

### 12 December 2026

| Time (New York) | What happened |
|---|---|
| 00:05 | OUTPUT column on the right edge (window now 1280×900): MIX (wet/dry) and LEVEL faders, plus CHANNEL moved there. Matt picked this placement from three options. |
| 00:07 | Matt asked for a loop button. The sequence already loops while Logic plays; it stops only when PRINTED. A "play once" mode was offered but not requested. |
| 00:5x | R didn't record NEO's chords: Logic only records MIDI FX output with Record MIDI to Track Here. Explained the steps, and offered a virtual MIDI port (not built). Matt couldn't find PRINTED: it only appeared after DROP MIDI and couldn't be switched on manually, so a LIVE / PRINTED switch was added next to SAVE, then replaced the same night (see 01:05). |
| 01:05 | Simplified to "build it, drop it, or record it live". The switch is gone and PRINTED is now **ON TIMELINE** in the status box; any edit wakes NEO. A **REC** state appears while Logic records, and NEO goes quiet when a recording it played into stops (JUCE AU patch). The ? guide was rewritten as 1/2/3. Matt approved from a preview first. |
| 00:13 | LEVEL did nothing on Massive X, which ignores CC7. Added the VIA switch under LEVEL: VEL (velocity, default), CC7, CC11. Matt declined a companion audio plugin. |

## Key decisions

- **MIDI FX, not an instrument.** The plugin drives whatever instrument the user has already chosen. In Logic it is an Audio Unit MIDI processor (`aumi`), which sits in the MIDI FX slot.
- **A JUCE-free engine.** `SeqEngine.h` and `ChordTable.h` are plain C++, so the timing and chord logic can be unit-tested without a host.
- **Chords stored as bitmasks.** Each slot stores a 64-bit mask of chord types, so stacking is just OR. Keyboard edits are add and remove masks relative to the root, so they follow the root when it changes.
- **Logic octave numbering** (C3 = MIDI 60), to match what Logic users see.
- **Space-bar shortcuts with on-screen buttons as a fallback.** Some hosts keep the space bar for their own transport, so ▶ CHORD / ▶ SEQUENCE buttons do the same thing.
- **Internal clock for sequence preview.** ⇧/⌘ Space plays the pattern at the host tempo without starting Logic's transport.
- **DROP MIDI uses a helper app.** Logic gives plugins no way to add regions or press Record. One-click placement therefore goes through NEO REDLINE Helper, which drives Logic's own Import, Cut and Paste through Accessibility. Recording a performance is left to Logic's *Record MIDI to Track Here*.
- **Transitions are MIDI-only** (note timing, CC11 and pitch bend), so they work with any instrument.
- **Output stays MIDI-only, with no companion audio plugin** (Matt, 12 Dec). MIX scales velocity on each side. LEVEL defaults to velocity because many synths ignore CC7, and CC7/CC11 remain options.
- **AGPL-3.0 licence**, to match JUCE's open-source licence.
- **Other platforms come later.** VST3 builds for Windows and Linux are already in CI, but Logic is the primary target.

## The "no sound" investigation

After the first install, the plugin seemed silent in Logic. The DEV build showed the plugin was processing and sending note-ons, so the fault was further down the chain:

1. The instrument on the test track (a Native Instruments synth) showed *Product Not Activated*, so it played nothing.
2. Logic's output device was set to an unavailable device, shown in parentheses as `(MacBook Pro Speakers)`.

With a built-in Logic instrument and the output set to *System Setting*, ▶ CHORD raised the track meter from about −18.6 to −8.7 dB, and playback stayed in sync. Both causes are now covered in the README's troubleshooting section.

## Internal names

The C++ classes still use the working name: `Crimson8Processor`, `Crimson8Editor`, namespace `c8`. They are internal only and are kept to avoid churn.
