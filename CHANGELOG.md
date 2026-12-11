# Changelog

All notable changes to NEO // REDLINE. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Planned
- **Sidechain**, picked from a dropdown menu: *Off*, *Gate* (chop chords into rhythmic stabs), *Pump* (volume duck and swell sent as MIDI CC) and *Trigger* (chords fire on incoming MIDI notes, such as a routed kick pattern). See [docs/ROADMAP.md](docs/ROADMAP.md).

## [1.0.0] - 2026-12-11

First public release: [GitHub release v1.0.0](https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0).

### Added
- MIDI FX chord sequencer: Audio Unit MIDI processor (`aumi`) for Logic Pro, plus VST3 for macOS, Windows and Linux.
- 12 roots × 52 chord types in seven families: triads, 6ths, 7ths, added-tone, 9ths, 11ths, 13ths/altered.
- Chord stacking on one root (shift-click or the STACK button).
- 5-octave virtual keyboard showing the current chord; click to add or remove notes. Edits follow the root.
- Up to 8 bars. Each bar can hold 1, 2 or 4 slots (whole, half or quarter bar).
- Global octave (Logic numbering, C3 = MIDI 60) and a −3…+3 octave shift per slot.
- Voicing (Close / Spread / Bass+), inversion 0–3, velocity and MIDI channel.
- Host-synced playback with sample-accurate slot changes, looping, jump detection and retrigger on live edits.
- Chord audition while stopped. **Space** holds the current chord; **⇧/⌘ Space** plays the whole sequence on an internal clock. ▶ CHORD / ▶ SEQUENCE buttons do the same.
- Copy / paste / clear slots; right-click clears a slot.
- Incoming MIDI passes through to the instrument.
- Pattern and settings are saved with the project.
- Akira-inspired interface in light crimson, with Japanese sub-labels and the window at 90% opacity.
- Listed in Logic under **Audio Units → Fisher Dynamics → NEO // REDLINE**.
- macOS `.pkg` installer and a `build.command` one-click builder.
- `build-dev.command`: a separate **NEO // REDLINE DEV** plugin with on-screen DSP and MIDI counters.
- 97 engine unit tests, and a headless UI snapshot tool.
- GitHub Actions CI on macOS, Windows and Linux, with `auval` validation. Release downloads are attached automatically.

### Fixed during development
- Japanese labels rendered as mojibake; fixed with UTF-8 string literals.
- Windows build failed on `__builtin_popcountll`; replaced with a portable popcount.
- The installer's welcome page showed garbled Japanese; fixed by declaring UTF-8.
- CI moved to `macos-latest` after the `macos-14` runners were retired.

[Unreleased]: https://github.com/MattMyles/NeoRedline/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0
