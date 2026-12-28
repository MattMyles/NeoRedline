# Roadmap

## Done for v1.1.0 (on main, unreleased)

Sidechain; save/load and presets; DROP MIDI with NEO REDLINE Helper; PRINTED state; APPLY TO sequence or slot; full-width keyboard; transitions between segments. See `CHANGELOG.md` and `docs/STATUS.md`.

### Sidechain details

Logic gives MIDI FX plugins no audio sidechain input, so the sidechain works on the MIDI the plugin sends. A **SIDECHAIN dropdown menu** picks the mode:

| Mode | What it does | Controls |
|---|---|---|
| **Off** | Chords hold for their full slot (current behaviour). | none |
| **Gate** | Chops held chords into rhythmic stabs. | Rate (1/4, 1/8, 1/16, 1/32, dotted and triplet values), gate length % |
| **Pump** | Classic sidechain duck and swell, sent as MIDI CC (CC11 Expression by default, or CC7 Volume). Works with any instrument that responds to that CC. | Rate, depth, release |
| **Trigger** | Chords sound only when MIDI notes come in, for example a kick pattern routed to the track, or keys you play. The current slot's chord fires on each incoming note. | Hold (until note-off, or a fixed gate) |

Also in v1.1.0: SAVE / LOAD of `.nrseq` sequence files, DRAG MIDI / EXPORT .MID to put the sequence on the timeline, and Space / ⌃ Space transport changes.

## Next

- Test v1.1.0 features in Logic, then release v1.1.0.
- REDLINE SYNTH (built 19 Dec, not yet auditioned): the first 21 sounds were auditioned and liked (19 Dec); listen to the 15 added later (3 Synthwave sets, 2 Outrun sets) and tune them. Then: put the standalone app in the installer, user sound presets (save and load), and portamento if wanted.
- More transition types (for example filter sweep using a CC, or reverse), and per-transition curve shapes.

- Universal macOS binary (Apple Silicon + Intel) for the local `build.command` build. CI builds are already universal.
- Signed and notarised installer, so macOS stops warning on first open.
- Chord-name entry by typing (e.g. `Am7`).
- Drag and drop slots on the timeline.

## Option, not scheduled: take Claude off the contributors list

Looked at on 27 Dec 2026. Matt wants it kept as an option and **not run without a new go-ahead**. It rewrites the Git history (no file changes): commits authored by Claude get Matt's name, and the `Co-Authored-By: Claude` lines are removed (56 of 81 commits on `main` at the time). Every commit ID and every `v*` tag changes.

If it is ever run:

1. Back up first (`git clone --mirror`, or a `git bundle` of all refs), so it can be undone.
2. **Switch the `build` workflow off before pushing the tags** (`gh workflow disable build`), and on again afterwards. A pushed `v*` tag runs the build, and the workflow files at tags v1.0.0 to v1.2.0 upload `dist/*.pkg`: they would replace the signed installers on those releases with unsigned ones.
3. Rewrite every local branch too (including `ipad-archive`), and re-clone or reset the other copies (`~/Documents/DEV/NeoRed*` and the other worktrees), saving any unpushed work first. Otherwise a later push can bring the old history back.
4. Check that the files are identical before and after, and that the release downloads are unchanged.
5. Update the commit IDs quoted in `STATUS.md`. GitHub's contributors list can lag, and old commits can stay reachable by ID for a while.

The downside to weigh: the history no longer records which work Claude helped write.

## Later

- A signed and notarized Mac installer (`.pkg`) for the VST3 versions (Ableton Live, FL Studio, Cubase, REAPER). For now they are the zips `NEO-REDLINE-macOS-VST3.zip` and `REDLINE-SYNTH-macOS-VST3.zip` (kept on the release on purpose, copied by hand into `/Library/Audio/Plug-Ins/VST3`). Decided 21 Dec: consider a VST3 installer later; it would be built like the other three by `scripts/make_installer.sh` and `scripts/release_signed.sh`.
- Windows and Linux installers (VST3 builds already exist in CI).
- CLAP format.
- More strum options. (The arpeggiator was added 19 Dec.)
- Scale and key filtering for the chord matrix.
