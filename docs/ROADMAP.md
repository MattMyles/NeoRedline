# Roadmap

## In progress: Sidechain (target v1.1.0)

Logic gives MIDI FX plugins no audio sidechain input, so the sidechain works on the MIDI the plugin sends. A **SIDECHAIN dropdown menu** picks the mode:

| Mode | What it does | Controls |
|---|---|---|
| **Off** | Chords hold for their full slot (current behaviour). | none |
| **Gate** | Chops held chords into rhythmic stabs. | Rate (1/4, 1/8, 1/16, 1/32, dotted and triplet values), gate length % |
| **Pump** | Classic sidechain duck and swell, sent as MIDI CC (CC11 Expression by default, or CC7 Volume). Works with any instrument that responds to that CC. | Rate, depth, release |
| **Trigger** | Chords sound only when MIDI notes come in, for example a kick pattern routed to the track, or keys you play. The current slot's chord fires on each incoming note. | Hold (until note-off, or a fixed gate) |

The work covers: engine support with unit tests, new parameters (automatable, saved with the project), a SIDECHAIN panel with the dropdown in the interface, and a new release.

## Next

- Universal macOS binary (Apple Silicon + Intel) for the local `build.command` build. CI builds are already universal.
- Signed and notarised installer, so macOS stops warning on first open.
- Chord-name entry by typing (e.g. `Am7`).
- Drag and drop slots on the timeline.
- Export the sequence as a MIDI file.

## Later

- Windows and Linux installers (VST3 builds already exist in CI).
- CLAP format.
- Strum and arpeggio options.
- Scale and key filtering for the chord matrix.
