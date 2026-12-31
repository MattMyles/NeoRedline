# Changelog

All notable changes to NEO // REDLINE. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

## [1.5.0] - 2026-12-30

Undo and redo. The Mac installers are signed and notarized, as before. Not yet tried inside a DAW.

### Added
- **Undo and redo, 10 steps each**, in both plugins and the standalone app. Click **UNDO** or **REDO** at the top (right of the preset bar), or press **⌘Z** and **⇧⌘Z** (Control on Windows and Linux) with the window focused. A step is one action: a chord or note change, a slot or layer edit, a transition, a setting or fader, a loaded sequence or imported MIDI file, and in REDLINE SYNTH a sound knob or factory sound. Host automation, standby (ON TIMELINE) and the standalone app's tempo are not recorded. The history is kept while the project is open, including when the plugin window is closed; loading a project or a host preset clears it. Not yet tried inside a DAW.

## [1.4.0] - 2026-12-27

Type the root note on your computer keyboard. The Mac installers are signed and notarized, as before. Not yet tried inside a DAW.

### Added
- **Type the root note on your computer keyboard.** **A** to **G** set the selected slot's root, **Shift** makes it sharp (Shift+C is C#; Shift+E is F and Shift+B is C). It does the same as clicking the ROOT column, so an empty slot also gets a chord. It works on the SEQUENCER page of both plugins and the standalone app when the window has keyboard focus (click inside it first); Command, Control and Option shortcuts are left to the DAW. Not yet tried inside Logic.

### Fixed
- The last page of the App Guide ran off the bottom of the page.

## [1.3.0] - 2026-12-22

A random arp with 99 variations and rolled-chord arps, a tempo control and an update link in the standalone app, NEO // REDLINE's VST3 changed so Ableton Live and Cubase can open it, an MP3 export that ends at the last bar, and two timing fixes. The Mac installers are signed and notarized, as in 1.2.0. None of it has been tried inside a DAW.

### Added
- **ARP RANDOM now has a VARIATION control.** Every step picks a random note, and the `<` and `>` arrows (1 to 99) choose which random pattern plays. One number is always the same pattern, so a groove you like comes back on every loop and in the MIDI you drop or export. Each layer has its own variation number. There is only one random arp now: the old fixed-order ARP RANDOM is gone from the menus, and a project that used it plays the new one (still a fixed random pattern, not the same notes as before).
- **ARP ROLL UP and ARP ROLL DOWN**, rolled chords (arpeggiando), in both plugins and the standalone app. On every step the notes start one after another, low to high or high to low, and all of them keep ringing until the gate ends. The **ROLL** control sets how much of the step the roll takes (never longer than the gate). Each layer has its own ROLL.
- **Tempo in the standalone app.** The BPM in the status box can be changed: click `<` or `>` under it (Shift for 10), turn the mouse wheel over it, or double-click and type (20 to 300). The app remembers it and EXPORT .MP3 uses it. The plugins are not affected: a DAW's tempo always wins.
- **Update from inside the standalone app.** A **CHECK FOR UPDATES** link at the bottom right (and a quiet check at start-up that turns it red when a newer release is out). UPDATE NOW downloads the signed installer, checks GitHub's checksum and that Apple's signature on it is ours, opens it, and closes the app. It updates the app only, not the plugins.

### Changed
- **EXPORT .MP3 now ends exactly at the last bar.** Before, the file kept running until the sound had faded to about -80 dB, which for a long-release sound could add several seconds of near-silence after the last bar (a 4-bar sequence with 2 passes came out 7 seconds longer than the 8 bars). Now a 4-bar sequence with 2 passes is exactly 8 bars, with a tiny fade at the very end so it doesn't click. The EXPORT .MP3 menu has a choice, **THE END OF THE FILE**: *ENDS AT THE LAST BAR* (the default) or *LET THE SOUND RING OUT*, which now stops at about -60 dB instead of -80 dB. The choice is remembered.
- NEO // REDLINE as a **VST3** is now registered as an instrument with a silent stereo output (it still sends MIDI out). Ableton Live refused it before ("This VST3 plug-in could not be opened"), because the VST3 format has no MIDI-effect type and Live and Cubase only take MIDI from an instrument. The Audio Unit for Logic Pro is unchanged. Not yet tried inside Live.

### Fixed
- **A stray note when a pattern loops (arp, and the chord timing around slot starts).** With some audio block sizes every arp mode played one extra one-sample note at the moment a slot started over (at the loop point), because the engine could land a hair before the exact boundary and count one more step of the old slot. A slot boundary now counts as reached when the playhead is within a hair of it. Checked with block sizes from 64 to 4096 across several loops.
- **A strummed note after its gate had closed.** When a STRUM leads into a slot that is gated (or any slot it outlasts), notes that would only start after the gate step ended could still sound, with larger audio blocks, and hang until the next step. They are now left out.

## [1.2.0] - 2026-12-20

Layers, a sound for each layer, stacking transitions and MP3 export. The Mac installers are signed and notarized, as in 1.1.5, and there are now three: **Audio Units only**, **standalone app only**, and the **Full Suite (Logic Pro)** (Audio Units, standalone app and all the guides). Each installer brings the guide that fits it: the Audio Unit installer the Logic Pro instructions, the standalone installer the app guide, the full suite both (and the DAW guides). The VST3 versions are no longer inside an installer; they are the separate VST3 zips.

### Changed
- **The 12 bass sounds are about 9 % louder** (their test phrase now peaks at 0.543 where the others peak at 0.5, so about +0.7 dB). The **VOLUME** knob on the SYNTH page now goes up to **140 %** (it stopped at 100 %, which was only a little above where the presets sit); 100 % is where it was. Sounds you saved keep their volume value, so nothing you already have changes loudness.

### Added
- **Transitions stack.** A change between two slots can now carry several effects at once (for example a GLITCH stutter, a FADE and a TAPE STOP on the same change). In the transition popup (double-click a diamond) click an effect to turn it on; click more to stack them. The effect whose settings and picture are shown is the bright one; click another chip to edit that one. Each effect has **its own length, curve and settings**, and the small **x** on a chip takes just that effect off. **CUT** takes them all off. The diamond on the timeline shows the effect's letter, or how many there are.
  - How they combine: FADE and TAPE STOP multiply their levels; SLIDE and TAPE STOP add their pitch moves (if their bend ranges differ, the larger one is used); GLITCH stutters the outgoing chord and STRUM rolls in the new one, so they work together. Stacked effects are in DROP MIDI, EXPORT .MID and the MP3 like single ones.
  - Projects and `.nrseq` files saved before this load unchanged (their one effect becomes a stack of one).
  - **GLITCH has a GATE setting** (10 to 90 %, default 50 %): how much of each stutter step sounds. A lower gate leaves more silence between the stutters, which makes the glitch much easier to hear on sounds with a long release, and when it is stacked with a slide or other effects.
- **Layers**, in both plugins: four chord layers that play together. Buttons **1 2 3 4** at the top left of the SEQUENCE panel choose the layer you are editing. Each layer has its own chords, bar splits (1, 1/2, 1/4), per-slot settings and transitions. LENGTH, the sidechain / arp, MIX, LEVEL and CHANNEL are shared by all layers; octave, velocity, voicing and inversion are shared unless you switch LINK SETTINGS off.
  - The **lamp** next to each number turns that layer on or off (a muted layer keeps its chords and shows dimmed). The layer on/off lamps and the two link switches are host parameters ("Layer 1 on" ... "Layer 4 on"), so they can be automated.
  - **CLEAR LAYER** empties every slot of the layer you are editing (chords, keyboard edits and transitions; the bar splits stay). It asks for a second click so nothing is erased by accident.
  - DROP MIDI, EXPORT .MID, REC TAKE, SAVE / LOAD and the demos all include the layers that are on. Projects and `.nrseq` files made before layers load unchanged (everything is on layer 1).
  - **COMBINE NOTES** (on by default) decides what happens when two layers play the very same note (same pitch and channel) at once. On: it sounds once, as loud as the layers' velocities added (up to 127), and goes on until the last layer lets go; if a layer joins a note another is already holding, the note is struck again at the combined velocity. Off: every layer plays its own notes, so the instrument gets that note twice, and when one layer lets go of it the other's is cut short too (MIDI can't hold one note twice on one channel). Different octaves or voicings (LINK SETTINGS off) avoid the question altogether. **In REDLINE SYNTH this only affects exported MIDI (DROP MIDI, EXPORT .MID, REC TAKE): the synth itself gives every layer its own voices, even for the same note, so each layer's glides, fades, glitches and strums always work, and two layers on the same note sound twice as full instead of cutting each other short.**
  - IMPORT .MID replaces the layer you are editing.
  - **Every layer has its own sound** (REDLINE SYNTH). Select a layer, open the SYNTH tab and choose a sound (or shape one with the knobs): it stays with that layer. The SYNTH page says which layer it is editing ("LAYER 2 SOUND"), and the test keyboard and any MIDI keyboard you play sound like the layer being edited. Each layer's sound is saved with the project and in `.nrseq` files (a demo or a file without a sound leaves all four alone). **Projects saved before this** give every layer the sound they had. A layer nobody has given a sound yet takes layer 1's sound the first time you select it or give it chords (so a new layer sounds like what you were just playing); after that it keeps its own. (The synth now has 99 more host parameters, `s_cutoff2` and so on, and uses up to four chorus units.)
  - **Transitions on every layer.** In **REDLINE SYNTH** each layer has its own FADE, SLIDE, TAPE STOP and PUMP: inside the synth every layer is its own channel for pitch bend and volume / expression, with voices of its own (up to 32), so a fade on layer 2 doesn't touch layer 1, and they are in the MP3 too. In **NEO // REDLINE** (and in MIDI files, DROP MIDI and a REC TAKE) those four are CC11 / pitch bend for the whole MIDI channel, so only one layer can drive them: a layer in Pump mode if there is one, else the first that is on and has chords. CUT, GLITCH and STRUM work on every layer in both.
  - **LINK SETTINGS** (on by default): on, all layers share layer 1's octave, velocity, voicing, inversion and sidechain / arp, as before. Off, each layer has its own, **including its own SIDECHAIN + ARP mode and settings** (one layer can arpeggiate while another holds its chords; they start as copies of layer 1's, so nothing jumps), and the OCTAVE, VELOCITY, VOICING and INVERSION controls edit the layer you are on (marked LAYER n). The sidechain / arp, MIX, LEVEL, CHANNEL and LENGTH stay shared.
  - **Sidechain / arp per slot:** with APPLY TO set to SLOT, the SIDECHAIN + ARP strip edits the selected slot's own **Off, Gate or Arp** (up, down, up-down, random), RATE, GATE and OCTAVES; the rest follow the layer. Right-click a value to hand it back, or use the round-arrow RESET. Slots with their own sidechain show SET on the timeline. Pump and Trigger stay with the whole layer (Pump is a controller for the whole MIDI channel; a layer in Pump mode is the one that sends it).
  - **LINK CHORDS** (off by default): on, every layer plays the same chords (layer 1's are copied onto the others, after a confirming second click if that replaces anything), and every edit, CLEAR LAYER and IMPORT goes to all layers. Together with LINK SETTINGS off this gives, for example, the same progression in two octaves or voicings. Off again, each layer keeps its own copy and they can be edited separately.
  - The status line (hints and messages) moved to a strip under the sequence to make room.
- **EXPORT .MP3**, in REDLINE SYNTH (plugin and standalone app): renders the sequence through the current sound, with every layer that is on, and writes a 320 kbps stereo MP3 (44.1 kHz). Choose 1, 2 or 4 passes through the loop; the sound is left to ring out at the end. It uses the sequence's tempo (the host's, or 120 BPM in the standalone app), MIX and LEVEL, and turns a too-loud render down to −1 dBFS so stacked layers don't clip. NEO // REDLINE, which has no sound of its own, doesn't get this button.
  - The encoder is LAME 3.100 (LGPL), bundled in `third_party/lame`.
- **Guides updated** for layers and MP3 export: a new "Layers and MP3" page in the Instructions and the App Guide, a few lines in the five DAW guides, and fresh screenshots everywhere.

## [1.1.5] - 2026-12-20

- **Styled Mac installers.** Both installers now look like the app: a dark side column with a hazard stripe, a half sun, faint Japanese text and a glitched NEO // REDLINE mark, and crimson titled pages with Japanese sub-labels. The pages are generated by `installer/make_pages.py`. (The installer's page viewer can't show any pictures, so the pages are text only; the pictures are only the window background.)

## [1.1.4] - 2026-12-20

- **Guides for other DAWs** (PDF, 7 pages each, in the style of the app): **Ableton Live**, **FL Studio**, **Cubase**, **Pro Tools** and **Any VST3 Host** (`docs/guides/`, built by `docs/tutorial/build_daw_guides.py`). Each says what works in that DAW, how to install and find the plugins, how to set up, how to bring the chords in as MIDI, and troubleshooting. They were written from each DAW's own documentation and have **not been tested inside the DAWs**; the guides say so. In short: REDLINE SYNTH works as an instrument in Live, FL Studio and Cubase; NEO // REDLINE (MIDI effect) can't be used live in Live or Cubase, and in FL Studio only through wrapper ports (untried); Pro Tools loads AAX only, so its guide uses MIDI files.
- **The full Mac installer now also installs the VST3 versions** of both plugins (`/Library/Audio/Plug-Ins/VST3`, signed) and the DAW guides (`/Applications/Fisher Dynamics/DAW Guides`). The standalone-app installer is unchanged: no DAW guides.
- **Windows and Linux: one suite zip each** (`NEO-REDLINE-Suite-Windows-VST3.zip`, `NEO-REDLINE-Suite-Linux-VST3.zip`) replaces the four separate zips. Each holds both `.vst3` plugins, `INSTALL.txt` and `DAW Guides` (all five on Windows; only the generic guide on Linux, because those DAWs don't run on Linux). There is still no Windows or Linux installer.
- **Signed and notarized Mac installers.** The two Mac installers are signed with Developer ID (app, plugins and VST3s with the hardened runtime; `.pkg` with Developer ID Installer) and notarized by Apple, so macOS opens them without the "unidentified developer" warning. Tooling: `scripts/release_signed.sh`, `signing.sh`, `notarize.sh`. GitHub's own builds stay unsigned; the signed installers are made on Matt's Mac and uploaded to the release.

## [1.1.3] - 2026-12-20

- Version bump while the signing work was finished; no change for users of the plugins.

## [1.1.2] - 2026-12-19

- **One download for the standalone app.** `REDLINE-SYNTH-macOS-Standalone.pkg` (the old `REDLINE-SYNTH-App-Installer.pkg`, renamed) is now the only standalone download; the separate `REDLINE-SYNTH-macOS-Standalone.zip` is gone. The installer puts the app and both PDFs (`REDLINE SYNTH App Guide.pdf` and `REDLINE SYNTH Instructions.pdf`) in `/Applications/Fisher Dynamics`.

- **`REDLINE SYNTH App Guide.pdf`**, a 13-page guide to the standalone app for people who don't use a DAW: SYNTH tab first (choose a sound, test notes), then SEQUENCER (build a progression), then playing, arpeggio, glides, saving and MIDI import/export. Both Mac installers put it in `/Applications/Fisher Dynamics` next to `REDLINE SYNTH Instructions.pdf` (the Logic Pro guide).

## [1.1.1] - 2026-12-19

New in this version: the SYNTH page's test keyboard, IMPORT .MID in the standalone app, the updated instructions PDF. The entries below that mention these were first listed under 1.1.0.

## [1.1.0] - 2026-12-19

### Added
- **Arpeggiator**, in the sidechain dropdown (now titled SIDECHAIN + ARP): **Arp Up**, **Down**, **Up-Down** and **Random**, with RATE, GATE and OCTAVES (1 to 3). It plays the chord's notes one at a time, starts again at each slot, and is included in DROP MIDI and REC TAKE. In both plugins.
- **Curve editor for transitions.** The transition popup now draws SLIDE, TAPE STOP and FADE as a curve with two draggable dots (left/right sets the length, up/down the amount or depth), and sketches GLITCH, STRUM and CUT.
  - **SLIDE (glide):** a new **AMOUNT** (AUTO to the next root, or a fixed number of semitones, which also works into the same chord or a rest) and a new **CURVE** (Smooth, Linear, Sharp, Early, Late, Dive). Slots without a choice use **Smooth** for SLIDE, so slides now ease in and out; TAPE STOP and FADE keep the curves they had.
  - **TAPE STOP** and **FADE** also take a CURVE.
- **REDLINE SYNTH**, a second plugin: NEO // REDLINE's chord sequencer with a built-in synthesizer, as an Audio Unit instrument, a VST3 and (on macOS) a standalone app. NEO // REDLINE itself is unchanged and stays a MIDI FX plugin.
  - **SEQUENCER | SYNTH** tabs in the header. The SYNTH page has a 16-voice Juno-style synth: saw, pulse, triangle, sub and noise; PWM from hand, LFO or envelope; detune SPREAD; high-pass and 24 dB/oct resonant low-pass; two ADSR envelopes; LFO; and chorus I, II and I+II.
  - **36 factory sounds**, each with a Japanese sub-label, in sets of a Lead, a Chord and a Bass: four Synthwave sets, two Outrun sets, and one each for City Pop, Chip Tune, Italo Disco, Future Funk, Darksynth and Vaporwave. An EDITED tag shows when you've changed a loaded sound.
  - Responds to velocity, pitch bend, mod wheel, sustain pedal, and CC7 and CC11 (so LEVEL via CC, FADE and PUMP work).
  - Loading a sequence or demo leaves the sound alone. Sounds are saved with the project.
  - The macOS installer now installs both Audio Units.
  - **Standalone app with an icon.** The installer also puts **REDLINE SYNTH.app** (Intel and Apple Silicon) and **REDLINE SYNTH Instructions.pdf** into **/Applications/Fisher Dynamics**. The app has a new icon (`assets/AppIcon.svg`: a crimson sun over a grid, with the // from the wordmark). The app is signed ad hoc, not notarized.
  - **App-only installer**, `REDLINE-SYNTH-macOS-Standalone.pkg`: installs just the app and the instructions into `/Applications/Fisher Dynamics`, with no Audio Units (`scripts/make_app_installer.sh`). The full `NEO-REDLINE-Installer.pkg` stays the one that installs all the NEO plugins (and the app too). Built by GitHub Actions and attached to releases next to it.
  - **Test keyboard on the SYNTH page.** There, the keyboard now plays the sound while you hold a key (slide across keys to play a run) and never changes the chords. A **PLAY | EDIT NOTES** switch at the top right of the keyboard turns key-clicks back into note edits; the SEQUENCER tab is always in EDIT NOTES.
  - **IMPORT .MID in the standalone app**, in the place of DROP MIDI, which needs Logic's timeline. It reads a MIDI file as a chord sequence (up to 8 bars, 4/4; notes played together become a chord, plain chords are recognised by name, other notes are kept as custom notes; an arpeggio inside a bar becomes one chord; drums skipped) and replaces the current sequence. EXPORT .MID stays.
  - **REDLINE SYNTH Instructions.pdf**, a 15-page guide in the style of the app (`docs/tutorial/build_tutorial.py` builds it).
  - On GitHub Actions the macOS build now passes `CMAKE_OSX_ARCHITECTURES` explicitly: the default set in `CMakeLists.txt` never took effect, so earlier builds were for the build machine's architecture only.
  - 32 new engine checks of the synth, a plugin-level test of every factory sound, and `RedlineSynthRender`, which writes a WAV preview of every factory sound.
- **REC TAKE** captures the actual notes, velocity, pitch bend, and controller changes NEO sends during host playback. Stop Logic, then use **TAKE READY** to place it on the selected track or save it as a MIDI file. This does not require Logic's **Record MIDI to Track Here** setting or a REC signal from the host.
- **Sidechain dropdown** under the chord grid:
  - **Gate:** rhythmic stabs. Rate 1/4. to 1/32, including dotted and triplet values; gate length 5–100%.
  - **Pump (CC11)** and **Pump (CC7):** duck and swell as MIDI expression or volume, with rate, depth and release. The controller resets to 127 when the transport stops.
  - **Trigger:** incoming notes on the track fire the current slot's chord at their velocity, and note-off releases it. Trigger notes don't reach the instrument. While the transport is stopped, the selected slot plays.
  - All sidechain settings are automatable and saved with the project.
- **Preset bar** in the top middle of the header: ◀ ▶ step through presets, and clicking the name opens a menu with the demo sequences, your saved sequences (`~/Music/NEO REDLINE/Sequences`), *Save As…* and *Load from file…*. The current preset's name is saved with the project.
- **SAVE / LOAD** sequences as `.nrseq` files (default folder `~/Music/NEO REDLINE/Sequences`).
- **DROP MIDI** handle: drag the sequence onto a track in the timeline. **EXPORT .MID** saves it as a file. The export uses the playback engine, so gate rhythms and pump CC curves are included.
- **Two demo sequences** built into the plugin for every user:
  - **Demo 1 - Test Sequence:** A 7sus2 → F maj9 → C maj → G maj, with keyboard edits.
  - **Demo 2 - Rhythm Variation:** the same progression with split bars (quarters, halves, quarters, halves).

  Pick them from **LOAD → DEMO SEQUENCES**, or from Logic's plug-in settings menu. They also ship as `.nrseq` files in `presets/`.
- **OUTPUT column** (right edge, window now 1280 px wide):
  - **MIX** (wet/dry) balances NEO's chords against the notes coming into the plugin. In the middle you get both at full; toward the ends each side's velocity fades out.
  - **LEVEL** sets output level. A **VIA** switch under it picks the method:
    - **VEL** (default) scales note velocity, so it works on almost any instrument.
    - **CC7** sends volume.
    - **CC11** sends expression.
    - Many synths (Massive X, Serum, Vital) ignore CC7/CC11 unless you MIDI-learn them, which is why VEL is the default.
  - Double-click either fader to reset it.
  - CHANNEL moves here.
  - Both apply to DROP MIDI too.
- **Transitions between segments.** Each segment has a diamond at its start on the timeline (the first one is the loop wrap). Double-click it to open a popup; click outside or press Esc to close it.
  - **CUT:** a straight change, the default.
  - **GLITCH:** stutters the outgoing chord. Length, Rate.
  - **SLIDE:** pitch-bends toward the next root. Length, Bend range.
  - **FADE:** fades out and back in on CC11. Length, Depth.
  - **STRUM:** rolls the next chord's notes in. Speed, Up/Down.
  - **TAPE STOP:** pitch and volume dive into the change. Length, Bend range.

  Transitions are saved with the project and included in DROP MIDI. They're not applied in sidechain Trigger mode. Fade multiplies with Pump when both are on.
- **?** next to DROP MIDI explains what it does, and how to record a performance with Logic's *Record MIDI to Track Here*.
- **APPLY TO: SEQUENCE | SLOT | ↺** in the SLOT panel's title bar: choose whether the OCTAVE, VELOCITY, VOICING and INVERSION controls change the whole sequence or only the selected slot.
  - In SLOT mode, a slot's own values show a SLOT tag. Right-click one to make it follow the sequence again, or use ↺ to reset all of them.
  - Slots with their own velocity, voicing or inversion are tagged SET on the timeline.
  - Per-slot settings are saved with the project, in `.nrseq` files, and in MIDI exports.
- **One-click DROP MIDI** using the new **NEO REDLINE Helper** app: the region lands on the selected track at the playhead, or right after a region that's in the way. Dragging the handle still works.
- **ON TIMELINE state:** using DROP MIDI switches the plugin to standby while Logic plays, so the dropped region isn't doubled and the loop doesn't run on past it. The status box shows **ON TIMELINE** (formerly PRINTED). Any edit in NEO wakes it again, as does clicking ON TIMELINE.
- NEO no longer goes into standby just because Logic stopped recording; a stop does not prove Logic saved MIDI. For live takes, choose standby after placement if you want to hear only the saved region.
- The **?** guide is laid out as 1 Build it / 2 Drop it / 3 Record it live. It's an automatable parameter and is saved with the project.
- 25 new engine tests (122 in total).

### Fixed
- Improved AU recording-state detection when Logic supplies only the newer transport callback. In Logic testing, Musical Typing recorded, but NEO's audible free-running chords didn't land in the MIDI region. ON TIMELINE passes timeline MIDI through without Trigger intercepting it or MIX/LEVEL scaling it again.
- Switching chord slots during playback no longer queues an audition that can play after you stop. Clicking another slot while stopped replaces the previous audition immediately.
- The macOS installer could "update" a copy of the plugin in the build folder instead of the one in `/Library/Audio/Plug-Ins/Components`, so Logic kept the old version. The installer now carries the plugin as a zip and unpacks it into the Audio Units folder after installing, replacing any older copy.

### Changed
- Version 1.1.0 (Audio Unit and installer), so macOS and Logic pick it up as a new version.
- The velocity control moves in steps of 5.
- The SLOT OCT box is gone; per-slot octave is now OCTAVE in SLOT mode. The keyboard runs the full width and shows 6 octaves (C2–C8).
- **Space** starts and stops the sequence preview; **⌃ Control-Space** or **⇧ Space** restarts it from the top. The **SEQUENCE** button also starts and stops it.
- Removed the **Play Chord** button. With playback stopped, click a chord slot or a key on the piano keyboard to audition it directly.
- The chord grid panel is shorter, to make room for the sidechain strip.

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

[Unreleased]: https://github.com/MattMyles/NeoRedline/compare/v1.5.0...HEAD
[1.5.0]: https://github.com/MattMyles/NeoRedline/compare/v1.4.0...v1.5.0
[1.4.0]: https://github.com/MattMyles/NeoRedline/compare/v1.3.0...v1.4.0
[1.3.0]: https://github.com/MattMyles/NeoRedline/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/MattMyles/NeoRedline/compare/v1.1.5...v1.2.0
[1.1.5]: https://github.com/MattMyles/NeoRedline/compare/v1.1.4...v1.1.5
[1.1.4]: https://github.com/MattMyles/NeoRedline/compare/v1.1.3...v1.1.4
[1.1.3]: https://github.com/MattMyles/NeoRedline/compare/v1.1.2...v1.1.3
[1.1.2]: https://github.com/MattMyles/NeoRedline/compare/v1.1.1...v1.1.2
[1.1.1]: https://github.com/MattMyles/NeoRedline/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/MattMyles/NeoRedline/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/MattMyles/NeoRedline/releases/tag/v1.0.0
