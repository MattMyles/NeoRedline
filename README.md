# NEO // REDLINE

**ネオ・レッドライン — MIDI chord sequencer**

A MIDI FX plugin that writes chord progressions for whatever instrument is already on your track. It doesn't make sound itself: it sends chords to the synth, sampler or piano that follows it.

There are two plugins, built from the same code: **NEO // REDLINE** (the MIDI FX plugin) and **REDLINE SYNTH** (the same sequencer with a synthesizer built in; see below).

![NEO // REDLINE](docs/screenshot.png)

## What it does

- **12 roots × 52 chord types**: triads, sixths, sevenths, added-tone, ninths, elevenths, thirteenths and altered chords.
- **Stack chords on one root.** Shift-click (or turn on STACK) to merge types, e.g. `C maj + sus4`.
- **Edit notes on the keyboard.** The keyboard shows every note of the current chord. Click a key to add a note, or click a lit key to remove it. Edits move with the root. You can also build a chord from scratch on the keyboard.
- **Up to 8 bars.** Each bar can be one chord, two halves or four quarters. Click a slot, then pick a root and a chord.
- **Octaves:** a global octave, plus a −3…+3 octave shift per slot.
- **Voicing** (close / spread / bass+), **inversion** (0–3), **velocity** and **MIDI channel**.
- **Follows your DAW's transport.** It locks to the host tempo, time signature and playhead, loops the sequence, and retriggers cleanly when the cycle jumps or you edit the playing slot.
- **Audition while stopped:** click a timeline slot to hear its chord, or click a piano key to hear just that note as you edit. During playback, selecting another slot doesn't interrupt the sequence.
- **Undo and redo, 10 steps each:** the UNDO and REDO buttons at the top, or **⌘Z** and **⇧⌘Z** with the plugin window focused. Covers chords, settings, loaded sequences and, in REDLINE SYNTH, sound changes.
- **Type the root:** with the plugin window focused, the computer keys **A** to **G** set the selected slot's root note (**⇧ Shift** for a sharp). Clicking the ROOT column still works, and is the way to go if your DAW keeps those keys for its own shortcuts.
- **Space** starts and stops the sequence preview when the plugin has keyboard focus and the DAW is stopped. **⌃ Control-Space** (or **⇧ Space**) restarts it from the top. The **SEQUENCE** button also starts and stops the preview if your DAW handles Space itself.
- **Output:** the OUTPUT column on the right has **MIX** (wet/dry between NEO's chords and the notes coming into the track) and **LEVEL** (output level; the VIA switch under it sends it as note velocity, which works with almost any instrument, or as CC7 volume or CC11 expression for instruments that respond to those). Double-click a fader to reset it. The output MIDI channel is set there too.
- **Transitions:** double-click the diamond at the start of a segment to choose CUT, GLITCH, SLIDE, FADE, STRUM or TAPE STOP. The popup draws each one:
  - **SLIDE** is a glide into the next chord. Drag the **left dot** sideways to set how long it takes, and the **right dot** up or down to set how far it goes. **AUTO** (the default) glides to the next chord's root; drag the right dot, or use AMOUNT, to glide a fixed number of semitones instead, even into the same chord or a rest. CURVE sets its shape: SMOOTH (the default), LINEAR, SHARP (holds, then snaps), EARLY (moves first) or LATE (waits, then rushes).
  - **TAPE STOP** and **FADE** have the same picture, length dot and CURVE. FADE's right dot sets its depth.
  - SLIDE and TAPE STOP use pitch bend, so set BEND RANGE to match your synth's pitch-bend range.

  ![Glide editor](docs/screenshot-glide.png)

- **Apply to sequence or slot:** the APPLY TO switch (SLOT panel title bar) sets whether octave, velocity, voicing and inversion change every slot or just the selected one. In SLOT mode, right-click a value to make it follow the sequence again, or click ↺ to reset the whole slot.
- **Sidechain** (dropdown under the chord grid):
  - **Gate** chops chords into rhythmic stabs (1/4 to 1/32, dotted and triplet values, adjustable gate length).
  - **Pump** ducks and swells the instrument with MIDI CC11 (expression) or CC7 (volume), with rate, depth and release.
  - **Trigger** plays the chord only when notes come in on the track: draw a kick pattern in the region, or play keys.
  - **Arp** (Up, Down, Up-Down, Random, whose < > VARIATION arrows pick one of 99 random patterns, or a Rolled Chord up or down, where the notes start one after another and ring together; ROLL sets how long the roll takes) plays the chord's notes one at a time instead of all together. RATE sets the step (1/4. to 1/32, with dotted and triplet values), GATE how much of each step sounds, and OCTAVES (1 to 3) how far the pattern climbs. Each slot starts its pattern from the beginning. Random is a fixed order, the same on every pass. GLITCH and STRUM transitions are skipped while arpeggiating, and the arp can't be combined with Pump, because it takes the same dropdown.
- **Preset bar** (top middle): ◀ ▶ to step through presets, or click the name for demos, your saved sequences, Save As and Load.
- **Save / load sequences** as `.nrseq` files to reuse them in any project. **LOAD** also lists the two built-in demo sequences.
- **Put the sequence on the timeline:** click **DROP MIDI** to place it on the selected track at the playhead, or straight after any region that's in the way (needs NEO REDLINE Helper, below). Dragging the handle onto a track also works.
- **Put the sequence on the timeline (drag):** drag the **DROP MIDI** handle onto a track at bar 1 and it becomes a normal MIDI region. Or use **EXPORT .MID**. The MIDI includes gate rhythms and pump CC curves. Dropping it makes NEO go quiet while Logic plays, so the region plays once with no doubling or looping. The status box at the top right then reads **ON TIMELINE**. Edit anything in NEO, or click ON TIMELINE, and it plays again.
- **Record it live:** with Logic stopped, click **REC TAKE** in NEO. Start Logic's transport, make your changes while it plays, then stop. NEO captures the MIDI it actually sends, not the final pattern and not raw notes that merely pass through. Click **TAKE READY** to save the MIDI or place it on the selected Logic track through NEO REDLINE Helper. For placement, set Logic's playhead to the take's starting bar first. After the region appears, choose **Standby for timeline playback** in the take menu so NEO doesn't double it. Logic's yellow recording triangles are not required.
- Live capture follows Logic's playhead, not NEO's Space preview. A cycle wrap or a jump ends the take. Save the take before closing the project or arming a new one; it isn't stored in the plug-in's project state.
- **MIDI pass-through:** notes you play still reach the instrument.
- Everything is saved with your project.

## REDLINE SYNTH

![REDLINE SYNTH](docs/screenshot-synth.png)

**REDLINE SYNTH** is NEO // REDLINE with a synthesizer inside, so it makes its own sound and needs no other instrument. It is a separate plugin and NEO // REDLINE stays a MIDI FX plugin: use whichever suits the track. Everything above works the same, and the **SEQUENCER | SYNTH** tabs in the header switch between the chord sequencer and the sound.

- **The synth** is a 32-voice polyphonic design (a sound of its own for each of the four layers) in the spirit of the Roland Juno series, our own and not a circuit model:
  - **DCO:** saw, pulse and triangle switches, a sub-oscillator, noise, and a RANGE of 16', 8' or 4'. Pulse width can be set by hand or moved by the LFO or the envelope (PWM). SPREAD detunes a second copy of the oscillator for a wider sound, and TUNE shifts the pitch by up to a semitone.
  - **Filter:** a high-pass and a 24 dB/octave resonant low-pass, with envelope amount, LFO and key follow.
  - **Two ADSR envelopes** (amplifier and filter), an **LFO** (rate, delay, vibrato) and a three-mode **chorus** (I, II, I+II).
  - **MIDI:** velocity, pitch bend (set BEND to the same range as a SLIDE or TAPE STOP transition), mod wheel for vibrato, sustain pedal, and CC7 and CC11 as volume and expression, so LEVEL via CC, FADE and PUMP work.
- **36 factory sounds:** a Lead, a Chord and a Bass in each set. Synthwave has four sets, Outrun two, and the other six styles one each. Click the name for the list, or use ◀ ▶.

| Style | Set | Lead | Chord | Bass |
|---|---|---|---|---|
| SYNTHWAVE | 1 | REDLINE CHASER | NEON HORIZON | OUTRUN ENGINE |
| SYNTHWAVE | 2 (night cruising) | MIDNIGHT CRUISER | TAIL LIGHT HAZE | ASPHALT PULSE |
| SYNTHWAVE | 3 (plucks and stabs) | SCANLINE PLUCK | GRID STAB | CHROME OCTAVES |
| SYNTHWAVE | 4 (slow and dreamy) | AFTERGLOW SINGER | DUSK STRINGS | SLOW TIDE |
| OUTRUN | 1 (bright and driving) | PALM HIGHWAY | SUNBURST CHORDS | TURBO PULSE |
| OUTRUN | 2 (plucks and swells) | GLITTER PLUCK | CHECKERED FLAG | REV LIMITER |
| CITY POP | | VELVET SUNSET | MIDNIGHT FM | AOYAMA GROOVE |
| CHIP TUNE | | PIXEL BLAZE | ARCADE HYMN | TRIANGLE TREMOR |
| ITALO DISCO | | CHROME STROBE | ROMAN STAB | OCTAVE PULSE |
| FUTURE FUNK | | CANDY CIRCUIT | FILTER FLARE | RUBBER SLAP |
| DARKSYNTH | | CRIMSON ALARM | OBSIDIAN CHOIR | REACTOR GRIND |
| VAPORWAVE | | PASTEL MIRAGE | AQUA ATRIUM | SUBMARINE LOUNGE |

  Each sound has a Japanese sub-label in the app. After you move a control, the preset bar shows **EDITED**. The levels of the sounds were matched by measuring each one's peak, not by ear.
- **Sounds and sequences are separate.** Loading a sequence or a demo leaves your sound alone. Sound settings are saved with the project and in `.nrseq` files made by REDLINE SYNTH.
- **Formats:** an Audio Unit instrument and a VST3, and on macOS a standalone app, which the installer puts in `/Applications/Fisher Dynamics` together with the instructions PDF (`docs/REDLINE SYNTH Instructions.pdf`, 15 pages, for using the plugin in Logic Pro, and `docs/REDLINE SYNTH App Guide.pdf`, 13 pages, for using the app on its own). In Logic it appears under the **Instrument** slot, **AU Instruments → Fisher Dynamics → REDLINE SYNTH**.

## Install

### Logic Pro (macOS): Audio Unit MIDI FX

**Option A: an installer.** Download one from the latest release and open it. There are three: **`NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg`** (both plugins as Audio Units, NEO // REDLINE (MIDI FX) and REDLINE SYNTH (instrument), plus the standalone app and all the guides: the Logic Pro instructions, the app guide and the DAW guides), **`NEO-REDLINE-macOS-AU-Installer.pkg`** (just the two Audio Units, with the Logic Pro guide) and **`REDLINE-SYNTH-macOS-Standalone.pkg`** (just the standalone app and its guide). They are signed and notarized. The VST3 versions for Ableton Live, FL Studio, Cubase and REAPER are separate zip downloads.

**Other DAWs:** PDF guides for Ableton Live, FL Studio, Cubase, Pro Tools and any VST3 host are in `docs/guides/`. The Mac installer puts them in `/Applications/Fisher Dynamics/DAW Guides`; the Windows and Linux suite zips include them. The guides were written from each DAW's documentation and haven't been tested inside the DAWs.

**App only:** if you just want the standalone REDLINE SYNTH app and don't use Logic, download `REDLINE-SYNTH-macOS-Standalone.pkg`. (The full suite already includes the app, so you don't need both.) It installs only `/Applications/Fisher Dynamics` (the app and its guide), with no plugins and no helper.

**Updating the app:** the standalone app has a **CHECK FOR UPDATES** link at the bottom right of its window (it also looks once when it starts and turns the link red if a newer release is out). **UPDATE NOW** downloads `REDLINE-SYNTH-macOS-Standalone.pkg` from the latest release into your Downloads folder, checks GitHub's checksum and that Apple's signature on it is ours, opens the installer, and closes the app so the installer can replace it (the installer asks for your password). That updates the app only; the plugins are updated by installing the Audio Unit or Full Suite installer. **Tempo:** the app has its own BPM (the number in the status box; click `<` `>`, use the mouse wheel, or double-click and type). A DAW's tempo always wins for the plugins.

**Option B: build it yourself.** You need Xcode. Double-click `build.command`. It installs CMake if needed, builds the Audio Unit, creates `dist/NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg`, and opens it.

**Then, in Logic:** on a software-instrument track, click the **MIDI FX** slot → **Audio Units → Fisher Dynamics → NEO // REDLINE**, or click the **Instrument** slot → **AU Instruments → Fisher Dynamics → REDLINE SYNTH**. If one is missing, open **Logic Pro → Settings → Plug-in Manager** and click **Reset & Rescan Selection**. The installer puts both Audio Units in place.

### Windows / Linux / other macOS DAWs: VST3

Download the VST3 zip for your platform and unzip `NEO REDLINE.vst3` into your VST3 folder:

| OS | Folder |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` |
| Linux | `~/.vst3/` |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` |

Place it on an instrument track before the instrument, or route its MIDI output to an instrument. Exactly how depends on the DAW. Reaper, Bitwig, Cubase, Studio One and FL Studio handle MIDI-out VST3s well. Ableton Live has limited support for VST3 MIDI effects.

## Troubleshooting

**No sound in Logic?** NEO // REDLINE only sends notes, so the instrument after it must be making sound:

- Try one of Logic's built-in instruments, such as an Electric Piano or Alchemy patch. Third-party instruments that aren't activated (e.g. Native Instruments plugins that show "Product Not Activated") play nothing.
- In **Logic Pro → Settings → Audio**, check **Output Device**. A name in parentheses, like `(MacBook Pro Speakers)`, means Logic can't reach that device. Choose **System Setting** or a connected device.
- With Logic stopped, click a filled chord slot in NEO's timeline. The instrument's channel meter should move.

**Plugin not in the menu?** It's a **MIDI FX** plugin, so it appears in the MIDI FX slot of a software-instrument track, not in Audio FX. After installing, restart Logic, or open **Plug-in Manager** and click **Reset & Rescan Selection**.

### Diagnostic build

`build-dev.command` builds a separate **NEO // REDLINE DEV** plugin into `~/Library/Audio/Plug-Ins/Components`. It needs no password and doesn't replace the release version. A yellow line along the bottom of its window shows live counters: processing blocks, buffer size, playhead, MIDI events out and note-ons sent. Use it to check whether the plugin is producing notes in a given host. Restart Logic after the first build so it finds the new plugin.

## Build from source (any OS)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/NeoRedlineTests        # engine unit tests
```

JUCE 8 is downloaded automatically. On Linux, first install `libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libfreetype-dev libfontconfig1-dev`.

## Code layout

| Path | What |
|---|---|
| `Source/ChordTable.h` | Chord vocabulary, stacking, voicing, inversion and keyboard edits |
| `Source/SeqEngine.h` | Host-synced sequencing engine (no JUCE dependency) |
| `Source/PluginProcessor.*` | Plugin wrapper, parameters and project state |
| `Source/PluginEditor.*` | The interface |
| `Source/SynthEngine.h`, `SynthPresets.h` | REDLINE SYNTH: the synthesizer (no JUCE dependency) and its factory sounds |
| `Source/SynthPanel.*`, `UiStyle.h` | REDLINE SYNTH's SYNTH page, and the look shared with the main interface |
| `tests/engine_test.cpp` | Unit tests: timing, subdivisions, rests, 3/4, looping, edits, live takes and the synthesizer |
| `tools/RenderPresets.cpp` | Renders every REDLINE SYNTH sound to a WAV preview and prints measurements |
| `tools/Snapshot.cpp` | Renders the UI to PNG (`-DC8_SNAPSHOT=ON`) |

## NEO REDLINE Helper (one-click DROP MIDI)

Logic gives plugins no way to add regions to the timeline, so a click on DROP MIDI hands the MIDI to a small helper app, **NEO REDLINE Helper**. The helper uses Logic's own menus to put the region in place:

1. It reads the selected track, the playhead and the regions already on that track.
2. It picks the bar: the playhead's bar, or the first free bar after any region in the way.
3. It moves the playhead there and runs *File → Import → MIDI File*. Logic puts imports on a new track.
4. It cuts the region, pastes it onto your track and deletes the temporary track.

`build.command` builds the helper into `~/Applications`. On first use, macOS asks you to allow **NEO REDLINE Helper** under *System Settings → Privacy & Security → Accessibility*. If the permission ever gets stuck, run `helper/reset-permission.command`. The helper keeps a log at `~/Library/Logs/NEO REDLINE Helper.log`.

## Project docs

| Doc | What |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | Release-by-release changes |
| [docs/HISTORY.md](docs/HISTORY.md) | How the project came about, and the key decisions |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Threads, data model, engine timing, parameters, build targets |
| [docs/ROADMAP.md](docs/ROADMAP.md) | In progress and planned |
| [AGENTS.md](AGENTS.md) | Instructions for AI coding agents and IDEs (OpenCode, Claude Code, Cursor and others) |
| [docs/STATUS.md](docs/STATUS.md) | What's released, what's on main, what's verified in Logic, known issues, next steps |

## Licence

AGPL-3.0, to match JUCE's open-source licence. See `LICENSE`. The visual style is inspired by 1980s Japanese anime design; no film logos, characters or artwork are used.
