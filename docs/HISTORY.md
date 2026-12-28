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

### 19 December 2026

Matt also asked for a real arpeggiator, after noticing that a sound named "ARP" had nothing to arpeggiate it (the preset was renamed GLITTER PLUCK), and for a glide editor like a picture he showed: a smooth curve with draggable length and amount. The arpeggiator went into the sidechain dropdown, sharing its rate and gate, so it can't run together with Pump. SLIDE became the glide editor, and TAPE STOP and FADE got the same curve picture.

Matt asked for a synth so NEO could work without another instrument, and possibly as a standalone app. A single plugin can't switch between MIDI FX and instrument, so it became a separate plugin, **REDLINE SYNTH** (his name), built from the same code. He also asked for 21 factory sounds: Lead, Chord and Bass for Synthwave, City Pop and Chip Tune, plus four related styles that he accepted (Italo Disco, Future Funk, Darksynth, Vaporwave). Names and Japanese sub-labels were written to match the app's look. The levels were matched by peak measurement; the sounds haven't been auditioned by ear. Matt listened to the previews of the first 21 and liked them, then asked for three more Synthwave sets and two Outrun sets (an OUTRUN style was added for those). They were designed from general sound-design guidance (sources: Music Production Wiki's synthwave guide, Syntorial's synthwave bass tutorial, Gelato Audio's pad starting points) and from what two open-source projects list publicly: the preset categories and names of the Ultramaster KR-106 (GPL-3.0, a Juno emulation with 240 factory presets: brass, strings, PWM string washes, plucks, basses) and the demo preset names of Open Synth (AGPL-3.0). Only those public lists were read; no preset data or code was copied from either. Their levels were matched by peak like the rest. New sounds are appended to the list, so a project saved earlier still shows the right sound. Along the way a test caught that loading a sequence reset the synth's sound, which is why the sound parameters are now kept out of sequence loads.

Space now starts and stops the sequence preview. The separate Play Chord button was removed in favour of auditioning chord slots and piano keys directly. Selection during playback doesn't interrupt the loop or queue a chord to sound on stop.

The Audio Unit now prefers Logic's recording-aware transport callback and falls back to the legacy one. In ON TIMELINE, the recorded MIDI passes through without reapplying Trigger, MIX or LEVEL.

The new build was confirmed installed, but Matt's same-track recording test did not capture NEO's generated notes. Matt heard the chords and saw PLAY, not REC, during the take. Playing a key with Musical Typing put the key in the region but did not capture the audible sequence. No native same-track fix was verified.

Matt then asked for the standalone macOS app to install into an Applications folder called Fisher Dynamics, together with the instructions, and for an app icon. The installer now unpacks a Fisher Dynamics folder holding REDLINE SYNTH.app and the PDF. The icon and the 15-page PDF were made from source files in `assets/` and `docs/tutorial/`. Finding on the way: `set(CMAKE_OSX_ARCHITECTURES ... CACHE)` in `CMakeLists.txt` never took effect, so default builds were for one architecture; the universal app was built with the flag passed explicitly, and CI now does the same.

Matt then asked for an AUv3 for Logic Pro for iPad. Apple's guide lists third-party Audio Unit Extensions under Audio FX and Instrument, not MIDI FX, so only REDLINE SYNTH was built for iPad. Building needed Xcode's iOS platform (an 8.5 GB download), Matt's Apple Developer team, and his iPad registered for development.

Matt asked about App Store chances for the iPad AUv3. The review side looked reasonable, but the licence is the open question: this repo is AGPL-3.0 and uses JUCE under its AGPL option, and App Store terms are argued to conflict with the AGPL; JUCE 9's commercial licence (Starter tier free up to $20,000 revenue) is the alternative, and section 2.3 of its EULA says the Framework must not end up under an open-source licence. Matt decided to keep the iPad version free and on GitHub only, built from source.

NEO now records its own live MIDI with REC TAKE, following host playback instead of relying on Logic's recording flag. A finished take can be placed through the existing helper or saved as a MIDI file. Standby is explicit after placement rather than assumed from a host stop.

## Key decisions

- **MIDI FX, not an instrument.** The plugin drives whatever instrument the user has already chosen. In Logic it is an Audio Unit MIDI processor (`aumi`), which sits in the MIDI FX slot.
- **A JUCE-free engine.** `SeqEngine.h` and `ChordTable.h` are plain C++, so the timing and chord logic can be unit-tested without a host.
- **Chords stored as bitmasks.** Each slot stores a 64-bit mask of chord types, so stacking is just OR. Keyboard edits are add and remove masks relative to the root, so they follow the root when it changes.
- **Logic octave numbering** (C3 = MIDI 60), to match what Logic users see.
- **Space-bar shortcut with an on-screen fallback.** Some hosts keep the space bar for their own transport, so the SEQUENCE button also starts and stops the preview.
- **Internal clock for sequence preview.** The pattern plays at the host tempo without starting Logic's transport.
- **DROP MIDI uses a helper app.** Logic gives plugins no way to add regions or press Record. One-click placement therefore goes through NEO REDLINE Helper, which drives Logic's own Import, Cut and Paste through Accessibility. Recording a performance is left to Logic's *Record MIDI to Track Here*.
- **Transitions are MIDI-only** (note timing, CC11 and pitch bend), so they work with any instrument.
- **The MIDI FX plugin stays MIDI-only.** MIX scales velocity on each side. LEVEL defaults to velocity because many synths ignore CC7, and CC7/CC11 remain options.
- **A separate synth instrument is planned** (Matt, 19 Dec), replacing his 12 Dec decision against a companion audio plugin. NEO // REDLINE stays the MIDI FX plugin. The synth is a second plugin built from the same code, with a Juno-style synth built in. It can also run as a standalone app. It must be a separate plugin because JUCE sets one AU type per plugin build: `aumi` for MIDI effects, `aumu` for instruments.
- **Layers and MP3 export** (Matt, 20 Dec). Four layers, each with its own chords and bar splits, playing together; they share the settings and the MIDI channel. MP3 export only in REDLINE SYNTH, because NEO // REDLINE has no sound (the 12 Dec decision stands). macOS has no MP3 encoder, so LAME 3.100 (LGPL) is bundled rather than the smaller Shine, because Matt wanted the higher quality and a working result.
- **AGPL-3.0 licence**, to match JUCE's open-source licence.
- **Other platforms come later.** VST3 builds for Windows and Linux are already in CI, but Logic is the primary target.
- **Ten undo and ten redo steps** (Matt, 27 Dec), with ⌘Z and ⇧⌘Z and buttons at the top. Sound knobs are included because they are changes the user makes too; host automation is not.
- **Computer keys pick the root** (Matt, 27 Dec). Letter names (A to G, Shift for sharps) rather than a piano-style Musical Typing layout, so there is nothing to memorise.

## The "no sound" investigation

After the first install, the plugin seemed silent in Logic. The DEV build showed the plugin was processing and sending note-ons, so the fault was further down the chain:

1. The instrument on the test track (a Native Instruments synth) showed *Product Not Activated*, so it played nothing.
2. Logic's output device was set to an unavailable device, shown in parentheses as `(MacBook Pro Speakers)`.

With a built-in Logic instrument and the output set to *System Setting*, ▶ CHORD raised the track meter from about −18.6 to −8.7 dB, and playback stayed in sync. Both causes are now covered in the README's troubleshooting section.

## Internal names

The C++ classes still use the working name: `Crimson8Processor`, `Crimson8Editor`, namespace `c8`. They are internal only and are kept to avoid churn.
