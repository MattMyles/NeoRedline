# Architecture

NEO // REDLINE is a JUCE 8 plugin built with CMake. The musical logic is plain C++ with no JUCE dependency, so it can be unit-tested headlessly. The JUCE layer adds the host interface, parameters, state and the UI.

```
UI thread                                   Audio thread
──────────                                  ────────────
Crimson8Editor ──writes──► SharedPattern ──reads──► Crimson8Processor::processBlock
   │  (atomics, lock-free)                      │
   │                                            ├─ playhead → c8::Transport
   └─ APVTS params ◄──────────────────────────► ├─ params  → c8::Settings
                                                ├─ c8::Engine::process → NoteEvents
                                                └─ MIDI in (pass-through) + chord events → MIDI out
```

## Source files

| File | Responsibility |
|---|---|
| `Source/ChordTable.h` | The 52 chord types (name, family, intervals); note naming in Logic numbering; `chordNotes()`, which applies inversion → voicing → keyboard removals → additions, then sorts, removes duplicates and clamps to 0–127. |
| `Source/SeqEngine.h` | `Cell`, `Pattern`, `SharedPattern`, `Settings`, `Transport`, `NoteEvent`, `Engine`. |
| `Source/PluginProcessor.*` | Parameters (APVTS), playhead reading, the internal preview clock, MIDI assembly, state save/load, and UI/diagnostic atomics. |
| `Source/PluginEditor.*` | One custom-painted 1280×900 component. Hit-testing, layout and drawing are all hand-written. |
| `Source/LiveTake.h` | The REC TAKE capture buffer (see below). |
| `Source/AudioExport.h`, `Source/Mp3Encoder.h` | REDLINE SYNTH's EXPORT .MP3: the offline render of a sequence through the synth, and the LAME wrapper (see "Layers" and "MP3 export" below). |
| `third_party/lame/` | LAME 3.100, bundled and built as the static library `mp3lame` (LGPL; see its `README-NEO.md`). |
| `Source/SynthEngine.h`, `SynthPresets.h` | REDLINE SYNTH: the JUCE-free synthesizer, its parameter table and the 36 factory sounds. |
| `Source/SynthPanel.*`, `UiStyle.h` | REDLINE SYNTH's SYNTH page; the palette and drawing helpers shared with the main editor. |
| `tests/engine_test.cpp` | Engine, chord, live-take and synthesizer unit tests (all must pass). |
| `tools/Snapshot.cpp` | Renders the editor to PNG with no host (`-DC8_SNAPSHOT=ON`). |

## Data model

- **Cell** (one slot): `root` (−1 means a rest, 0–11 is C–B), `mask` (a 64-bit set of chord types; stacking is OR), `addMask` and `remMask` (keyboard edits as bits for offsets −12…+51 from the root), and `octShift` (−3…+3), and optional per-slot `vel` (0 = follow), `voicing` and `inversion` (−1 = follow). `Cell::notes()` and `Cell::velocity()` resolve these against the sequence `Settings`.
- **Pattern**: `numMeasures` (1–8), `division[8]` (1, 2 or 4 slots per bar) and `cells[32]` (4 per bar). A half-bar division uses cells 0 and 2 of the bar, and a whole bar uses cell 0. One Pattern is one **layer** (see Layers below).
- **SharedPattern**: the same data stored as atomics. The editor writes and the audio thread reads, with no locks. There is one per layer.
- **Settings** come from parameters: octave, velocity, voicing, inversion and channel.

## Layers

There are four layers (`c8::kLayers`), each a complete `Pattern` with its own `SharedPattern` (`layerData[]` in the processor). The processor's `getPattern()` / `setPattern()` work on the **active layer** (`activeLayer`, what the editor shows); `getPattern (layer)` reads any layer. LENGTH (`numMeasures`) comes from the shared `length` parameter. Each layer's on/off switch is a host parameter, `layer1` to `layer4` (default on).

`c8::LayeredEngine` (in `SeqEngine.h`) owns one `Engine` per layer and turns their events into one list:

- A layer that is off is run with `Transport::playing = false`, so it releases its notes and stays silent (previews still work on it).
- Notes are tracked across layers (`heldVel[layer][channel][note]`). With `setCombineNotes (true)` (the `combineNotes` parameter, default on in the plugins) a note two layers hold at once is sounded once: the strike carries the sum of the holders' velocities (capped at 127), a second layer striking at the same sample just raises the velocity of the note-on already sent, one joining later makes a note-off and note-on at the combined velocity, and a layer letting go of a note others still hold sends nothing. Off, everything passes through untouched: the note is sent twice and a note-off from one layer ends the other's too (MIDI has one note per pitch and channel). Note-offs sort before note-ons at the same sample, so a note handed from one layer to another is struck again.
- In the MIDI FX plug-in and for MIDI files, CC and pitch bend are channel-wide, so only the **primary layer** passes them on: a layer in Pump mode that is on and holds chords, else the first that is on and holds chords, else a pumping layer that is on, else the first that is on. When the primary layer changes, the merger sends CC7 / CC11 = 127 and bend = centre first and calls `Engine::forgetControllers()` on the new one.
- With one layer on, the result is event-for-event what a plain `Engine` produces (the tests check this for every sidechain mode and several block sizes).

**Links.** `settingsLink` (default on): on, every layer uses layer 1's `octave`, `velocity`, `voicing`, `inversion` and sidechain / arp (`scMode`, `scRate`, `scGate`, `scDepth`, `scRelease`, `arpOct`); off, layers 2 to 4 use their own (`octave2` … `arpOct4`; `layerSettings()` swaps them in, `LayeredEngine::process` takes one `Settings` per layer, and the trigger notes go to every layer, each of which uses them only if it is in Trigger mode). `setSettingsLinked (false)` copies layer 1's values first. `chordLink` (default off): on, `setPattern()` writes the pattern to every layer, so edits, `clearLayer()` and MIDI import reach all of them; `setChordsLinked (true)` copies layer 1 onto the rest first. Neither the audio thread nor the file format needs to know: linked layers simply hold identical data.

State: layer 1 is the `SEQ` node, exactly as before; layers 2 to 4 are `SEQ2` to `SEQ4`, written only when they hold chords, so old projects and `.nrseq` files load as "everything on layer 1" and a state without a layer clears it. `renderMidi()` runs a `LayeredEngine` too.

- In REDLINE SYNTH, `setPerLayerControllers (true)`: no primary layer, every layer's CC and bend pass through, each event carrying its `NoteEvent::layer`. `processBlock` turns the layer into the MIDI channel (layer n = channel n) for the synth only, external keys are put on channel 1, LEVEL via CC goes to all four channels, and `c8::syn::Synth` keeps pitch bend and CC7 / CC11 (and each voice's gain) per channel (`kChannels` = 4), and its voices are keyed by note **and channel** (32 voices; a note-off names its channel), so two layers on the same note are two voices and one letting go leaves the other. For that reason the synth path runs `LayeredEngine` with combining off (`setCombineNotes (false)`); COMBINE NOTES only affects MIDI output (`renderMidi`, takes, and the MIDI FX plug-in). A REC TAKE keeps the original channel and only the first layer's controllers. `renderSequenceAudio` does the same through `NoteEvent::layer`.

## MP3 export (REDLINE SYNTH)

`c8::renderSequenceAudio()` (`AudioExport.h`, JUCE-free) runs a `LayeredEngine` and a private `c8::syn::Synth` offline, in 256-sample blocks, at the loop's tempo and meter (`uiBpm`, `uiTsNum` / `uiTsDen`). It applies MIX (the wet side) and LEVEL the same way `renderMidi()` and `processBlock()` do, plays the requested number of passes, releases, and lets the sound ring out until it has been quiet for 0.25 s (at most 10 s). A result above −1 dBFS is turned down to that. `c8::encodeMp3()` (`Mp3Encoder.h`) encodes it with LAME as 320 kbps CBR joint stereo and writes the Info frame, so players show the right length. It never touches the live synth or the audio thread; it runs on the message thread while the editor waits.

## Engine timing

`Engine::process()` walks the block sample by sample, one slot boundary at a time:

1. `locate()` maps the current ppq position to the cell that should be playing and the ppq of the next boundary (looping over `numMeasures`, with the meter taken into account).
2. If the cell changed, the cell's content or settings changed (compared by hash), or the playhead jumped (cycle or locate), it sends note-offs for the sounding notes and note-ons for the new chord, at that exact sample.
3. It advances to the next boundary.

When the transport stops, sequence notes are released. While stopped, `runPreview()` plays a timed slot or single-key audition. Each click replaces the previous audition; playback releases active auditions and discards pending ones.

The processor runs its own ppq clock when sequence preview (Space or the SEQUENCE button) is on and the host is stopped. It feeds that clock to the engine as if the host were playing.

## Parameters

| ID | Range | Notes |
|---|---|---|
| `length` | 1–8 | bars in the loop |
| `octave` | −1…7 | Logic numbering; 3 means C3 = MIDI 60 |
| `velocity` | 1–127 | |
| `voicing` | Close / Spread / Bass+ | |
| `inversion` | 0–3 | |
| `channel` | 1–16 | output MIDI channel |
| `mix` | 0–100 | wet/dry: 50 = both full; below 50 the chords fade (velocity), above 50 the incoming notes fade |
| `level` | 0–100 % | output level, sent the way `levelMode` says |
| `levelMode` | Velocity / CC7 / CC11 | how LEVEL reaches the instrument. Velocity (default) scales every note-on, dry and wet, and works on almost any instrument. CC7/CC11 are sent only once moved from 100 % and combine with Pump on the same CC. Switching away from a CC sends 127 on it so nothing stays quiet |
| `scMode` | Off / Gate / Pump (CC11) / Pump (CC7) / Trigger / Arp Up / Arp Down / Arp Up-Down / Arp Random (before 1.3) / Arp Random / Arp Roll Up / Arp Roll Down | sidechain mode (the dropdown); the arp entries were added last so older projects keep their meaning |
| `arpVar` | 1 to 99 | Arp Random: which random pattern plays (per layer, `arpVar2`..`arpVar4` when settings aren't linked; not per slot). The step's note is a splitmix64 hash of variation, slot and step, so one number is the same pattern on every loop |
| `arpRoll` | 5 to 100 | Arp Roll Up / Down (rolled chord, arpeggiando): the share of one step the roll takes, never longer than the gate (per layer, like `arpVar`). Every step starts all the notes one after another (`playArp`, reusing the strum's pending-note queue so rolls can cross audio blocks) and they ring until the gate ends |
| `arpOct` | 1–3 | octaves the arpeggio climbs |
| `scRate` | 1/4. … 1/32 (10 steps) | grid for gate and pump |
| `scGate` | 5–100 % | gate: how much of each step sounds |
| `scDepth` | 0–100 % | pump: how far the CC dips |
| `scRelease` | 5–100 % | pump: share of the step taken to swell back |

## Sidechain

All the modes live in the engine (`Settings::scMode`):

- **Gate**: the slot walk also stops at grid starts and gate-off points. A new grid step, or a slot change while the gate is open, retriggers the chord; the gate-off point releases it.
- **Pump**: after the note pass, the engine adds a CC curve every 32 samples, sending a value only when it changes. It drops instantly at each grid step, then eases back to 127 (`pumpValue`). Stopping the transport or leaving pump mode resets the controller to 127.
- **Trigger**: the processor takes incoming note on/off events out of the MIDI stream and passes them to the engine as `TriggerEvent`s. A note-on plays the chord under the playhead at the note's velocity; the matching note-off releases it. While stopped, it uses the selected slot (`Settings::stoppedCell`).

- **Arp**: like Gate, it walks the grid (`scRate`, `scGate`), but anchors the steps to the start of the slot, so every slot restarts its pattern, and plays one note per step. `Engine::arpCycle()` builds the order (up, down, or up-and-back without repeating the ends, over 1 to 3 octaves); the cycle is cached per slot and settings, so steps don't rebuild it. Random picks by a hash of the slot and step, so it is the same on every pass and in DROP MIDI. GLITCH and STRUM are skipped.

## Sidechain per slot

A `Cell` can carry its own sidechain choice: `scMode` (the menu index: 0 Off, 1 Gate, 5 to 11 Arp up / down / up-down / old random (plays as random) / random / roll up / roll down; −1 = follow the layer), `scRate` (index into `scRates()`), `scGate` (%) and `scArpOct`. In `Engine::process()` the slot walk makes a per-slot copy of the `Settings` with `applySlotSidechain()` (unless the layer is in Trigger mode) and uses it for the gate / arp grid, the arp cycle and the change hash. Pump and the controller / pitch-bend pass (`runShapes`) keep using the layer's settings: they are channel-wide. State: `scm`, `scr`, `scg`, `sco` attributes on the `C` nodes, written only when set.

## Transitions

Each `Cell` stores the transitions **into** it: a set `trMask` (bit t = effect t is on: GLITCH, SLIDE, FADE, STRUM, TAPE STOP; no bits = a cut) and, per effect, a `TrSet` `tr[t]` with `len` (16ths), settings `a` and `b`, a curve `c` and, for SLIDE, an amount `d` (`-1` and `kSlideAuto` mean "the default"). Effects stack, each with its own window: `windowStart()` takes the effect's type, `shapeAt()` multiplies the FADE and TAPE STOP levels and adds the SLIDE and TAPE STOP pitch moves (the larger bend range wins), GLITCH and STRUM are handled in the slot walk (GLITCH's `tr[TrGlitch].a` is the step rate and `.b` the gate, the share of each step that sounds, `trGlitchGate()`). For the first slot, that's the loop wrap. While walking the block, the engine also finds the next slot and its transition window (`windowStart`):

- **GLITCH** acts as a 50% gate on its own grid inside the window.
- **STRUM** staggers the new chord's note-ons. Notes that fall past the end of the block wait in `pendingStrum`.
- **FADE / TAPE STOP / SLIDE** are shaped once per block in `runShapes()`, every 32 samples. `trCurve()` turns the position in the window (0 to 1) into the shaped position, using the cell's curve (`trCurveOf()` supplies each type's default: Smooth for SLIDE, Dive for TAPE STOP, Linear for FADE). SLIDE's target is `trD` semitones, or the nearest way to the next root when `trD` is `kSlideAuto`, always limited to the bend range. The popup's picture (`TransitionPanel`) draws the same functions. CC11 or the pump's CC carries the volume (pump × fade). Pitch bend carries slide and tape stop, and is reset to centre before the next chord's note-ons.

Stopping the transport resets both.

## Sequence files and MIDI export

- `LiveTake.h` holds one preallocated capture buffer per instance. The message thread arms it; the audio thread captures only NEO-generated output after MIX/LEVEL processing, timestamps it against host PPQ, and publishes a finished take on stop or a playhead discontinuity. MIDI file assembly and the helper launch happen off the audio thread.

- `.nrseq` is the same XML tree as the plugin state (parameters plus `SEQ`), with `format` and `version` attributes added.
- `renderMidi()` runs a fresh `Engine` offline with 1 sample = 1 tick (960 per quarter) over the loop, then flushes note-offs at the end. It writes a type-1 MIDI file with only a track name, with no tempo or time signature. That way Logic drops it without asking to import tempo, and the project keeps its own tempo and meter. Trigger mode exports as Off.
- DROP MIDI writes the file to the temp folder and hands it to the OS with `performExternalDragDropOfFiles`. Tested in Logic Pro: the drop creates a MIDI region named "NEO // REDLINE" on the target track.

## State

The APVTS tree is saved with a `SEQ` child (layer 1; `SEQ2` to `SEQ4` hold the other layers when they have chords): `M` nodes hold divisions, and `C` nodes hold each cell's root, mask, add, rem (as hex) and octave shift. Transitions are `tm` (the effect set) plus `t<type>l / a / b / c / d` for each effect that is on; the older single-effect attributes `tt tl ta tb tc td` are still read.

## REDLINE SYNTH

The synth build (`NR_SYNTH=1`, target `RedlineSynth`) is the same processor and editor with a few `#if NR_SYNTH` differences: a stereo output bus instead of none, no MIDI output, `isMidiEffect()` false, and the AU type `aumu`. After the sequencer has produced its MIDI block (chords, dry notes, level and mix applied), `renderSynth()` feeds it to `c8::syn::Synth`, fills the audio buffer, and clears the MIDI.

- **A sound per layer:** the synth has `kChannels` = 4 channels, one per layer, each with its own parameter set (`setChannelParams`), voices, LFO, chorus, gain and soft-limited mix (`render()` renders each channel with voices or a chorus tail, adds the channels, then one soft clip). Layer 1's sound is the plain `s_` parameters; layers 2 to 4 are the same table with the layer number appended (`s_cutoff2`; `Crimson8Processor::synthParamId`), and `synthPresetIndex[layer]` remembers each layer's preset (`synthPreset`, `synthPreset2` ... in the state). The SYNTH page rebinds its attachments to the active layer's parameters (`SynthPanel::bindToLayer`). Keys played on the test keyboard or an external keyboard go to the active layer's channel. `seedLayerSound()` copies layer 1's sound (and preset) into a layer that still has no preset and every knob at its default, the first time it is selected or given chords (or when chords are linked). `applyState()` keeps each layer's sound when a state has none, and gives layers 2 to 4 layer 1's sound when a state has only that.
- **Parameters:** `c8::syn::paramTable()` lists the 33 sound parameters (ids start `s_`). The same table builds the APVTS layout and drives the SYNTH page and the presets. A preset is just a list of parameter values on top of the defaults; `applySynthPreset()` sets them through the host-visible parameters, so they're automatable and saved with the project. `synthPreset` in the saved state remembers which sound was loaded.
- **Voices:** 16, with oldest-first stealing. Each has a PolyBLEP oscillator section (saw, pulse, triangle, sub, noise, and a detuned second copy for SPREAD), a two-stage high-pass, a 4-pole zero-delay-feedback ladder low-pass, and two ADSRs. Modulation and filter coefficients update every 16 samples.
- **Output:** the voices are summed to mono, passed through the chorus (stereo) and a soft clipper. CC7 and CC11 scale the output, so LEVEL via CC, FADE and PUMP work.
- **Sequences and sounds:** `applyState()` restores any `s_` parameter missing from the incoming state, because `replaceState()` would otherwise reset it. `loadFactoryPreset()` also skips them.
- **Tests:** `tests/engine_test.cpp` checks pitch, range, filter, envelopes, polyphony, stability, velocity, CC and the factory sounds. `C8SnapshotSynth` (the same renderer built with `NR_SYNTH=1`) checks every sound through `processBlock`, the sequencer-to-synth path, and state round trips, and draws the SYNTH page. `RedlineSynthRender` writes a WAV preview of each sound and prints measurements.

## Build targets

| Option | Effect |
|---|---|
| default | AU + VST3 on macOS, VST3 elsewhere. Product name "NEO REDLINE", plugin code `Nrdl`, manufacturer `Fsdy`. |
| `-DNR_DEV=ON` | A separate "NEO // REDLINE DEV" plugin (code `Nrdv`) with the on-screen diagnostic line (`NR_DIAG`). |
| `-DNR_COPY_AFTER_BUILD=OFF` | Don't copy into the user's plug-in folders (used by CI and the installer build). |
| always | The static library `mp3lame` (LAME), linked into REDLINE SYNTH, `C8SnapshotSynth` and `NeoRedlineTests`. A second plugin, `RedlineSynth` ("REDLINE SYNTH", code `Nrsy`, `aumu`): AU, VST3 and, on macOS, Standalone. Also `RedlineSynthRender` (plain C++). |
| `-DC8_SNAPSHOT=ON` | Also builds `C8SnapshotSynth`, the synth variant of the renderer. |
| `-DC8_SNAPSHOT=ON` | Also build the `C8Snapshot` UI renderer. |

JUCE comes from `./JUCE` if that folder is present; otherwise CMake downloads JUCE 8.0.4.

## Release pipeline

`.github/workflows/build.yml` builds on macOS, Windows and Linux, runs the tests, runs `auval -v aumi Nrdl Fsdy` on macOS, and builds the `.pkg` with `scripts/make_installer.sh`. When a GitHub release is published, or a `v*` tag is pushed, it attaches the installer and the zips to the release.
