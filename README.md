# NEO // REDLINE

**ネオ・レッドライン — MIDI chord sequencer**

A MIDI FX plugin that writes chord progressions for whatever instrument is already on your track. It doesn't make sound itself: it sends chords to the synth, sampler or piano that follows it.

![NEO // REDLINE](docs/screenshot.png)

## What it does

- **12 roots × 52 chord types**: triads, sixths, sevenths, added-tone, ninths, elevenths, thirteenths and altered chords.
- **Stack chords on one root.** Shift-click (or turn on STACK) to merge types, e.g. `C maj + sus4`.
- **Edit notes on the keyboard.** The keyboard shows every note of the current chord. Click a key to add a note, or click a lit key to remove it. Edits move with the root. You can also build a chord from scratch on the keyboard.
- **Up to 8 bars.** Each bar can be one chord, two halves or four quarters. Click a slot, then pick a root and a chord.
- **Octaves:** a global octave, plus a −3…+3 octave shift per slot.
- **Voicing** (close / spread / bass+), **inversion** (0–3), **velocity** and **MIDI channel**.
- **Follows your DAW's transport.** It locks to the host tempo, time signature and playhead, loops the sequence, and retriggers cleanly when the cycle jumps or you edit the playing slot.
- **Preview:** clicking chords while the transport is stopped auditions them through your instrument.
- **Space** holds the current chord, and stops the sequence if it's playing. **⌃ Control-Space** (or **⇧ Space**) plays the whole sequence from the top of the loop, at the host tempo, without starting the DAW's transport. Press it again to restart from the top. The ▶ CHORD and ▶ SEQUENCE buttons do the same, for hosts that keep the space bar for themselves.
- **Output:** the OUTPUT column on the right has **MIX** (wet/dry between NEO's chords and the notes coming into the track) and **LEVEL** (output level; the VIA switch under it sends it as note velocity, which works with almost any instrument, or as CC7 volume or CC11 expression for instruments that respond to those). Double-click a fader to reset it. The output MIDI channel is set there too.
- **Transitions:** double-click the diamond at the start of a segment to choose CUT, GLITCH, SLIDE, FADE, STRUM or TAPE STOP, each with a couple of settings. SLIDE and TAPE STOP use pitch bend, so set Bend range to match your synth's pitch-bend range.
- **Apply to sequence or slot:** the APPLY TO switch (SLOT panel title bar) sets whether octave, velocity, voicing and inversion change every slot or just the selected one. In SLOT mode, right-click a value to make it follow the sequence again, or click ↺ to reset the whole slot.
- **Sidechain** (dropdown under the chord grid):
  - **Gate** chops chords into rhythmic stabs (1/4 to 1/32, dotted and triplet values, adjustable gate length).
  - **Pump** ducks and swells the instrument with MIDI CC11 (expression) or CC7 (volume), with rate, depth and release.
  - **Trigger** plays the chord only when notes come in on the track: draw a kick pattern in the region, or play keys.
- **Preset bar** (top middle): ◀ ▶ to step through presets, or click the name for demos, your saved sequences, Save As and Load.
- **Save / load sequences** as `.nrseq` files to reuse them in any project. **LOAD** also lists the two built-in demo sequences.
- **Put the sequence on the timeline:** click **DROP MIDI** to place it on the selected track at the playhead, or straight after any region that's in the way (needs NEO REDLINE Helper, below). Dragging the handle onto a track also works.
- **Put the sequence on the timeline (drag):** drag the **DROP MIDI** handle onto a track at bar 1 and it becomes a normal MIDI region. Or use **EXPORT .MID**. The MIDI includes gate rhythms and pump CC curves. Dropping it switches the plugin to **PRINTED**: it stops generating while Logic plays, so the region plays once with no doubling or looping. The **LIVE / PRINTED** switch next to SAVE shows which state it's in; click it to switch either way.
- **Record NEO's chords with R:** in Logic, click and hold the NEO slot and choose **Record MIDI to Track Here** (once per track; it's saved with the project). Then press R. Afterwards, click **LIVE** so it reads **PRINTED**; otherwise the new region plays through NEO and the chords double. Logic never records MIDI FX output without that setting, whatever the plugin.
- **MIDI pass-through:** notes you play still reach the instrument.
- Everything is saved with your project.

## Install

### Logic Pro (macOS): Audio Unit MIDI FX

**Option A: installer.** Download `NEO-REDLINE-Installer.pkg` from the latest release or GitHub Actions run and open it. It installs the Audio Unit into `/Library/Audio/Plug-Ins/Components` and refreshes macOS's plugin list. The installer isn't signed yet, so the first time macOS blocks it: right-click the .pkg → **Open**, or allow it under **System Settings → Privacy & Security**.

**Option B: build it yourself.** You need Xcode. Double-click `build.command`. It installs CMake if needed, builds the Audio Unit, creates `dist/NEO-REDLINE-Installer.pkg`, and opens it.

**Then, in Logic:** on a software-instrument track, click the **MIDI FX** slot → **Audio Units → Fisher Dynamics → NEO // REDLINE**. If it's missing, open **Logic Pro → Settings → Plug-in Manager** and click **Reset & Rescan Selection**.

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
- Press **▶ CHORD** in the plugin. The instrument's channel meter should move.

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
| `tests/engine_test.cpp` | Unit tests: timing, subdivisions, rests, 3/4, looping, edits |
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
