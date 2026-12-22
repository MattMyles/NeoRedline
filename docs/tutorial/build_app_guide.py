#!/usr/bin/env python3
"""Builds "REDLINE SYNTH App Guide.pdf": a guide to the standalone macOS app for people who don't use a DAW at all.

Order: SYNTH tab first (choose a sound, test notes), then the SEQUENCER tab (build a chord progression), then playing,
arpeggio, glide, saving, exporting and importing MIDI.
Usage: python3 docs/tutorial/build_app_guide.py     (screenshots in img/app_*.png come from C8SnapshotSynth, see AGENTS.md)
"""
import os, sys
from common import *
import common

OUT_PDF = os.path.join(HERE, "..", "REDLINE SYNTH App Guide.pdf")
TOTAL = 14
LABEL = "APP GUIDE"


def page(n, en, ja, inner, ghost="音"):
    return common.page(n, TOTAL, en, ja, inner, ghost, LABEL)


CAP = 'class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em"'
pages = []

# ------------------------------------------------------------------ 1 cover
pages.append(f"""
<section class="page cover">
  <div class="grid"></div><div class="ghost jp" style="font-size:520px;right:-40px;bottom:-140px">和音</div>
  <div class="topstripe hazard" style="height:26px"></div><div class="rule" style="top:26px;height:4px"></div>
  <img class="icon" src="img/icon.png">
  <div class="big">
    <div class="wordmark"><span class="w">NEO</span><span class="sl a"></span><span class="sl b"></span><span class="w">REDLINE</span></div>
    <div class="underline"></div>
    <div class="tagline"><span class="syn">SYNTH</span><span class="ins cond">APP GUIDE</span></div>
    <div class="jpt jp">レッドライン・シンセ　アプリ使い方ガイド</div>
    <div class="sub">Pick a sound, try it on the keyboard, build a chord progression and play it. All inside the REDLINE SYNTH app: no other software needed.</div>
  </div>
  <div class="meta mono">FISHER DYNAMICS &nbsp;//&nbsp; VERSION 1.2.0 &nbsp;//&nbsp; DECEMBER 2026</div>
  <div class="bottomrule"></div><div class="bottomstripe hazard"></div>
</section>""")

# ------------------------------------------------------------------ 2 getting started
pages.append(page(2, "GETTING STARTED", "はじめに", f"""
<div class="cols">
  <div>
    <h3>WHAT THIS APP IS</h3>
    <p><b>REDLINE SYNTH</b> is a synthesizer with a <b>chord sequencer</b> built in. You choose a sound, then build a chord progression on a timeline, and the app plays it for you. It runs on its own: you don't need a recording program.</p>
    <h3>OPEN IT</h3>
    <ol>
      <li>Open <b>Applications → Fisher Dynamics → REDLINE SYNTH</b>. This guide is in the same folder.</li>
      <li>The first time, macOS may say it can't check the app. <b>Right-click the app → Open → Open</b>, or allow it in <b>System Settings → Privacy &amp; Security</b>.</li>
    </ol>
    <div class="note"><span class="tag">IF YOU GET LOST</span><b>Options → Reset to default state</b> puts the app back to its default state. Save anything you want to keep first.</div>
    <h3>MAKE SURE YOU CAN HEAR IT</h3>
    <ol>
      <li>Click the <b>Options</b> button in the window's title bar (top left) and choose <b>Audio/MIDI Settings…</b>.</li>
      <li>Pick your <b>output device</b> (your speakers or headphones). A <b>smaller buffer size</b> makes the keys answer faster; raise it if the sound crackles.</li>
      <li>Close the box. You'll test the sound on the next pages.</li>
    </ol>
  </div>
  <div>
    <div class="panel" style="margin-bottom:10px">
      <p><b class="cond" style="font-size:17px;letter-spacing:.08em">THE OPTIONS MENU</b></p>
      <ul>
        <li><b>Audio/MIDI Settings…</b>: sound output, and which MIDI keyboards are on.</li>
        <li><b>Save current state… / Load a saved state…</b>: keeps everything (sound, sequence and settings) in one file.</li>
        <li><b>Reset to default state</b>: starts fresh.</li>
      </ul>
      <p class="muted">The app remembers where you left off, so it reopens with your last sound and sequence.</p>
    </div>
    <div class="note"><span class="tag">HAVE A MIDI KEYBOARD?</span>Plug it in before or after opening the app. It should play the sound. If it doesn't, tick it in <b>Options → Audio/MIDI Settings</b>.</div>
    <div class="note"><span class="tag">TEMPO</span>This app has no DAW to give it a tempo, so it has its own: the number in the status box (starts at <b>120 BPM</b>, meter <b>4/4</b>). Click <b>&lt;</b> or <b>&gt;</b> under it to change it by 1 (hold <b>Shift</b> for 10), turn the mouse wheel over it, or double-click it and type a number (20 to 300). The app remembers it. When you export MIDI, the notes are the same whatever the tempo, and you set the tempo in the program you take them to.</div>
    <h3>THE PLAN</h3>
    <p><b>1.</b> SYNTH tab: choose a sound and test notes.<br><b>2.</b> SEQUENCER tab: build a chord progression.<br><b>3.</b> Play it, add an arpeggio or glides, stack layers.<br><b>4.</b> Save it, or export it as MIDI or MP3.</p>
  </div>
</div>""", "始"))

# ------------------------------------------------------------------ 3 the window
pins3 = [(735, 27), (900, 66), (1240, 30), (136, 127), (300, 127), (843, 127), (1244, 127), (210, 547), (262, 685), (1243, 684), (300, 666)]
legend3 = [
    "<b>SEQUENCER | SYNTH</b> tabs. SYNTH is the sound; SEQUENCER is the chords.",
    "<b>SEQUENCE</b> starts and stops the loop (or press <span class='kbd'>SPACE</span>).",
    "<b>Status box</b>: PREVIEW while playing, with tempo, bar and beat.",
    "<b>ROOT</b>: the note a chord is built on.",
    "<b>CHORD</b>: 52 chord types in 7 families.",
    "<b>SLOT</b>: the chord you're editing, plus octave, velocity, voicing and inversion.",
    "<b>OUTPUT</b>: MIX and LEVEL (see page 10).",
    "<b>KEYBOARD</b>: shows the chord. On the SYNTH tab it plays the sound.",
    "<b>SEQUENCE timeline</b>: up to 8 bars. Each box is a chord.",
    "<b>SAVE · LOAD · EXPORT .MID · EXPORT .MP3 · IMPORT .MID</b>.",
    "<b>Layers 1 to 4</b>, CLEAR LAYER and the LINK and COMBINE switches (page 13).",
]
pages.append(page(3, "THE WINDOW", "画面", f"""
<div class="cols">
  <div style="flex:none;width:690px">
    {fig("app_seq_prog.png", 690, pins3)}
    <p {CAP}>THE SEQUENCER TAB WITH A FOUR-CHORD PROGRESSION</p>
    <div class="note" style="margin-top:10px"><span class="tag">TWO TABS, ONE KEYBOARD</span>The <b>SYNTH</b> and <b>SEQUENCER</b> tabs share the keyboard and the timeline at the bottom. Only the middle of the window changes. The keyboard has a <b>PLAY | EDIT NOTES</b> switch: on the SYNTH tab it starts on PLAY (it plays the sound), on the SEQUENCER tab it starts on EDIT NOTES (it picks the chord's notes).</div>
  </div>
  <div>{legend(legend3)}</div>
</div>""", "画"))

# ------------------------------------------------------------------ 4 step 1: pick a sound
pins4 = [(733, 27), (1000, 124), (590, 166), (210, 547), (1090, 547)]
pages.append(page(4, "STEP 1 · PICK A SOUND", "音色を選ぶ", f"""
<div class="cols">
  <div>
    <ol>
      <li>Click the <b>SYNTH</b> tab at the top. The window shows the sound.</li>
      <li>Use the <b>◀ ▶</b> arrows on the sound bar to go through the <b>36 factory sounds</b> one by one.</li>
      <li>Or <b>click the sound's name</b> for the whole list. It is grouped by style (Synthwave, Outrun, City Pop, Chip Tune, Italo Disco, Future Funk, Darksynth, Vaporwave). Each sound is marked <b>LEAD</b>, <b>CHORD</b> or <b>BASS</b>.</li>
      <li><b>Hold a key</b> on the keyboard at the bottom to hear it (see the next page). Try a few sounds until one makes you smile.</li>
    </ol>
    <div class="note"><span class="tag">WHICH KIND?</span>Because the sequencer plays whole chords, any sound can be a chord sound. A <b>CHORD</b> sound suits the progression; a <b>BASS</b> on a low octave makes a heavy riff; a <b>LEAD</b> is bright and cutting.</div>
    <h3>SOUNDS TO TRY FIRST</h3>
    <ul>
      <li><b>NEON HORIZON</b> (Synthwave, chord) and <b>DUSK STRINGS</b> (Synthwave, chord): two chord sounds, one from each end of the Synthwave sets.</li>
      <li><b>OUTRUN ENGINE</b> (Synthwave, bass): to hear the same chords as a low riff.</li>
      <li><b>PIXEL BLAZE</b> (Chip Tune, lead): a very different style to compare.</li>
      <li>Then keep going: every sound is worth a few seconds, and your ear decides.</li>
    </ul>
    <div class="note"><span class="tag">YOUR SOUND IS KEPT</span>The app remembers your sound. Loading a sequence or a demo never changes it. <b>Each layer has its own sound</b> (page 13): choose the layer under the timeline first, and the sound you pick stays with it. The <span class="chip">EDITED</span> tag appears when you've moved a knob; choosing the sound again from the list puts it back.</div>
  </div>
  <div style="flex:none;width:600px">
    {fig("app_synth.png", 600, pins4)}
    {legend(["<b>SYNTH</b> tab", "<b>Sound bar</b>: ◀ ▶, or click the name", "<b>Sound controls</b> (page 6)", "<b>Keyboard</b>", "<b>PLAY | EDIT NOTES</b> switch"])}
  </div>
</div>""", "選"))

# ------------------------------------------------------------------ 5 step 1: test notes and shape
pages.append(page(5, "STEP 1 · TEST AND SHAPE", "試す", f"""
<div class="cols">
  <div>
    <h3>TEST THE SOUND</h3>
    <ul>
      <li><b>Click and hold a key</b> on the keyboard. It sounds for as long as you hold it. <b>Slide</b> across the keys to play a run.</li>
      <li>This keyboard is for <b>testing</b>. On the SYNTH tab it never changes your chords. It spans six octaves, and the range follows the octave of the selected chord.</li>
      <li><b>Low notes</b> test a bass sound, <b>high notes</b> a lead. Hold several notes at once with a <b>MIDI keyboard</b> to hear chords.</li>
      <li>The <b>EDIT NOTES</b> button (top right of the keyboard) turns key clicks into chord edits. You'll use it later. <b>PLAY</b> switches back.</li>
    </ul>
    <h3>CHANGE IT, ONE KNOB AT A TIME</h3>
    <ul>
      <li><b>Drag a knob</b> up or down. <b>Double-click</b> a knob to put it back to its default. The value shows under the knob.</li>
      <li>Hold a key while you turn <b>CUTOFF</b>: the sound opens and closes. It's the most important knob.</li>
      <li>For a <b>wider</b> sound, raise <b>SPREAD</b> to about 8 cents and switch on <b>CHORUS I</b>.</li>
      <li>For a <b>pluck</b>, shorten <b>AMP DECAY</b> and lower <b>SUSTAIN</b>. For a <b>pad</b>, raise <b>AMP ATTACK</b> and <b>RELEASE</b>.</li>
      <li><b>VOLUME</b> (right side, MASTER) is the loudness. Keep it below the top so loud chords don't clip.</li>
    </ul>
  </div>
  <div style="flex:none;width:470px">
    {fig("app_synth_keyheld.png", 470, crop=(0, 536, 1280, 120))}
    <p {CAP}>THE KEYBOARD ON THE SYNTH TAB: PLAY IS ON, SO KEYS MAKE SOUND</p>
    <div style="height:8px"></div>
    {fig("app_synth_edited.png", 470, crop=(0, 100, 1280, 48))}
    <p {CAP}>AFTER MOVING A KNOB, THE SOUND BAR SHOWS EDITED</p>
    {note("WON'T MAKE A SOUND?", "Open <b>Options → Audio/MIDI Settings</b> and check the output device. Then check <b>VOLUME</b> on the SYNTH tab and your Mac's volume.")}
  </div>
</div>
<h3 style="margin-top:12px">THREE QUICK EXPERIMENTS</h3>
<div class="cols">
  <div class="panel"><p><b>1 · OPEN AND CLOSE.</b> Hold a chord of three keys and slowly drag <b>CUTOFF</b> up and down.</p></div>
  <div class="panel"><p><b>2 · WIDEN IT.</b> Raise <b>SPREAD</b> to 8 cents, switch on <b>CHORUS I</b>, and play the same keys again.</p></div>
  <div class="panel"><p><b>3 · MOVE IT DOWN.</b> Set <b>RANGE</b> to 16' and play low notes. Raise <b>SUB</b> for weight.</p></div>
</div>""", "試"))

# ------------------------------------------------------------------ 6 synth controls
pages.append(page(6, "SYNTH CONTROLS", "操作", """
<div class="cols">
  <div>
    <table>
      <tr><th colspan="2">DCO 発振</th></tr>
      <tr><td>RANGE</td><td>16', 8' or 4': an octave down, normal, or an octave up.</td></tr>
      <tr><td>SAW · PULSE · TRI</td><td>The waveforms. Switch on one or mix several.</td></tr>
      <tr><td>SUB</td><td>A square wave one octave below, for weight.</td></tr>
      <tr><td>NOISE</td><td>White noise, for breath and grit.</td></tr>
      <tr><td>WIDTH</td><td>Pulse width, 5% to 50%. Narrow is thin and nasal; 50% is a hollow square.</td></tr>
      <tr><td>PWM SOURCE · PWM</td><td>MAN keeps the width fixed. LFO or ENV makes the LFO or the filter envelope sweep it, by the PWM amount.</td></tr>
      <tr><td>SPREAD</td><td>A second, detuned copy of the saw and pulse, 0 to 50 cents. A wide, slowly beating sound.</td></tr>
      <tr><td>TUNE</td><td>Fine pitch, ±100 cents.</td></tr>
      <tr><th colspan="2">FILTER フィルター</th></tr>
      <tr><td>HIGH-PASS</td><td>Thins out the low end. Off at the left.</td></tr>
      <tr><td>CUTOFF</td><td>Where the 24 dB/octave low-pass closes the sound, from 30 Hz to 18 kHz.</td></tr>
      <tr><td>RESONANCE</td><td>A peak at the cutoff. High settings whistle.</td></tr>
      <tr><td>ENV AMOUNT</td><td>How far the filter envelope opens (+) or closes (−) the cutoff.</td></tr>
      <tr><td>LFO · KEY FOLLOW</td><td>How much the LFO moves the cutoff, and how much higher notes open it.</td></tr>
    </table>
  </div>
  <div>
    <table>
      <tr><th colspan="2">AMP ENV 振幅 · FILTER ENV 変化</th></tr>
      <tr><td>ATTACK</td><td>Time to rise, 1 ms to 10 s.</td></tr>
      <tr><td>DECAY</td><td>Time to fall to the sustain level.</td></tr>
      <tr><td>SUSTAIN</td><td>The level held while the note is down.</td></tr>
      <tr><td>RELEASE</td><td>Time to fade after the note ends.</td></tr>
      <tr><th colspan="2">LFO 変調</th></tr>
      <tr><td>RATE</td><td>Speed, 0.1 to 30 Hz.</td></tr>
      <tr><td>DELAY</td><td>How long after a note starts before the vibrato fades in, up to 3 s.</td></tr>
      <tr><td>PITCH</td><td>Vibrato depth, up to ±1 semitone.</td></tr>
      <tr><th colspan="2">CHORUS コーラス</th></tr>
      <tr><td>I</td><td>Slow and gentle.</td></tr>
      <tr><td>II</td><td>A little deeper.</td></tr>
      <tr><td>I + II</td><td>Both on: fast and shallow.</td></tr>
      <tr><th colspan="2">MASTER 音量</th></tr>
      <tr><td>VELOCITY</td><td>How much note velocity changes the volume. 0% ignores it.</td></tr>
      <tr><td>BEND</td><td>Pitch-bend range, 1 to 24 semitones. Match it to your glides (page 11).</td></tr>
      <tr><td>VOLUME</td><td>Output level.</td></tr>
    </table>
    <div class="note"><span class="tag">LIKE A JUNO, BUT NOT A COPY</span>The layout follows the Roland Juno synths: one oscillator per voice, sub, noise, a resonant filter, an envelope and a chorus. It is our own design. SPREAD and the triangle wave are extras.</div>
  </div>
</div>""", "操"))

# ------------------------------------------------------------------ 7 the 36 sounds
pages.append(page(7, "THE 36 SOUNDS", "音色一覧", """
<table>
  <tr><th>STYLE</th><th>SET</th><th>LEAD</th><th>CHORD</th><th>BASS</th></tr>
  <tr><td>SYNTHWAVE</td><td>1</td><td>REDLINE CHASER</td><td>NEON HORIZON</td><td>OUTRUN ENGINE</td></tr>
  <tr><td>SYNTHWAVE</td><td>2 · night cruising</td><td>MIDNIGHT CRUISER</td><td>TAIL LIGHT HAZE</td><td>ASPHALT PULSE</td></tr>
  <tr><td>SYNTHWAVE</td><td>3 · plucks and stabs</td><td>SCANLINE PLUCK</td><td>GRID STAB</td><td>CHROME OCTAVES</td></tr>
  <tr><td>SYNTHWAVE</td><td>4 · slow and dreamy</td><td>AFTERGLOW SINGER</td><td>DUSK STRINGS</td><td>SLOW TIDE</td></tr>
  <tr><td>OUTRUN</td><td>1 · bright, driving</td><td>PALM HIGHWAY</td><td>SUNBURST CHORDS</td><td>TURBO PULSE</td></tr>
  <tr><td>OUTRUN</td><td>2 · plucks, swells</td><td>GLITTER PLUCK</td><td>CHECKERED FLAG</td><td>REV LIMITER</td></tr>
  <tr><td>CITY POP</td><td></td><td>VELVET SUNSET</td><td>MIDNIGHT FM</td><td>AOYAMA GROOVE</td></tr>
  <tr><td>CHIP TUNE</td><td></td><td>PIXEL BLAZE</td><td>ARCADE HYMN</td><td>TRIANGLE TREMOR</td></tr>
  <tr><td>ITALO DISCO</td><td></td><td>CHROME STROBE</td><td>ROMAN STAB</td><td>OCTAVE PULSE</td></tr>
  <tr><td>FUTURE FUNK</td><td></td><td>CANDY CIRCUIT</td><td>FILTER FLARE</td><td>RUBBER SLAP</td></tr>
  <tr><td>DARKSYNTH</td><td></td><td>CRIMSON ALARM</td><td>OBSIDIAN CHOIR</td><td>REACTOR GRIND</td></tr>
  <tr><td>VAPORWAVE</td><td></td><td>PASTEL MIRAGE</td><td>AQUA ATRIUM</td><td>SUBMARINE LOUNGE</td></tr>
</table>
<div class="cols" style="margin-top:14px">
  <div class="panel"><p><b>START HERE.</b> For your first progression try <b>NEON HORIZON</b> or <b>DUSK STRINGS</b> (chord sounds). Then switch to a bass sound and drop the octave to hear the same chords as a riff.</p></div>
  <div class="panel"><p><b>MAKE IT YOURS.</b> Start from the sound that's closest, then change one knob at a time. Pluck: short decay. Pad: slow attack. Bass: 16' range, more SUB, lower CUTOFF.</p></div>
</div>
<p class="muted" style="margin-top:10px">The sounds' levels are matched by measurement. How they sound is up to your ear, and every one can be changed.</p>
""", "響"))

# ------------------------------------------------------------------ 8 step 2: build a progression
pages.append(page(8, "STEP 2 · BUILD A PROGRESSION", "和音を作る", f"""
<div class="cols">
  <div>
    <p>A <b>chord progression</b> is a list of chords that follow each other. We'll build the classic <b>Am – F – C – G</b>.</p>
    <ol>
      <li>Click the <b>SEQUENCER</b> tab. The <b>SEQUENCE</b> timeline at the bottom has up to 8 bars; each box is one chord. <b>Slot 1</b> is selected.</li>
      <li>Click the root <b>A</b> on the left, then <b>min</b> in the CHORD grid. You hear <b>A minor</b> right away. The box shows <b>A min</b>.</li>
      <li>Click the second box. Choose root <b>F</b>, then <b>maj</b>.</li>
      <li>Third box: root <b>C</b>, chord <b>maj</b>. Fourth box: root <b>G</b>, chord <b>maj</b>.</li>
      <li>Press <b>SEQUENCE</b> (or <span class="kbd">SPACE</span>). The four chords loop in your sound. Press it again to stop.</li>
    </ol>
    <h3>OTHER PROGRESSIONS TO TRY</h3>
    <ul>
      <li><b>C – G – Am – F</b>: the most common pop progression.</li>
      <li><b>Am – G – F – E</b>: dark and dramatic (make the E a <b>maj</b> or <b>7</b>).</li>
      <li><b>Dm7 – G7 – Cmaj7 – Cmaj7</b>: smooth, jazzy.</li>
    </ul>
    <div class="note"><span class="tag">GOOD TO KNOW</span>Root first or chord first: either order works. An empty box is a <b>rest</b> (silence). <b>LENGTH</b> (in the SLOT panel) is how many bars loop; working in a later bar extends it for you.</div>
    <div class="note"><span class="tag">WANT TO CHANGE ONE?</span>Click its box and pick a different root or chord. <b>Right-click</b> a box (or press <b>CLEAR</b>) to empty it. <b>COPY</b> and <b>PASTE</b> move a chord to another box.</div>
  </div>
  <div style="flex:none;width:420px">
    {fig("app_seq_empty.png", 420, crop=(0, 0, 1280, 900))}
    <p {CAP}>1 · A NEW SEQUENCE: EVERY BOX IS A REST</p>
    <div style="height:8px"></div>
    {fig("app_seq_prog.png", 420, crop=(0, 0, 1280, 900))}
    <p {CAP}>2 · THE FINISHED AM – F – C – G</p>
  </div>
</div>""", "和"))

# ------------------------------------------------------------------ 9 shape the chords
pages.append(page(9, "SHAPE THE CHORDS", "和音を整える", f"""
<div class="cols">
  <div>
    <h3>CHORDS</h3>
    <ul>
      <li><b>Stack</b> chord types on one root: hold <span class="kbd">SHIFT</span> while clicking, or press <b>STACK</b>. Example: C maj + sus4.</li>
      <li>The grid has <b>52 chord types</b> in seven families: triads, 6ths, 7ths, adds, 9ths, 11ths and 13ths.</li>
      <li><b>Edit notes</b> on the KEYBOARD (make sure it says <b>EDIT NOTES</b>): click a key to add a note (a ring), click a lit key to remove it (an ✕). A removed note comes back if you click it again. In an empty box, the first key you click becomes the root.</li>
    </ul>
    <h3>BARS AND LENGTH</h3>
    <ul>
      <li>The buttons above each bar choose <b>1</b> (one chord), <b>1/2</b> (two) or <b>1/4</b> (four). Splitting copies the chord into the new boxes so you keep your music.</li>
      <li><b>LENGTH</b> sets the loop, 1 to 8 bars.</li>
    </ul>
    <h3>OCTAVE · VELOCITY · VOICING · INVERSION</h3>
    <ul>
      <li><b>OCTAVE</b> uses the note naming where C3 is middle C. <b>VELOCITY</b> is how hard the chord is played. <b>VOICING</b> is Close, Spread or Bass+ (an extra low root). <b>INVERSION</b> moves the lowest notes up, 0 to 3.</li>
      <li><b>APPLY TO</b>: <b>SEQUENCE</b> changes every chord; <b>SLOT</b> changes only the selected one. A slot with its own value shows a <b>SLOT</b> tag: <b>right-click</b> it to follow the sequence again, or press the round arrow to reset the whole box.</li>
    </ul>
  </div>
  <div style="flex:none;width:430px">
    {fig("app_seq_prog.png", 430, [(946, 127), (160, 547), (150, 685)], crop=(0, 104, 1280, 640))}
    {legend(["<b>SLOT</b>: the chord's name and notes, and its settings", "<b>KEYBOARD</b>: the chord's notes, lit", "<b>Bar splits</b> above the boxes"])}
    {note("TRY IT", "Select the F chord, switch on <b>STACK</b> and add <b>maj7</b> for a dreamier F. Or set <b>INVERSION</b> to 1 on the C so the chords move more smoothly.")}
  </div>
</div>
<h3 style="margin-top:12px">THREE THINGS TO TRY</h3>
<div class="cols">
  <div class="panel"><p><b>ADD COLOUR.</b> On each chord, stack <b>maj7</b> (or <b>m7</b> for minor chords) with <b>SHIFT</b>-click.</p></div>
  <div class="panel"><p><b>SPLIT A BAR.</b> Press <b>1/2</b> above bar 4 and give the second half a different chord, such as <b>E</b> maj.</p></div>
  <div class="panel"><p><b>OPEN IT UP.</b> Set <b>VOICING</b> to <b>Spread</b>, or <b>Bass+</b> for an extra low root.</p></div>
</div>""", "整"))

# ------------------------------------------------------------------ 10 play it
pages.append(page(10, "PLAY IT", "再生", f"""
<div class="cols">
  <div>
    <h3>START AND STOP</h3>
    <ul>
      <li>Press the <b>SEQUENCE</b> button, or <span class="kbd">SPACE</span>. The sequence loops over its <b>LENGTH</b>. Press again to stop.</li>
      <li><span class="kbd">CTRL</span>+<span class="kbd">SPACE</span> or <span class="kbd">SHIFT</span>+<span class="kbd">SPACE</span> restarts it from the top.</li>
      <li><span class="kbd">SPACE</span> works when the app's window has keyboard focus: click inside it first. If it doesn't respond, use the button.</li>
      <li>While it plays, clicking another box only <b>selects</b> it. You can change chords as it plays: the new notes take over on the next beat, with no stuck notes.</li>
    </ul>
    <h3>THE STATUS BOX</h3>
    <p><b>STOP</b>: nothing playing. <b>PREVIEW</b>: your loop is playing, with tempo (<b>120</b> until you change it), bar and beat.</p>
    <h3>HEAR A CHORD WITHOUT PLAYING</h3>
    <p>With the loop stopped, <b>click a box</b> to hear its chord, or <b>click a key</b> (in EDIT NOTES) to hear that note.</p>
    <h3>PLAY OVER IT</h3>
    <p>Notes from a <b>MIDI keyboard</b> play the same sound alongside the sequence. <b>MIX</b> in the OUTPUT column balances the chords against your keyboard: in the middle you get both at full strength; towards <b>DRY</b> the chords fade out, towards <b>WET</b> your own notes do. <b>LEVEL</b> is the loudness of the chords.</p>
  </div>
  <div style="flex:none;width:470px">
    {fig("app_playing.png", 470, [(848, 66), (1135, 62), (390, 800)], crop=(0, 0, 1280, 900))}
    {legend(["The <b>SEQUENCE</b> button", "<b>PREVIEW</b>, the tempo, with the bar and beat", "A thin line moves across the playing box"])}
    {note("WHERE AM I?", "On the timeline, a thin line in the playing box shows where the music is now. The sequence plays at the tempo shown (120 BPM until you change it) in 4/4.")}
  </div>
</div>
<h3 style="margin-top:12px">TRY THIS</h3>
<div class="cols">
  <div class="panel"><p>Start the loop, then <b>click the next box</b> and change its chord while the loop plays. Listen to it take over on the next beat.</p></div>
  <div class="panel"><p>With a <b>MIDI keyboard</b>, play a melody over the progression. Turn <b>MIX</b> toward <b>WET</b> to hear your notes more than the chords.</p></div>
</div>""", "再"))

# ------------------------------------------------------------------ 11 arp and glide
pages.append(page(11, "ARPEGGIO AND GLIDE", "アルペジオ · 滑", f"""
<div class="cols">
  <div>
    <h3>ARPEGGIATOR</h3>
    <p>An arpeggio plays a chord's notes <b>one at a time</b>. It's in the dropdown under the chord grid, titled <b>SIDECHAIN + ARP</b>.</p>
    <ol>
      <li>Open the <b>MODE</b> dropdown and choose <b>ARP UP</b>, <b>DOWN</b>, <b>UP-DN</b>, <b>RANDOM</b> <b>TRUE RANDOM</b>, <b>ROLL UP</b> or <b>ROLL DOWN</b> (a rolled chord: the notes start one after another and ring together; ROLL sets how long the roll takes). With TRUE RANDOM, the <b>VARIATION</b> arrows (&lt; and &gt;) pick another random pattern; each number is one pattern.</li>
      <li><b>RATE</b>: the length of each step, from 1/4. down to 1/32.</li>
      <li><b>GATE</b>: how much of each step the note sounds. <b>OCTAVES</b> (1 to 3): how far the pattern climbs.</li>
    </ol>
    <p class="muted">The pattern starts again at every box. The other modes in the same dropdown: <b>GATE</b> chops the chord into stabs; <b>PUMP</b> swells the sound like a sidechain compressor; <b>TRIGGER</b> plays a chord when you press a key on a MIDI keyboard. The arpeggio and PUMP use the same dropdown, so you choose one. For <b>one box only</b>, set <b>APPLY TO: SLOT</b> and the strip edits that box's own Off, Gate or Arp (right-click a value to hand it back). For <b>one layer only</b>, switch <b>LINK SETTINGS</b> off (page 13).</p>
    {fig("app_arp.png", 470, crop=(150, 470, 700, 60))}
    <p {CAP}>ARP UP-DN · 1/16 · GATE 60% · 2 OCTAVES</p>
  </div>
  <div>
    <h3>GLIDES AND OTHER TRANSITIONS</h3>
    <p><b>Double-click a diamond</b> between two boxes to set how the music changes into the next one. Click outside or press <span class="kbd">ESC</span> to close.</p>
    <p>Effects <b>stack</b>: click one to switch it on, click more to add them to the same change. Each has its own settings, the <b>×</b> on an effect takes just that one off, and <b>CUT</b> takes them all off.</p>
    <table>
      <tr><td>CUT</td><td>A plain change. The default.</td></tr>
      <tr><td>GLITCH</td><td>Stutters the old chord just before the change (RATE and GATE: lower the GATE for more silence between stutters).</td></tr>
      <tr><td>SLIDE</td><td>A glide of pitch into the next chord.</td></tr>
      <tr><td>FADE</td><td>Fades out and back in.</td></tr>
      <tr><td>STRUM</td><td>Rolls the new chord's notes in, up or down.</td></tr>
      <tr><td>TAPE STOP</td><td>Pitch and volume dive as if a tape slowed down.</td></tr>
    </table>
    <p style="margin-top:6px"><b>SLIDE</b> has a small picture: drag the <b>left dot</b> sideways for how long it takes, the <b>right dot</b> up or down for how far, and choose a <b>CURVE</b>.</p>
    {note("MAKE THE BEND RANGES MATCH", "A glide is made with pitch bend. In the glide box set <b>BEND RANGE</b> (±2, ±12 or ±24), and set <b>BEND</b> on the SYNTH tab (MASTER) to the same number. If they differ, the glide lands on the wrong note.")}
  </div>
</div>
<h3 style="margin-top:14px">TRY THESE</h3>
<div class="cols">
  <div class="panel"><p><b>SHIMMER.</b> <b>ARP UP</b>, RATE <b>1/16</b>, GATE about 60%, OCTAVES <b>2</b>, on a chord sound with a short release.</p></div>
  <div class="panel"><p><b>FALLING LINE.</b> <b>ARP DOWN</b> at <b>1/8</b> on a bass or pluck sound. Raise the GATE for a smoother line.</p></div>
  <div class="panel"><p><b>RISING SLIDE.</b> Double-click the diamond before the G chord, choose <b>SLIDE</b>, and match the two bend ranges.</p></div>
</div>""", "滑"))

# ------------------------------------------------------------------ 12 save, export, import
pages.append(page(12, "SAVE, EXPORT, IMPORT", "保存", f"""
<div class="cols">
  <div>
    <h3>SAVE AND LOAD</h3>
    <ul>
      <li><b>SAVE</b> writes your sequence as a <code>.nrseq</code> file (the suggested folder is <code>~/Music/NEO REDLINE/Sequences</code>). A saved sequence also remembers the <b>sound</b> it was saved with.</li>
      <li><b>LOAD</b> opens a file of yours or one of the two built-in demos. Loading a sequence file made without a sound leaves your current sound alone.</li>
      <li><b>Options → Save current state…</b> keeps the whole app in one file: sound, sequence and settings. <b>Load a saved state…</b> brings it back.</li>
    </ul>
    <h3>EXPORT .MID</h3>
    <ul>
      <li><b>EXPORT .MID</b> saves the sequence as a standard MIDI file you can open in any music program. It holds the notes, your chord edits, arpeggio, glides and transitions.</li>
      <li>The file has no tempo in it (the program you open it in sets the tempo) and <b>no sound</b>: it's just the notes.</li>
    </ul>
    <h3>EXPORT .MP3</h3>
    <ul>
      <li><b>EXPORT .MP3</b> saves the sound itself: pick 1, 2 or 4 passes of the loop, and it writes a 320 kbps MP3 of the sequence with your current sound (more on page 13).</li>
    </ul>
    <h3>IMPORT .MID</h3>
    <ul>
      <li><b>IMPORT .MID</b> reads a MIDI file as a chord sequence and <b>replaces</b> the one you have. Save first if you want to keep it.</li>
      <li>Notes played together become a chord. A plain chord is recognised by name; any other group of notes is kept exactly as <b>custom</b> notes. A run or arpeggio inside a bar becomes one chord.</li>
      <li>It reads up to <b>8 bars</b> as 4/4, and skips drums (channel 10). Slot settings and transitions aren't part of a MIDI file, so they start fresh.</li>
    </ul>
  </div>
  <div style="flex:none;width:420px">
    {fig("app_seq_prog.png", 420, [(1243, 684)], crop=(790, 666, 470, 40))}
    <p {CAP}>SAVE · LOAD · EXPORT .MID · EXPORT .MP3 · IMPORT .MID</p>
    <div style="height:8px"></div>
    {note("GETTING SOUND OUT OF THE APP", "Use <b>EXPORT .MP3</b> to keep what you make as a sound file. To keep it as notes instead, <b>export the MIDI</b> and play it with the <b>REDLINE SYNTH plug-in</b> (installed by the full installer) in any music program that can host Audio Units.")}
    {note("TIP", "Export, change the file in another program, then <b>import</b> it back to keep editing it here.")}
  </div>
</div>""", "保"))

# ------------------------------------------------------------------ 13 layers and mp3
pages.append(page(13, "LAYERS AND MP3", "重ねる", layers_mp3_body(standalone=True), "層"))

# ------------------------------------------------------------------ 14 reference
pages.append(page(14, "REFERENCE", "早見表", """
<div class="cols">
  <div>
    <h3>KEYS AND CLICKS</h3>
    <table>
      <tr><td>SPACE</td><td>Start or stop the loop (click inside the window first)</td></tr>
      <tr><td>CTRL / SHIFT + SPACE</td><td>Restart the loop from the top</td></tr>
      <tr><td>CLICK + HOLD a key</td><td>Hear the sound (SYNTH tab, PLAY)</td></tr>
      <tr><td>SHIFT + CLICK a chord</td><td>Stack it onto the box's chord</td></tr>
      <tr><td>RIGHT-CLICK a box</td><td>Clear it</td></tr>
      <tr><td>CLICK 1 2 3 4</td><td>Edit that layer (its lamp switches it on or off)</td></tr>
      <tr><td>RIGHT-CLICK a SLOT value</td><td>Follow the sequence again</td></tr>
      <tr><td>DOUBLE-CLICK a knob or fader</td><td>Reset to the default</td></tr>
      <tr><td>DOUBLE-CLICK a diamond</td><td>Open the transition</td></tr>
      <tr><td>ESC</td><td>Close a popup</td></tr>
    </table>
    <h3>GOOD HABITS</h3>
    <ul>
      <li>Choose your <b>sound first</b>, then build chords. Sounds and chords are independent: change either any time.</li>
      <li>Save a sequence you like before you <b>import</b> a file, because import replaces it.</li>
      <li>Keep <b>VOLUME</b> below the top and use <b>LEVEL</b> to balance.</li>
    </ul>
  </div>
  <div>
    <h3>IF SOMETHING'S WRONG</h3>
    <table>
      <tr><td>NO SOUND</td><td>Check <b>Options → Audio/MIDI Settings</b> (output device), then <b>VOLUME</b> on the SYNTH tab, then your Mac's volume.</td></tr>
      <tr><td>MIDI KEYBOARD SILENT</td><td>Unplug and replug it, then tick it in <b>Options → Audio/MIDI Settings</b>.  The synth answers every MIDI channel.</td></tr>
      <tr><td>CRACKLING OR LAG</td><td>Raise the buffer size for crackles; lower it for lag, in <b>Audio/MIDI Settings</b>.</td></tr>
      <tr><td>MAC BLOCKS THE APP</td><td>Right-click the app → <b>Open</b>, or allow it in System Settings → Privacy &amp; Security.</td></tr>
      <tr><td>KEYS CHANGE MY CHORD</td><td>The keyboard is on <b>EDIT NOTES</b>. Press <b>PLAY</b> to test sounds instead.</td></tr>
      <tr><td>KEYS DON'T SOUND ON SEQUENCER</td><td>In EDIT NOTES a click edits the chord and plays that note once. To hold a note, use the SYNTH tab's PLAY mode.</td></tr>
      <tr><td>SLIDES SOUND WRONG</td><td>The bend ranges differ. Set BEND RANGE (glide box) and BEND (SYNTH tab) to the same number.</td></tr>
      <tr><td>SPACE DOES NOTHING</td><td>Click inside the window first, or use the SEQUENCE button.</td></tr>
      <tr><td>I WANT ANOTHER TEMPO</td><td>Click <b>&lt;</b> or <b>&gt;</b> under the BPM number in the status box (or double-click the number and type one). The MP3 export uses it too. In a DAW the plugin always follows the DAW's tempo instead.</td></tr>
      <tr><td>IS THERE A NEWER VERSION?</td><td>Click <b>CHECK FOR UPDATES</b> at the bottom right of the window. If one is out, choose <b>UPDATE NOW</b>: the app downloads the installer, checks it is signed by Fisher Dynamics, opens it and closes itself. Type your Mac password in the installer, then open the app again. This updates the app only; the Audio Unit plugins in Logic come from the Audio Unit or Full Suite installer on the release page. The app also looks once when it starts, and turns the link red if there is a newer version.</td></tr>
      <tr><td>A NOTE CUTS OUT</td><td>Two layers play the same note and COMBINE NOTES is off, so one layer letting go ends both. Turn COMBINE NOTES on, or give the layers different octaves.</td></tr>
    </table>
    <div class="note"><span class="tag">FISHER DYNAMICS</span>NEO // REDLINE and REDLINE SYNTH. Free and open source (AGPL-3.0): github.com/MattMyles/NeoRedline</div>
  </div>
</div>""", "助"))

assert len(pages) == TOTAL, len(pages)
build(pages, "REDLINE SYNTH App Guide", "app_guide.html", OUT_PDF, "--html-only" in sys.argv)
