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
| `Source/PluginEditor.*` | One custom-painted 1180×900 component. Hit-testing, layout and drawing are all hand-written. |
| `tests/engine_test.cpp` | Engine and chord unit tests (97 checks). |
| `tools/Snapshot.cpp` | Renders the editor to PNG with no host (`-DC8_SNAPSHOT=ON`). |

## Data model

- **Cell** (one slot): `root` (−1 means a rest, 0–11 is C–B), `mask` (a 64-bit set of chord types; stacking is OR), `addMask` and `remMask` (keyboard edits as bits for offsets −12…+51 from the root), and `octShift` (−3…+3).
- **Pattern**: `numMeasures` (1–8), `division[8]` (1, 2 or 4 slots per bar) and `cells[32]` (4 per bar). A half-bar division uses cells 0 and 2 of the bar, and a whole bar uses cell 0.
- **SharedPattern**: the same data stored as atomics. The editor writes and the audio thread reads, with no locks.
- **Settings** come from parameters: octave, velocity, voicing, inversion and channel.

## Engine timing

`Engine::process()` walks the block sample by sample, one slot boundary at a time:

1. `locate()` maps the current ppq position to the cell that should be playing and the ppq of the next boundary (looping over `numMeasures`, with the meter taken into account).
2. If the cell changed, the cell's content or settings changed (compared by hash), or the playhead jumped (cycle or locate), it sends note-offs for the sounding notes and note-ons for the new chord, at that exact sample.
3. It advances to the next boundary.

When the transport stops, all notes are released. While stopped, `runPreview()` plays auditions: a timed preview after a click, or a held one for the Space bar, released by `releasePreview()`.

The processor runs its own ppq clock when ⇧/⌘ Space is on and the host is stopped. It feeds that clock to the engine as if the host were playing.

## Parameters

| ID | Range | Notes |
|---|---|---|
| `length` | 1–8 | bars in the loop |
| `octave` | −1…7 | Logic numbering; 3 means C3 = MIDI 60 |
| `velocity` | 1–127 | |
| `voicing` | Close / Spread / Bass+ | |
| `inversion` | 0–3 | |
| `channel` | 1–16 | output MIDI channel |

## State

The APVTS tree is saved with a `SEQ` child: `M` nodes hold divisions, and `C` nodes hold each cell's root, mask, add, rem (as hex) and octave shift.

## Build targets

| Option | Effect |
|---|---|
| default | AU + VST3 on macOS, VST3 elsewhere. Product name "NEO REDLINE", plugin code `Nrdl`, manufacturer `Fsdy`. |
| `-DNR_DEV=ON` | A separate "NEO // REDLINE DEV" plugin (code `Nrdv`) with the on-screen diagnostic line (`NR_DIAG`). |
| `-DNR_COPY_AFTER_BUILD=OFF` | Don't copy into the user's plug-in folders (used by CI and the installer build). |
| `-DC8_SNAPSHOT=ON` | Also build the `C8Snapshot` UI renderer. |

JUCE comes from `./JUCE` if that folder is present; otherwise CMake downloads JUCE 8.0.4.

## Release pipeline

`.github/workflows/build.yml` builds on macOS, Windows and Linux, runs the tests, runs `auval -v aumi Nrdl Fsdy` on macOS, and builds the `.pkg` with `scripts/make_installer.sh`. When a GitHub release is published, or a `v*` tag is pushed, it attaches the installer and the zips to the release.
