# AGENTS.md — NEO // REDLINE

Instructions for AI coding agents (OpenCode, Claude Code, Cursor, Codex and others) working in this repository. Read this file first, then `docs/STATUS.md` for where things stand.

## What this is

**NEO // REDLINE** is a MIDI FX chord-sequencer plugin for **Logic Pro**, by "Fisher Dynamics". It's built with JUCE 8 and CMake, with an Akira-inspired light-crimson interface. It produces an Audio Unit MIDI processor (`aumi`) on macOS, plus VST3 on macOS, Windows and Linux. A companion macOS app, **NEO REDLINE Helper**, does one-click DROP MIDI onto Logic's timeline.

- Owner: Matt (GitHub `MattMyles`). Repository: https://github.com/MattMyles/NeoRedline (branch `main`).
- Local working copy: `~/Documents/DEV/NeoRedLine`.
- Primary host: Logic Pro on Apple Silicon. Other platforms build in CI but aren't the focus yet.

## Map

| Path | What |
|---|---|
| `Source/ChordTable.h` | 52 chord types, note naming (Logic octaves, C3 = 60), `chordNotes()` |
| `Source/SeqEngine.h` | JUCE-free engine: `Cell`, `Pattern`, `SharedPattern`, `Settings`, `Engine`, sidechain, transitions |
| `Source/FactoryPresets.h` | Built-in demo sequences (XML strings) |
| `Source/PluginProcessor.*` | Parameters, playhead, MIDI in/out, state, `.nrseq` save/load, MIDI rendering |
| `Source/PluginEditor.*` | The whole UI: one custom-painted 1280×900 component, popups via `CallOutBox` |
| `tests/engine_test.cpp` | Engine unit tests (148 checks); must stay green |
| `tools/Snapshot.cpp` | Headless renderer of the UI to PNG, including popups (`-DC8_SNAPSHOT=ON`) |
| `helper/` | NEO REDLINE Helper (Swift, macOS): `neoredline://` URL handler that drives Logic via Accessibility |
| `installer/`, `scripts/make_installer.sh` | macOS `.pkg` installer |
| `build.command` | Mac: build plugin + helper, then open the installer (admin password at the end) |
| `build-dev.command` | Mac: separate "NEO // REDLINE DEV" plugin with on-screen diagnostics, no password |
| `presets/` | Demo sequences as `.nrseq` files |
| `docs/` | `STATUS.md` (start here), `ARCHITECTURE.md`, `ROADMAP.md`, `HISTORY.md`, screenshots |
| `.github/workflows/build.yml` | CI: macOS/Windows/Linux, tests, `auval`, installer; attaches assets to GitHub releases |

Local-only, git-ignored: `backups/` (copies of Matt's Logic projects), `sequences/` (captured sequences), `build*/`, `dist/`.

## Build and test

Linux or any machine:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DNR_COPY_AFTER_BUILD=OFF -DC8_SNAPSHOT=ON
cmake --build build -j
./build/NeoRedlineTests                      # expect "148/148 checks passed" (or more)
./build/C8Snapshot_artefacts/Release/C8Snapshot /tmp/snap   # renders redline_*.png
```

On Matt's Mac, the plugin is installed with `build.command`, double-clicked in Finder. It needs Xcode and an admin password for the installer. After installing, Logic must be quit (⌘Q) and reopened to load the new plugin. For quick iteration without a password, use `build-dev.command`; it installs "NEO // REDLINE DEV" next to the release plugin.

The helper is built with `helper/build-helper.command`, which `build.command` also runs. It installs to `~/Applications/NEO REDLINE Helper.app`. It's signed with a local self-signed identity, "NEO REDLINE Local Signing", so its Accessibility permission survives rebuilds. If that permission ever gets stuck, run `helper/reset-permission.command`; Matt then flips the switch once. The helper logs to `~/Library/Logs/NEO REDLINE Helper.log`, and also to `helper/helper.log` when that folder exists.

## Rules for this codebase

- Keep `SeqEngine.h` and `ChordTable.h` free of JUCE, and cover every engine change with tests in `tests/engine_test.cpp`.
- The audio thread never locks or allocates on the hot path. UI ↔ audio goes through atomics (`SharedPattern`, the `ui*` fields).
- New per-slot data needs four changes: the `Cell` field, the `SharedPattern` atomic (read and write), state save/load in `PluginProcessor.cpp` (the `C` child attributes), and a test.
- Write Japanese UI strings with `juce::String::fromUTF8(...)`. Don't use compiler builtins such as `__builtin_popcountll`, because Windows breaks; use `c8::popcount64`.
- Palette: `kRed 0xffd9506a`, `kRedHot 0xffe87a8e`, `kRedDim 0xff4a1a24`, `kBg 0xff09090b`, `kInk 0xfff2ede3`. Fonts: `latin()`, `jp()` and `mono()` helpers in `PluginEditor.cpp`.
- Internal class names keep the old working name: `Crimson8Processor`, `Crimson8Editor`, namespace `c8`. Leave them.
- After UI changes, render with `C8Snapshot` and look at the PNG before calling it done. Copy good renders to `docs/screenshot*.png`.
- Update `CHANGELOG.md` (Unreleased) for every user-visible change, and `docs/STATUS.md` when the state of a feature changes.
- Commit messages: imperative summary line, explaining what changed for the user.

## Working with Matt

- He's a music producer, not a C++ developer. Explain things in plain words and musician's terms, and give him exact click-by-click steps when he has to do something on his Mac.
- He tests inside Logic Pro, Project 2, with the plugin on "Inst 1" (Massive X) and "Deluxe Classic". Don't activate Super 8. Never change or save his Logic projects without asking. His sequences are backed up in `backups/` and `sequences/`.
- Steps that need him: entering his password in the installer, granting macOS permissions, and restarting Logic.
- **Don't send synthetic keystrokes or typing to his Mac to "test" things.** Keys that land in the wrong app trigger Logic shortcuts. This has happened once: it created a track stack and a recording, which had to be rolled back with Logic's Undo History. Test through the plugin UI or ask him to click.
- When a fix was prompted by a single example, describe the fix in general terms.
- Decisions he has made: NEO stays a single MIDI FX plugin (no companion audio plugin), the OUTPUT column sits on the right edge, and LEVEL defaults to velocity.
- Start every session by reading `docs/STATUS.md`. Update it, `docs/HISTORY.md` and `CHANGELOG.md` before you finish.

## Releases

Publish a GitHub release with a `vX.Y.Z` tag on `main`. CI builds every platform and attaches the installer and zips. v1.0.0 is published. Everything since then is Unreleased and is planned as v1.1.0; see `CHANGELOG.md`.
