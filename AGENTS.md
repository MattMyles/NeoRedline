# AGENTS.md — NEO // REDLINE

Instructions for AI coding agents (OpenCode, Claude Code, Cursor, Codex and others) working in this repository. Read this file first, then `docs/STATUS.md` for where things stand.

## What this is

**NEO // REDLINE** is a MIDI FX chord-sequencer plugin for **Logic Pro**, by "Fisher Dynamics". It's built with JUCE 8 and CMake, with an Akira-inspired light-crimson interface. It produces an Audio Unit MIDI processor (`aumi`) on macOS, plus VST3 on macOS, Windows and Linux. From the same code it also builds **REDLINE SYNTH**, a separate instrument plugin (Audio Unit `aumu`, VST3 and a macOS standalone app) that adds a built-in synthesizer and 36 factory sounds. A companion macOS app, **NEO REDLINE Helper**, does one-click DROP MIDI onto Logic's timeline.

- Owner: Matt (GitHub `MattMyles`). Repository: https://github.com/MattMyles/NeoRedline (branch `main`).
- Local working copy: `~/Documents/DEV/NeoRedLine`.
- Primary host: Logic Pro on Apple Silicon. Other platforms build in CI but aren't the focus yet.

## Map

| Path | What |
|---|---|
| `Source/ChordTable.h` | 52 chord types, note naming (Logic octaves, C3 = 60), `chordNotes()` |
| `Source/SeqEngine.h` | JUCE-free engine: `Cell`, `Pattern`, `SharedPattern`, `Settings`, `Engine`, `LayeredEngine` (the four layers), sidechain, transitions |
| `Source/FactoryPresets.h` | Built-in demo sequences (XML strings) |
| `Source/PluginProcessor.*` | Parameters, playhead, MIDI in/out, state, `.nrseq` save/load, MIDI rendering |
| `Source/PluginEditor.*` | The whole UI: one custom-painted 1280×900 component, popups via `CallOutBox` |
| `Source/SynthEngine.h`, `Source/SynthPresets.h` | REDLINE SYNTH: JUCE-free synthesizer, its parameter table (`s_` ids) and the 36 factory sounds |
| `Source/SynthPanel.*`, `Source/UiStyle.h` | The SYNTH page (only built when `NR_SYNTH=1`); palette, fonts and helpers shared with the editor |
| `Source/LiveTake.h` | REC TAKE capture buffer |
| `Source/AudioExport.h`, `Source/Mp3Encoder.h`, `third_party/lame/` | REDLINE SYNTH's EXPORT .MP3: offline render through the synth, and the bundled LAME 3.100 encoder (LGPL) |
| `tests/engine_test.cpp` | Engine, live-take and synthesizer unit tests; must stay green |
| `tools/RenderPresets.cpp` | `RedlineSynthRender`: writes a WAV preview of each synth sound and prints measurements |
| `tools/Snapshot.cpp` | Headless renderer of the UI to PNG, including popups (`-DC8_SNAPSHOT=ON`) |
| `helper/` | NEO REDLINE Helper (Swift, macOS): `neoredline://` URL handler that drives Logic via Accessibility |
| `scripts/release_signed.sh`, `signing.sh`, `notarize.sh`, `app.entitlements` | Developer ID signing, notarization and stapling of both Mac installers (run on Matt's Mac, where the certificates are; the private keys are in `~/Documents/DeveloperID-CSR/` and the keychain, never in git) |
| `installer-app/`, `scripts/make_app_installer.sh` | macOS `.pkg` with only the standalone app and PDF (`REDLINE-SYNTH-macOS-Standalone.pkg`) |
| `installer/make_pages.py` | Writes the styled installer pages and window background for both Mac installers (re-run it after editing; the installer's page viewer shows text only, no images) |
| `installer/`, `scripts/make_installer.sh` | macOS `.pkg` installer: both Audio Units, plus the standalone app and PDF in `/Applications/Fisher Dynamics` |
| `build.command` | Mac: build plugin + helper, then open the installer (admin password at the end) |
| `build-dev.command` | Mac: separate "NEO // REDLINE DEV" plugin with on-screen diagnostics, no password |
| `presets/` | Demo sequences as `.nrseq` files |
| `docs/` | `STATUS.md` (start here), `ARCHITECTURE.md`, `ROADMAP.md`, `HISTORY.md`, screenshots, `REDLINE SYNTH Instructions.pdf` (Logic Pro guide, built by `docs/tutorial/build_tutorial.py`) and `REDLINE SYNTH App Guide.pdf` (standalone app guide, `docs/tutorial/build_app_guide.py`); both use headless Chrome and `docs/tutorial/common.py`, and must be rebuilt when the UI changes |
| `docs/guides/`, `docs/tutorial/build_daw_guides.py` | PDF guides for Ableton Live, FL Studio, Cubase, Pro Tools and any VST3 host; shipped by the Mac installer and the Windows and Linux suite zips (`installer/INSTALL-*.txt`). Written from the DAWs' documentation, untested inside the DAWs; rebuild when the UI or the packaging changes |
| `Source/MidiImport.h` | JUCE-free MIDI-file to chord-sequence reader behind IMPORT .MID (standalone app) |
| `Source/IosEditorHost.h` | iPad-only editor host (scales the editor to the size the host gives it). Inactive in shipped builds: the iPad version is on hold; its build script lives on the local branch `ipad-archive` |
| `assets/` | App icon: `AppIcon.svg` is the source, `AppIcon-1024.png` is rendered from it with headless Chrome and used by the standalone app |
| `.github/workflows/build.yml` | CI: macOS/Windows/Linux, tests, `auval`, installer; attaches assets to GitHub releases |

Local-only, git-ignored: `backups/` (copies of Matt's Logic projects), `sequences/` (captured sequences), `build*/`, `dist/`.

## Build and test

Linux or any machine:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DNR_COPY_AFTER_BUILD=OFF -DC8_SNAPSHOT=ON
cmake --build build -j
./build/NeoRedlineTests                      # every check must pass
./build/C8Snapshot_artefacts/Release/C8Snapshot /tmp/snap   # renders redline_*.png
./build/C8SnapshotSynth_artefacts/Release/C8SnapshotSynth /tmp/snap   # REDLINE SYNTH: sound checks, and redline_synth*.png
./build/RedlineSynthRender dist/synth-previews   # WAV previews of the factory sounds, with measurements
```

On Matt's Mac, the plugin is installed with `build.command`, double-clicked in Finder. It needs Xcode and an admin password for the installer. After installing, Logic must be quit (⌘Q) and reopened to load the new plugin. For quick iteration without a password, use `build-dev.command`; it installs "NEO // REDLINE DEV" next to the release plugin.

The helper is built with `helper/build-helper.command`, which `build.command` also runs. It installs to `~/Applications/NEO REDLINE Helper.app`. It's signed with a local self-signed identity, "NEO REDLINE Local Signing", so its Accessibility permission survives rebuilds. If that permission ever gets stuck, run `helper/reset-permission.command`; Matt then flips the switch once. The helper logs to `~/Library/Logs/NEO REDLINE Helper.log`, and also to `helper/helper.log` when that folder exists.

## Rules for this codebase

- Keep `SeqEngine.h` and `ChordTable.h` free of JUCE, and cover every engine change with tests in `tests/engine_test.cpp`.
- The audio thread never locks or allocates on the hot path. UI ↔ audio goes through atomics (`SharedPattern`, the `ui*` fields).
- REDLINE SYNTH is a second plugin built from the same files (`NR_SYNTH=1`). Keep NEO // REDLINE's behavior unchanged. New synth parameters go in `paramTable()` in `SynthEngine.h`, with an `s_` id; the SYNTH page and presets reference them by enum, and the table drives the host parameters. Never let loading a sequence overwrite the sound (see `applyState`). Append new factory sounds to the END of `presets()` (a project remembers its sound by list position), and level-match them like the others (peak 0.5 on their own test phrase in `RedlineSynthRender`; the bass sounds peak at 0.572, 14 % louder, at Matt's request; `RedlineSynthRender` prints the VOLUME to use). Factory sounds are measured with `RedlineSynthRender`; don't claim a sound "sounds like" its style, because nobody has listened until Matt says so.
- There are four layers, each its own `Pattern` and `SharedPattern` (`layerData[]`). The editor's `getPattern()` / `setPattern()` act on the active layer; anything that plays or renders the sequence (processBlock, `renderMidi`, the MP3 render) must go through `LayeredEngine` with every layer, not a single `Engine`.
- New per-slot data needs four changes: the `Cell` field, the `SharedPattern` atomic (read and write), state save/load in `PluginProcessor.cpp` (the `C` child attributes), and a test.
- Write Japanese UI strings with `juce::String::fromUTF8(...)`. Don't use compiler builtins such as `__builtin_popcountll`, because Windows breaks; use `c8::popcount64`.
- Palette: `kRed 0xffd9506a`, `kRedHot 0xffe87a8e`, `kRedDim 0xff4a1a24`, `kBg 0xff09090b`, `kInk 0xfff2ede3`. Fonts: `latin()`, `jp()` and `mono()` helpers in `UiStyle.h`.
- Internal class names keep the old working name: `Crimson8Processor`, `Crimson8Editor`, namespace `c8`. Leave them.
- After UI changes, render with `C8Snapshot` and look at the PNG before calling it done. Copy good renders to `docs/screenshot*.png`.
- Update `CHANGELOG.md` (Unreleased) for every user-visible change, and `docs/STATUS.md` when the state of a feature changes.
- Commit messages: imperative summary line, explaining what changed for the user.

## Working with Matt

- He's a music producer, not a C++ developer. Explain things in plain words and musician's terms, and give him exact click-by-click steps when he has to do something on his Mac.
- He tests inside Logic Pro, Project 2, with the plugin on "Inst 1" (Massive X) and "Deluxe Classic". Don't activate Super 8. Never change or save his Logic projects without asking. His sequences are backed up in `backups/` and `sequences/`.
- Steps that need him: entering his password in the installer, granting macOS permissions, and restarting Logic.
- **Protect Matt's time and credits.** Reproduce and verify what you can yourself. Don't ask him to run a test that the evidence already shows is likely to fail, or retry a failing workflow without a relevant change. Ask for one short Logic test only when its result could change the next step, and say what it will distinguish. If there's a practical fix in NEO, build and check it before asking Matt to try it.
- **Don't call a symptom or diagnostic change a fix.** Say exactly what you verified and what still needs a Logic test. For example, detecting Logic's REC state is not the same as recording usable MIDI into a region.
- **Verify claims before presenting them as facts.** Use the source code, official documentation, logs, or reproducible tests as appropriate, and say what the evidence actually establishes. A build or a test outside Logic isn't proof of behavior in Logic. Creative proposals are welcome; label them as untested and verify them where possible. If the evidence doesn't establish the cause or result, say so rather than guessing.
- **Don't send synthetic keystrokes or typing to his Mac to "test" things.** Keys that land in the wrong app trigger Logic shortcuts. This has happened once: it created a track stack and a recording, which had to be rolled back with Logic's Undo History. Test through the plugin UI or ask him to click.
- When a fix was prompted by a single example, describe the fix in general terms.
- Decisions he has made: NEO // REDLINE itself stays a MIDI FX plugin, and a separate synth instrument built from the same code is planned (19 Dec; it replaces the 12 Dec "no companion audio plugin" decision, and the name isn't chosen yet). The OUTPUT column sits on the right edge, and LEVEL defaults to velocity.
- Start every session by reading `docs/STATUS.md`. Update it, `docs/HISTORY.md` and `CHANGELOG.md` before you finish.

## Releases

Publish a GitHub release with a `vX.Y.Z` tag on `main`. CI builds every platform and attaches the installer and zips. v1.0.0 is published. Everything since then is Unreleased and is planned as v1.1.0; see `CHANGELOG.md`.
