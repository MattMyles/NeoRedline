# NEO // REDLINE — notes for AI assistants

A MIDI FX chord sequencer plugin (JUCE 8, CMake) for Logic Pro by "Fisher Dynamics". Read `docs/ARCHITECTURE.md` first, then `docs/ROADMAP.md` for what's in progress.

## Build and test

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DNR_COPY_AFTER_BUILD=OFF
cmake --build build --config Release -j
./build/NeoRedlineTests            # must print all checks passing
```

- UI snapshot (works on headless Linux): add `-DC8_SNAPSHOT=ON`, then run `./build/C8Snapshot` → `redline_main.png`, `redline_playing.png`. Copy the results to `docs/screenshot*.png` when the UI changes.
- On a Mac: `build.command` builds the release AU and installer (needs an admin password to install). `build-dev.command` installs a separate DEV plugin with no password.

## Conventions

- Keep `SeqEngine.h` and `ChordTable.h` free of JUCE, and cover engine changes with tests in `tests/engine_test.cpp`.
- The audio thread must never lock or allocate on the hot path. The UI talks to it through atomics (`SharedPattern`, the `ui*` fields).
- Write Japanese strings with `juce::String::fromUTF8(...)`.
- Palette: `kRed 0xffd9506a` (light crimson), `kRedHot 0xffe87a8e`, `kRedDim 0xff4a1a24`, `kBg 0xff09090b`, `kInk 0xfff2ede3`.
- Octaves use Logic numbering (C3 = 60).
- Internal class names (`Crimson8Processor`, `Crimson8Editor`, namespace `c8`) are the old working name. Leave them as they are.
- Don't use compiler builtins such as `__builtin_popcountll`, because the Windows build fails. Use `c8::popcount64`.
- Update `CHANGELOG.md` (Unreleased) with every user-visible change.

## Release

Publish a GitHub release with a `vX.Y.Z` tag on `main`. CI builds all platforms and attaches the installer and zips.
