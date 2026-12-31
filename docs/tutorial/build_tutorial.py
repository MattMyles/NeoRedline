#!/usr/bin/env python3
"""Builds "REDLINE SYNTH Instructions.pdf" (the plug-in guide, for use in Logic Pro) in the style of the app.

Writes tutorial.html next to this script and prints it to PDF with Google Chrome (headless).
Usage: python3 docs/tutorial/build_tutorial.py
The screenshots in img/ come from the UI renderer (C8SnapshotSynth, see AGENTS.md).
"""
import os, sys
from common import *
import common

OUT_PDF = os.path.join(HERE, "..", "REDLINE SYNTH Instructions.pdf")
TOTAL = 16


def page(n, en, ja, inner, ghost="音"):
    return common.page(n, TOTAL, en, ja, inner, ghost)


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
    <div class="tagline"><span class="syn">SYNTH</span><span class="ins cond">INSTRUCTIONS</span></div>
    <div class="jpt jp">レッドライン・シンセ　使い方ガイド</div>
    <div class="sub">A chord sequencer with a synthesizer built in. Write a progression, pick a sound, and put it on your timeline. This guide covers the app, the Audio Unit and the standalone version.</div>
  </div>
  <div class="meta mono">FISHER DYNAMICS &nbsp;//&nbsp; VERSION 1.5.0 &nbsp;//&nbsp; DECEMBER 2026</div>
  <div class="bottomrule"></div><div class="bottomstripe hazard"></div>
</section>""")

# ------------------------------------------------------------------ 2 what you have
pages.append(page(2, "WHAT YOU HAVE", "はじめに", """
<div class="cols">
  <div>
    <h3>THE INSTALLER PUTS THREE THINGS ON YOUR MAC</h3>
    <div class="panel" style="margin-bottom:10px">
      <p><b class="cond" style="font-size:17px;letter-spacing:.08em">REDLINE SYNTH</b> &nbsp;<span class="chip">INSTRUMENT</span></p>
      <p>The chord sequencer <b>with a synthesizer inside</b>, so it makes its own sound. In Logic Pro: the <b>Instrument</b> slot, <b>AU Instruments → Fisher Dynamics → REDLINE SYNTH</b>.</p>
    </div>
    <div class="panel dim" style="margin-bottom:10px">
      <p><b class="cond" style="font-size:17px;letter-spacing:.08em">NEO // REDLINE</b> &nbsp;<span class="chip">MIDI FX</span></p>
      <p>The same sequencer with no sound of its own. It sends chords to <b>whatever instrument is already on the track</b>. In Logic Pro: the <b>MIDI FX</b> slot, <b>Audio Units → Fisher Dynamics → NEO // REDLINE</b>.</p>
    </div>
    <div class="panel" style="margin-bottom:10px">
      <p><b class="cond" style="font-size:17px;letter-spacing:.08em">REDLINE SYNTH.app</b> &nbsp;<span class="chip">STANDALONE</span></p>
      <p>The same instrument as its own app, no DAW needed. It is in <code>/Applications/Fisher Dynamics</code> together with this guide.</p>
    </div>
    <p class="muted">Everything about chords, arpeggios, transitions and getting notes onto the timeline works the same in all of them. Only REDLINE SYNTH has the <b>SYNTH</b> page and sounds.</p>
  </div>
  <div>
    <h3>INSTALLING</h3>
    <ol>
      <li>Open <b>NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg</b> (or the AU installer, if you only want the plugins) and follow the steps. It asks for your Mac password.</li>
      <li>The first time, macOS may block it because the installer isn't signed yet: <b>right-click the .pkg → Open</b>, or allow it in <b>System Settings → Privacy &amp; Security</b>.</li>
      <li>Quit Logic Pro with <span class="kbd">⌘Q</span> and open it again, so it finds the new plug-ins.</li>
    </ol>
    <div class="note"><span class="tag">NOT LISTED?</span>In Logic Pro open <b>Settings → Plug-in Manager</b> and click <b>Reset &amp; Rescan Selection</b>. NEO // REDLINE only appears in a <b>MIDI FX</b> slot, and REDLINE SYNTH only in an <b>Instrument</b> slot.</div>
    <h3>WHAT IS IN /APPLICATIONS/FISHER DYNAMICS</h3>
    <ul><li><b>REDLINE SYNTH.app</b>, the standalone instrument</li><li><b>REDLINE SYNTH Instructions.pdf</b>, this guide</li></ul>
    <p class="muted">The two Audio Units live where Logic looks for them, in <code>/Library/Audio/Plug-Ins/Components</code>.</p>
  </div>
</div>""", "音"))

# ------------------------------------------------------------------ 3 quick start
pages.append(page(3, "QUICK START", "クイックスタート", f"""
<div class="cols">
  <div style="flex:1.05">
    <ol>
      <li><b>Add a track.</b> Create a <b>software instrument</b> track in Logic Pro. Click its <b>Instrument</b> slot and choose <b>AU Instruments → Fisher Dynamics → REDLINE SYNTH</b>. The window opens.</li>
      <li><b>Pick a slot, then a chord.</b> At the bottom is the <b>SEQUENCE</b> timeline: click a box (a <em>slot</em>). Then click a <b>ROOT</b> on the left and a <b>chord</b> in the grid. You hear it right away while Logic is stopped.</li>
      <li><b>Fill in the rest.</b> Click the other slots and choose chords. Use the <b>1 · 1/2 · 1/4</b> buttons above a bar to put two or four chords in it.</li>
      <li><b>Play.</b> Press Play in Logic. The sequence follows Logic's tempo and loops over your <b>LENGTH</b>. (Or press <span class="kbd">SPACE</span> in the plug-in window to hear it without starting Logic.)</li>
      <li><b>Choose a sound.</b> Click the <b>SYNTH</b> tab at the top, then use <b>◀ ▶</b> to step through the 36 sounds, or click the name for the list.</li>
      <li><b>Make it move.</b> Back on <b>SEQUENCER</b>, open the dropdown under the chord grid and try an <b>ARP</b> mode.</li>
      <li><b>Put it on the timeline.</b> Drag the <b>DROP MIDI</b> handle onto a track, or use <b>REC TAKE</b> (page 14). In the standalone app, use <b>EXPORT .MID</b> and bring the file into your DAW.</li>
    </ol>
  </div>
  <div style="flex:.95">
    {fig("main.png", 470, crop=(0, 0, 1280, 900))}
    <p class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em">THE SEQUENCER PAGE OF REDLINE SYNTH</p>
    {note("STANDALONE APP", "Open <b>REDLINE SYNTH.app</b>, click <b>SEQUENCE</b> (or press <span class='kbd'>SPACE</span>) to play at 120 BPM, and choose your sound output and MIDI keyboard in the app's <b>Options → Audio/MIDI Settings</b>.")}
  </div>
</div>""", "始"))

# ------------------------------------------------------------------ 4 tour
pins4 = [(737, 27), (700, 66), (895, 66), (889, 28), (1235, 82), (128, 127), (300, 127), (230, 529), (946, 127), (1245, 127), (160, 547), (200, 685), (1190, 666), (300, 666)]
legend4 = [
    "<b>SEQUENCER | SYNTH</b> tabs (REDLINE SYNTH only): switch between the chords and the sound.",
    "<b>Preset bar</b>: ◀ ▶ step through saved <em>sequences</em> and the two demos. Click the name for the list.",
    "<b>SEQUENCE</b> plays your loop without Logic's transport (<span class='kbd'>SPACE</span>).",
    "<b>REC TAKE</b> records what the plug-in plays while Logic runs (page 14).",
    "<b>Status box</b>: STOP, PLAY, PREVIEW, REC or ON TIMELINE, with tempo, bar and beat.",
    "<b>ROOT</b>: the 12 root notes.",
    "<b>CHORD</b>: 52 chord types in 7 families.",
    "<b>SIDECHAIN + ARP</b>: Gate, Pump, Trigger and the arpeggiator.",
    "<b>SLOT</b>: the chord you're editing, plus octave, velocity, voicing and inversion.",
    "<b>OUTPUT</b>: MIX, LEVEL and MIDI channel.",
    "<b>KEYBOARD</b>: shows the chord. Click keys to add or remove notes. On the SYNTH page it plays the sound instead (<b>PLAY | EDIT NOTES</b>).",
    "<b>SEQUENCE timeline</b>: up to 8 bars. Click a slot to edit it. The diamonds are transitions.",
    "<b>SAVE · LOAD · EXPORT .MID · EXPORT .MP3 · DROP MIDI</b>: keep it, or put it on the timeline. In the standalone app DROP MIDI is <b>IMPORT .MID</b>. (EXPORT .MP3 is REDLINE SYNTH only.)",
    "<b>Layers 1 to 4</b>, CLEAR LAYER and the LINK and COMBINE switches (page 15).",
]
pages.append(page(4, "THE WINDOW", "画面", f"""
<div class="cols">
  <div style="flex:none;width:690px">
    {fig("main.png", 690, pins4)}
    <div style="display:flex;gap:14px;margin-top:10px;align-items:flex-start">
      <div style="width:337px">{fig("main.png", 337, crop=(850, 108, 310, 160))}
        <p class="muted mono" style="font-size:9.5px;margin-top:4px;letter-spacing:.06em">THE SLOT READOUT: NAME, NOTES AND THE KEYS IT USES</p></div>
      <div style="width:337px">{fig("main.png", 337, crop=(790, 10, 480, 92))}
        <p class="muted mono" style="font-size:9.5px;margin:4px 0 8px;letter-spacing:.06em">REC TAKE, SEQUENCE AND THE STATUS BOX</p>
        {fig("main.png", 337, crop=(790, 666, 470, 40))}
        <p class="muted mono" style="font-size:9.5px;margin-top:4px;letter-spacing:.06em">SAVE · LOAD · EXPORT .MID · EXPORT .MP3 · DROP MIDI</p></div>
    </div>
  </div>
  <div>{legend(legend4)}</div>
</div>""", "画"))

# ------------------------------------------------------------------ 5 building a progression
pages.append(page(5, "BUILDING A PROGRESSION", "和音を作る", f"""
<div class="cols">
  <div>
    <h3>CHORDS</h3>
    <ul>
      <li><b>Click a slot</b> in the SEQUENCE timeline, then a <b>ROOT</b> and a <b>chord</b>. Slots start empty (a rest). You can also type the root: <span class="kbd">A</span> to <span class="kbd">G</span>, with <span class="kbd">SHIFT</span> for a sharp.</li>
      <li><b>Stack</b> chord types on one root: hold <span class="kbd">SHIFT</span> while clicking, or turn on <b>STACK</b>. Example: C maj + sus4.</li>
      <li><b>Edit notes</b> on the KEYBOARD (on the SYNTH page, first switch the keyboard to <b>EDIT NOTES</b>): click a key to add a note (a ring), click a lit key to remove it (an ✕). Edits follow the root if you change it. In an empty slot, the first key you click becomes the root.</li>
      <li><b>CLEAR</b> or <b>right-click</b> a slot to empty it. <b>COPY</b> and <b>PASTE</b> move a chord to another slot.</li>
      <li>Want a second part (a bass line, a higher voicing)? The <b>1 2 3 4</b> buttons above the timeline give you <b>four layers</b> that play together: see page 15.</li>
    </ul>
    <h3>BARS AND LENGTH</h3>
    <ul>
      <li><b>LENGTH</b> sets the loop: 1 to 8 bars. Working in a later bar extends it for you.</li>
      <li>The buttons above each bar choose <b>1</b> (one chord), <b>1/2</b> (two) or <b>1/4</b> (four). Splitting copies the chord into the new slots so you keep your music.</li>
    </ul>
    <h3>OCTAVE · VELOCITY · VOICING · INVERSION</h3>
    <ul>
      <li><b>OCTAVE</b> uses Logic's numbering (C3 = middle C). <b>VOICING</b> is Close, Spread or Bass+. <b>INVERSION</b> goes 0 to 3.</li>
      <li><b>APPLY TO</b> (top right of the SLOT panel): <b>SEQUENCE</b> changes every slot, <b>SLOT</b> changes only the selected one. In SLOT mode a value that differs shows a SLOT tag; <b>right-click it</b> to follow the sequence again, or press the round-arrow <b>RESET</b> button next to APPLY TO to reset the whole slot. Slots with their own settings are tagged SET on the timeline.</li>
    </ul>
  </div>
  <div style="flex:none;width:470px">
    {fig("main.png", 470, [(128,127),(300,127),(946,127),(160,547),(200,685)], crop=(0, 104, 1280, 640))}
    <div style="margin-top:8px">{legend(["<b>ROOT</b> list","<b>CHORD</b> grid (hold SHIFT to stack)","<b>SLOT</b> panel and APPLY TO","<b>KEYBOARD</b> (click notes in and out)","<b>SEQUENCE</b> slots and bar splits"])}</div>
    {note("TIP", "Edit the chord on a slot while Logic is playing: the new notes take over on the next beat of the loop, with no stuck notes.")}
  </div>
</div>""", "和"))

# ------------------------------------------------------------------ 6 playing and auditioning
pages.append(page(6, "PLAYING AND LISTENING", "再生", f"""
<div class="cols">
  <div>
    <h3>WHILE LOGIC IS STOPPED</h3>
    <ul>
      <li><b>Click a slot</b> to hear its chord. <b>Click a piano key</b> to hear that note. Each click replaces the last, and nothing gets stuck.</li>
      <li><span class="kbd">SPACE</span> starts and stops NEO's own loop, at the project tempo, without Logic's transport. <span class="kbd">CTRL</span>+<span class="kbd">SPACE</span> or <span class="kbd">SHIFT</span>+<span class="kbd">SPACE</span> restarts it from the top. The <b>SEQUENCE</b> button does the same.</li>
      <li>The window needs keyboard focus for <span class="kbd">SPACE</span>: click anywhere in it first. If Logic keeps the space bar, use the button.</li>
    </ul>
    <h3>WHEN LOGIC PLAYS</h3>
    <ul>
      <li>The sequence <b>locks to Logic</b>: tempo, time signature and playhead. It loops over your LENGTH, and follows a cycle or a jump of the playhead cleanly.</li>
      <li>Clicking another slot while Logic plays only selects it. It never cuts the loop off.</li>
      <li>Notes you play on the track still reach the sound (see MIX on page 12).</li>
    </ul>
    <h3>WHAT IT LOOKS LIKE</h3>
    {fig("playing.png", 440, crop=(790, 10, 480, 92))}
    <p class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em">PREVIEW: NEO'S OWN LOOP IS RUNNING, WITH THE TEMPO, BAR AND BEAT.</p>
  </div>
  <div>
    <h3>THE STATUS BOX</h3>
    <table>
      <tr><th>SHOWS</th><th>MEANS</th></tr>
      <tr><td>STOP</td><td>Logic is stopped and no preview is running.</td></tr>
      <tr><td>PLAY</td><td>Logic is playing and the sequence is playing with it.</td></tr>
      <tr><td>PREVIEW</td><td>NEO's own loop is running (SPACE or SEQUENCE).</td></tr>
      <tr><td>REC</td><td>A REC TAKE is capturing (page 14).</td></tr>
      <tr><td>ON TIMELINE</td><td>Standby: the sequence went onto the timeline, so the plug-in stays quiet while Logic plays. Click it, or edit anything, to wake it.</td></tr>
    </table>
    <h3>THE PRESET BAR</h3>
    <p>The bar at the top (◀ name ▶) is for <b>sequences</b>: the two demos, and the <code>.nrseq</code> files you save into <code>~/Music/NEO REDLINE/Sequences</code>. Sounds have their own bar on the SYNTH page. Loading a sequence never changes your sound.</p>
    <div class="note"><span class="tag">WHERE DO MY CHANGES GO?</span>Everything is saved <b>inside your Logic project</b>: chords, settings and, in REDLINE SYNTH, the sound.</div>
  </div>
</div>""", "音"))

# ------------------------------------------------------------------ 7 synth page
pins7 = [(930, 124), (585, 167), (1225, 167), (275, 363), (565, 363), (808, 363), (958, 392), (1228, 363)]
legend7 = [
    "<b>Sound preset bar</b>: ◀ ▶ or click the name for all 36, grouped by style. <span class='chip'>EDITED</span> appears when you move a control.",
    "<b>DCO</b>: the oscillator. Range, waveforms, pulse width and detune.",
    "<b>FILTER</b>: high-pass and the resonant low-pass.",
    "<b>AMP ENV</b>: how the volume rises and falls.",
    "<b>FILTER ENV</b>: how the brightness rises and falls.",
    "<b>LFO</b>: vibrato and slow movement.",
    "<b>CHORUS</b>: I, II or both.",
    "<b>MASTER</b>: velocity feel, pitch-bend range, volume.",
]
pages.append(page(7, "THE SYNTH PAGE", "音色", f"""
<div class="cols">
  <div style="flex:none;width:660px">{fig("synth.png", 660, pins7, crop=(0, 98, 1280, 440))}
    <p class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em">THE SYNTH TAB. THE KEYBOARD AND SEQUENCE STAY VISIBLE BELOW IT.</p></div>
  <div>{legend(legend7)}</div>
</div>
<div class="cols" style="margin-top:2px">
  <div><h3>USING THE CONTROLS</h3>
  <ul><li><b>Drag a knob</b> up or down. <b>Double-click</b> it to reset it to its default. The value shows under the knob.</li>
  <li>Click a <b>waveform</b> or <b>CHORUS</b> button to switch it on or off. <b>RANGE</b> and <b>PWM SOURCE</b> pick one of three.</li></ul></div>
  <div><h3>GOOD TO KNOW</h3>
  <ul><li>The <b>KEYBOARD</b> under the synth is a <b>test keyboard</b>: <b>click and hold</b> a key to hear the sound, and slide across the keys to play a run. It never changes your chords. Press <b>EDIT NOTES</b> (top right of the keyboard) to pick the chord's notes with it instead; <b>PLAY</b> switches back. Going back to the SEQUENCER tab switches to EDIT NOTES.</li>
  <li>The synth has <b>32 voices</b>, so big chords with long releases are fine. <b>Each layer has its own sound</b>: the tag <b>LAYER 2 SOUND</b> on the sound bar says which layer you are editing. Choose the layer under the timeline first (page 15).</li>
  <li>It answers <b>velocity</b>, <b>pitch bend</b>, the <b>mod wheel</b> (vibrato), the <b>sustain pedal</b>, and <b>CC7 / CC11</b> as volume and expression.</li></ul></div>
</div>
<h3 style="margin-top:14px">THREE THINGS TO TRY</h3>
<div class="cols">
  <div class="panel"><p><b>1 · OPEN AND CLOSE.</b> Play a chord and drag <b>CUTOFF</b> up and down. This is the most important knob in the synth.</p></div>
  <div class="panel"><p><b>2 · GET WIDE.</b> Raise <b>SPREAD</b> to about 8 cents and switch on <b>CHORUS I</b>. Then add a little <b>PWM</b>.</p></div>
  <div class="panel"><p><b>3 · SHAPE THE NOTE.</b> Shorten <b>AMP DECAY</b> and lower <b>SUSTAIN</b> for a pluck. Raise <b>AMP ATTACK</b> for a pad.</p></div>
</div>""", "色"))

# ------------------------------------------------------------------ 8 controls reference
pages.append(page(8, "SYNTH CONTROLS", "操作", """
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
      <tr><td>SPREAD</td><td>Adds a second, detuned copy of the saw and pulse, 0 to 50 cents. It makes a wide, slowly beating sound.</td></tr>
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
      <tr><td>BEND</td><td>Pitch-bend range, 1 to 24 semitones. <b>Match it to your slides</b> (page 13).</td></tr>
      <tr><td>VOLUME</td><td>Output level.</td></tr>
    </table>
    <div class="note"><span class="tag">LIKE A JUNO, BUT NOT A COPY</span>The layout follows the Roland Juno synths: one oscillator per voice, sub, noise, a resonant filter, an envelope and a chorus. It is our own design. SPREAD and the triangle wave are extras.</div>
  </div>
</div>""", "操"))

# ------------------------------------------------------------------ 9 sounds
pages.append(page(9, "THE 36 SOUNDS", "音色一覧", """
<div class="cols">
  <div style="flex:1.2">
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
  </div>
  <div style="flex:.8">
    <h3>CHOOSING A SOUND</h3>
    <ul>
      <li>Go to the <b>SYNTH</b> tab. <b>◀ ▶</b> step through the list in order. <b>Click the name</b> for a menu grouped by style, with each sound's role (LEAD, CHORD or BASS).</li>
      <li>Each sound has a Japanese name under its English one.</li>
      <li>Move any knob and the <span class="chip">EDITED</span> tag appears. Loading the sound again undoes your changes.</li>
    </ul>
    <h3>WHICH SOUND FOR WHAT?</h3>
    <ul>
      <li>Use a <b>CHORD</b> sound for the progression itself, a <b>BASS</b> for single low notes, and a <b>LEAD</b> when you add melody.</li>
      <li>Because NEO plays whole chords, any sound works as a chord sound. A BASS sound on a low octave makes a heavy riff.</li>
    </ul>
    <div class="note"><span class="tag">REMEMBER</span>The sound is saved with your Logic project. To reuse a sound across projects, load the same preset again.</div>
  </div>
</div>""", "響"))

# ------------------------------------------------------------------ 10 make it yours
pages.append(page(10, "MAKE IT YOURS", "音作り", """
<p class="muted">Start from a factory sound that is close, then change one thing at a time.</p>
<div class="cols" style="margin-top:6px">
  <div>
    <div class="panel" style="margin-bottom:10px"><h3>WIDER</h3>
      <p>Raise <b>SPREAD</b> to 6–10 cents and switch on <b>CHORUS I</b>. Add a little <b>PWM</b> with the source on <b>LFO</b>.</p></div>
    <div class="panel" style="margin-bottom:10px"><h3>A PLUCK</h3>
      <p>Shorten <b>AMP DECAY</b> and <b>FILTER DECAY</b>, lower <b>SUSTAIN</b>, and raise <b>ENV AMOUNT</b> so the sound opens on the attack then closes. Try <b>SCANLINE PLUCK</b>.</p></div>
    <div class="panel"><h3>A SLOW PAD</h3>
      <p>Raise <b>AMP ATTACK</b> to a few hundred milliseconds and <b>RELEASE</b> to a second or more. Switch on both CHORUS buttons. Try <b>DUSK STRINGS</b>.</p></div>
  </div>
  <div>
    <div class="panel" style="margin-bottom:10px"><h3>A HEAVIER BASS</h3>
      <p>Set <b>RANGE</b> to 16', raise <b>SUB</b>, lower <b>CUTOFF</b> and add a little <b>RESONANCE</b>. A short <b>FILTER DECAY</b> gives each note a punch. Try <b>OUTRUN ENGINE</b>.</p></div>
    <div class="panel" style="margin-bottom:10px"><h3>CHIP TUNE</h3>
      <p>Use <b>PULSE</b> only, open the <b>CUTOFF</b> fully, set <b>RESONANCE</b> to 0, and keep the envelopes short. Narrow <b>WIDTH</b> (25% or 12.5%) is the classic sound. Try <b>PIXEL BLAZE</b>.</p></div>
    <div class="panel"><h3>MORE LIFE</h3>
      <p>Raise <b>LFO PITCH</b> a little and set <b>LFO DELAY</b> to about half a second, so vibrato arrives after each note starts. Use <b>KEY FOLLOW</b> so high notes aren't duller than low ones.</p></div>
  </div>
</div>
""", "創"))

# ------------------------------------------------------------------ 11 arp
pages.append(page(11, "ARPEGGIATOR", "アルペジオ", f"""
<div class="cols">
  <div>
    <p>An arpeggio plays a chord's notes <b>one at a time</b> instead of together. It lives in the dropdown under the chord grid (titled <b>SIDECHAIN + ARP</b>), in both plug-ins.</p>
    <ol>
      <li>Open the <b>MODE</b> dropdown and choose an <b>ARP</b> entry.</li>
      <li>Set <b>RATE</b>, the length of each step, from 1/4. down to 1/32, with dotted and triplet values.</li>
      <li>Set <b>GATE</b>, how much of each step the note sounds. Short is staccato, long is legato.</li>
      <li>Set <b>OCTAVES</b> (1–3) to let the pattern climb higher.</li>
    </ol>
    <table>
      <tr><th>MODE</th><th>ORDER</th></tr>
      <tr><td>ARP UP</td><td>Lowest to highest, then again.</td></tr>
      <tr><td>ARP DOWN</td><td>Highest to lowest.</td></tr>
      <tr><td>ARP UP-DN</td><td>Up, then back down, without repeating the top or bottom note.</td></tr>
      <tr><td>ARP RANDOM</td><td>Every step picks a random note. The <b>VARIATION</b> control (&lt; and &gt;) chooses which of 99 random patterns plays. One number always gives the same pattern, so a groove you like comes back every loop, in the MIDI you drop on the timeline and in the exported file. Click &lt; or &gt; until you like it.</td></tr>
      <tr><td>ARP ROLL UP / DOWN</td><td>A rolled chord (arpeggiando). On every step the notes start one after another, low to high or high to low, and all of them keep ringing until the gate ends. <b>ROLL</b> sets how much of the step the roll takes: small is a quick strum, large is a slow harp-like sweep. <b>OCTAVES</b> makes the roll reach across more octaves.</td></tr>
    </table>
  </div>
  <div style="flex:none;width:470px">
    {fig("arp.png", 470, crop=(150, 470, 700, 60))}
    <p class="muted mono" style="font-size:9.5px;margin:4px 0 10px;letter-spacing:.06em">ARP UP-DN · 1/16 · GATE 60% · 2 OCTAVES</p>
    <div class="note"><span class="tag">GOOD TO KNOW</span>
      <ul style="margin:0">
        <li>Every <b>slot starts its pattern again</b> from the beginning, so each chord change is clear.</li>
        <li>The arp uses the same dropdown as <b>Gate, Pump and Trigger</b>, so you can't run it together with Pump.</li>
        <li><b>One slot only:</b> set <b>APPLY TO: SLOT</b>, select a slot, and the strip edits that slot's own <b>Off, Gate or Arp</b> (right-click a value to hand it back). <b>One layer only:</b> switch <b>LINK SETTINGS</b> off (page 15) and each layer gets its own mode.</li>
        <li><b>GLITCH</b> and <b>STRUM</b> transitions are skipped while arpeggiating.</li>
        <li>Splitting a bar into quarters and using a fast rate gives a busy, shimmering line. Fewer notes in the chord give a simpler pattern.</li>
      </ul></div>
  </div>
</div>
<h3 style="margin-top:16px">TRY THESE</h3>
<div class="cols">
  <div class="panel"><p><b>SHIMMER.</b> <b>ARP UP</b>, RATE <b>1/16</b>, GATE about 60%, OCTAVES <b>2</b>. Use a CHORD sound with a short release.</p></div>
  <div class="panel"><p><b>FALLING LINE.</b> <b>ARP DOWN</b> at <b>1/8</b> on a lower OCTAVE, with a BASS or pluck sound. Raise the GATE for a smoother line.</p></div>
  <div class="panel"><p><b>ROLLING.</b> <b>ARP UP-DN</b> at <b>1/8.</b> (dotted) so the pattern drifts against the beat. Try it on a 4-note chord.</p></div>
</div>""", "弾"))

# ------------------------------------------------------------------ 12 rhythm and output
pages.append(page(12, "RHYTHM AND OUTPUT", "出力", f"""
<div class="cols">
  <div>
    <h3>SIDECHAIN MODES</h3>
    <table>
      <tr><th>MODE</th><th>WHAT IT DOES</th></tr>
      <tr><td>OFF</td><td>Each chord holds for its whole slot.</td></tr>
      <tr><td>GATE</td><td>Chops the chord into rhythmic stabs. RATE 1/4. to 1/32; GATE sets how long each stab sounds.</td></tr>
      <tr><td>PUMP</td><td>Ducks and swells the sound like a sidechain compressor, by sending MIDI <b>CC11</b> (expression) or <b>CC7</b> (volume). RATE, DEPTH and RELEASE. REDLINE SYNTH responds to both.</td></tr>
      <tr><td>TRIGGER</td><td>The chord plays only when notes arrive on the track: draw a kick pattern in a region, or play keys. A key up releases the chord.</td></tr>
      <tr><td>ARP</td><td>See page 11.</td></tr>
    </table>
    <p class="muted" style="margin-top:6px">Logic has no sidechain input for MIDI plug-ins, so PUMP and TRIGGER work on MIDI. For a pump on <em>another</em> instrument, use PUMP in NEO // REDLINE on that track.</p>
    <div style="margin-top:12px">{fig("main.png", 470, crop=(160, 470, 700, 60))}
    <p class="muted mono" style="font-size:9.5px;margin-top:4px;letter-spacing:.06em">THE SIDECHAIN + ARP STRIP, HERE ON PUMP · CC11 · 1/4 · DEPTH 80%</p></div>
  </div>
  <div>
    <h3>THE OUTPUT COLUMN</h3>
    <ul>
      <li><b>MIX</b> balances NEO's chords against notes coming into the track. In the middle you get both at full strength. Towards <b>DRY</b> the chords fade out; towards <b>WET</b> the incoming notes do. (It scales note velocity on each side.)</li>
      <li><b>LEVEL</b> is the output level. <b>VIA</b> decides how it reaches the sound: <b>VEL</b> scales velocity (the default, works with almost anything), <b>CC7</b> sends volume, <b>CC11</b> sends expression.</li>
      <li><b>Double-click</b> a fader to reset it.</li>
      <li><b>CHANNEL</b> is the MIDI channel for NEO // REDLINE's notes. <b>REDLINE SYNTH plays every channel</b>, so it makes no difference there.</li>
      <li>MIX and LEVEL also apply to <b>DROP MIDI</b> and <b>REC TAKE</b>.</li>
    </ul>
    <div style="display:flex;gap:16px;margin-top:6px;align-items:flex-start">
      {fig("main.png", 100, crop=(1160, 108, 100, 400))}
      <div class="muted mono" style="font-size:10px;letter-spacing:.06em;line-height:1.7;padding-top:6px">FROM THE TOP:<br>MIX FADER<br>LEVEL FADER<br>VIA BUTTON<br>MIDI CHANNEL</div>
    </div>
  </div>
</div>""", "出"))

# ------------------------------------------------------------------ 13 transitions
pages.append(page(13, "TRANSITIONS AND GLIDE", "遷移", f"""
<div class="cols">
  <div style="flex:none;width:395px">
    {fig("transition_popup.png", 395, crop=(135, 415, 390, 410), src_size=(1280, 900))}
    <p class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em">SLIDE (GLIDE) · AUTO · SMOOTH CURVE · 1/4 LONG</p>
    <div style="height:8px"></div>
    {fig("transition_popup_stacked.png", 395, crop=(135, 424, 390, 108))}
    <p class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em">THREE EFFECTS STACKED ON ONE CHANGE: THE × TAKES ONE OFF</p>
  </div>
  <div>
    <p><b>Double-click a diamond</b> on the timeline to set how the music changes <em>into</em> that slot. Click outside or press <span class="kbd">ESC</span> to close.</p>
    <p><b>They stack.</b> Click an effect to switch it on, and click more to put several on the same change (a glitch, a fade and a tape stop together, say). The bright one is the one whose settings you are editing; click another to edit that one. Each keeps <b>its own length, curve and settings</b>. The small <b>×</b> takes just that effect off, and <b>CUT</b> takes them all off. The diamond shows how many are on.</p>
    <table>
      <tr><td>CUT</td><td>A plain change. The default (no effects on).</td></tr>
      <tr><td>GLITCH</td><td>Stutters the old chord just before the change. <b>RATE</b> sets the step, <b>GATE</b> how much of each step sounds: lower it for more silence between the stutters.</td></tr>
      <tr><td>SLIDE</td><td>A glide of pitch into the next chord (below).</td></tr>
      <tr><td>FADE</td><td>Fades out and back in over MIDI CC11.</td></tr>
      <tr><td>STRUM</td><td>Rolls the new chord's notes in, up or down.</td></tr>
      <tr><td>TAPE STOP</td><td>Pitch and volume dive as if a tape slowed down.</td></tr>
    </table>
    <h3>THE GLIDE EDITOR</h3>
    <ul>
      <li>Drag the <b>left dot</b> sideways to set how <b>long</b> the glide takes.</li>
      <li>Drag the <b>right dot</b> up or down to set <b>how far</b> it goes.</li>
      <li><b>AUTO</b> glides to the next chord's root. Drag the right dot (or use AMOUNT) for a fixed number of semitones: it works even into the same chord or a rest, and the bend springs back at the change.</li>
      <li><b>CURVE</b>: SMOOTH (the default), LINEAR, SHARP (holds, then snaps), EARLY (moves first, settles), LATE (waits, then rushes), DIVE.</li>
      <li><b>TAPE STOP</b> and <b>FADE</b> use the same picture. FADE's right dot sets its depth.</li>
    </ul>
    <div class="note"><span class="tag">SET BEND RANGE</span>Glides use pitch bend, and a plug-in can't read your instrument's bend range. Set <b>BEND RANGE</b> (±2, ±12 or ±24) to match it. In REDLINE SYNTH, set <b>BEND</b> on the SYNTH page to the same number. Logic's own instruments default to ±2.</div>
  </div>
</div>""", "滑"))

# ------------------------------------------------------------------ 14 timeline
pages.append(page(14, "ON THE TIMELINE", "書き出し", f"""
<div class="cols">
  <div>
    <h3>DROP MIDI</h3>
    <ul>
      <li><b>Drag</b> the red <b>DROP MIDI</b> handle (bottom right of the timeline) onto a track. It becomes a normal MIDI region you can edit.</li>
      <li><b>Click</b> it instead and the NEO REDLINE <b>Helper</b> places the region on the selected track at the playhead, or after a region in the way. The Helper is a small app that drives Logic's own menus; allow it once in <b>System Settings → Privacy &amp; Security → Accessibility</b>, and leave the mouse and keyboard alone for the few seconds it takes.</li>
      <li>The region includes your chords (every layer that is on), key edits, slot settings, transitions and arpeggio. <b>EXPORT .MID</b> saves the same thing as a file.</li>
      <li>After a drop, the status box shows <span class="chip">ON TIMELINE</span>: the plug-in stays quiet while Logic plays, so the region isn't doubled. <b>Click it</b>, or edit anything, to wake the plug-in. Delete the old region first.</li>
    </ul>
    <h3>IN THE STANDALONE APP: IMPORT AND EXPORT</h3>
    <ul>
      <li>There is no Logic timeline to drop onto, so <b>DROP MIDI</b> is replaced by <b>IMPORT .MID</b> (the same on iPad). <b>EXPORT .MID</b> saves the sequence as a MIDI file to bring into any DAW.</li>
      <li><b>IMPORT .MID</b> reads a MIDI file as a chord sequence and <b>replaces</b> the current one. Notes played together become a chord (a plain chord is recognised by name; other notes are kept exactly as <b>custom</b> notes). An arpeggio or a run inside a bar becomes one chord. Up to <b>8 bars</b>, read as 4/4; drums (channel 10) are skipped. Transitions and settings are not part of a MIDI file, so they start fresh.</li>
    </ul>
    <h3>REC TAKE</h3>
    <p>Captures what the plug-in <b>actually plays</b>, including changes you make while it runs. This works without Logic's own recording setup.</p>
    <ol>
      <li>With Logic <b>stopped</b>, click <b>REC TAKE</b>. It reads <b>ARMED</b>.</li>
      <li>Start Logic (turn <b>Cycle</b> off). The button reads <b>RECORDING</b>. Change chords, sound settings or transitions as you like.</li>
      <li>Stop Logic. The button reads <b>TAKE READY</b>. Click it to <b>place the take</b> on the selected track, <b>save it as a MIDI file</b>, or arm a new take. <b>Standby</b> keeps the plug-in quiet once the region is placed.</li>
    </ol>
  </div>
  <div style="flex:none;width:380px">
    {fig("main.png", 380, [(889, 28)], crop=(790, 10, 480, 90))}
    <div style="height:6px"></div>
    {fig("main.png", 380, [(1122, 684)], crop=(790, 666, 470, 40), start=2)}
    <div style="margin-top:8px">{legend(["<b>REC TAKE</b> button and the status box beside it", "<b>SAVE · LOAD · EXPORT .MID · EXPORT .MP3 · DROP MIDI</b>"])}</div>
    <div style="height:8px"></div>
    {fig("filemode.png", 380, [(1243, 684)], crop=(790, 666, 470, 40), start=3)}
    <p class="muted mono" style="font-size:9.5px;margin-top:4px;letter-spacing:.06em">3 · IN THE STANDALONE APP, IMPORT .MID TAKES THE PLACE OF DROP MIDI</p>
    {note("ONE-CLICK PLACEMENT", "The Helper app is built by <code>build.command</code> from the source folder; it isn't part of the installer. Dragging DROP MIDI and saving a take as a file always work.")}
    {note("IN LOGIC", "If the plug-in window doesn't change when you select another track, turn on Logic's <b>Link</b> button in the plug-in window header (Control-click it and choose <b>Multi</b>).")}
  </div>
</div>""", "録"))

# ------------------------------------------------------------------ 15 layers and mp3
pages.append(page(15, "LAYERS AND MP3", "重ねる", layers_mp3_body(), "層"))

# ------------------------------------------------------------------ 16 saving, keys, troubleshooting
pages.append(page(16, "REFERENCE", "早見表", """
<div class="cols">
  <div>
    <h3>KEYS</h3>
    <table>
      <tr><td>⌘Z / ⇧⌘Z</td><td>Undo / redo, 10 steps (or the UNDO and REDO buttons)</td></tr>
      <tr><td>A TO G</td><td>Set the selected slot's root (SEQUENCER tab)</td></tr>
      <tr><td>SHIFT + A TO G</td><td>The sharp: C#, D# and so on</td></tr>
      <tr><td>SPACE</td><td>Start or stop the loop (Logic stopped, window focused)</td></tr>
      <tr><td>CTRL / SHIFT + SPACE</td><td>Restart the loop from the top</td></tr>
      <tr><td>SHIFT + CLICK a chord</td><td>Stack it onto the slot's chord</td></tr>
      <tr><td>RIGHT-CLICK a slot</td><td>Clear it</td></tr>
      <tr><td>CLICK 1 2 3 4</td><td>Edit that layer (its lamp switches it on or off)</td></tr>
      <tr><td>RIGHT-CLICK a SLOT value</td><td>Follow the sequence again</td></tr>
      <tr><td>DOUBLE-CLICK a knob or fader</td><td>Reset to the default</td></tr>
      <tr><td>DOUBLE-CLICK a diamond</td><td>Open the transition</td></tr>
      <tr><td>CLICK a key (SYNTH page)</td><td>Hear the sound (PLAY). In EDIT NOTES it adds or removes a note instead</td></tr>
      <tr><td>ESC</td><td>Close a popup</td></tr>
    </table>
    <h3>SAVING</h3>
    <ul>
      <li><b>SAVE</b> writes a <code>.nrseq</code> sequence (default folder <code>~/Music/NEO REDLINE/Sequences</code>). <b>LOAD</b> opens one, or a built-in demo.</li>
      <li>In REDLINE SYNTH a saved sequence also carries the sound it was saved with. Loading a sequence file made without a sound leaves your current sound alone.</li>
      <li><b>EXPORT .MID</b> writes the sequence as a MIDI file; in the standalone app <b>IMPORT .MID</b> reads one back in. <b>EXPORT .MP3</b> writes the sound itself (page 15).</li>
      <li>Everything is also stored in the Logic project.</li>
    </ul>
  </div>
  <div>
    <h3>IF SOMETHING'S WRONG</h3>
    <table>
      <tr><td>NO SOUND</td><td>With NEO // REDLINE, the instrument after it must make sound (an unactivated plug-in is silent). Check Logic's output device in <b>Settings → Audio</b>. With REDLINE SYNTH, check VOLUME on the SYNTH page and the track's fader.</td></tr>
      <tr><td>PLUG-IN MISSING</td><td>Quit Logic with ⌘Q and reopen it. Then <b>Plug-in Manager → Reset &amp; Rescan Selection</b>.</td></tr>
      <tr><td>SLIDES SOUND WRONG</td><td>The bend ranges don't match. Set BEND RANGE (and BEND on the SYNTH page) to your instrument's range.</td></tr>
      <tr><td>DOUBLED NOTES</td><td>A dropped region plus the live plug-in. Check for <b>ON TIMELINE</b>, or delete the old region.</td></tr>
      <tr><td>A NOTE CUTS OUT</td><td>Two layers play the same note and COMBINE NOTES is off, so one layer letting go ends both. Turn COMBINE NOTES on, or give the layers different octaves.</td></tr>
      <tr><td>CLICK DROP MIDI DOES NOTHING</td><td>The Helper needs permission under <b>Accessibility</b>, or isn't installed. Drag the handle instead.</td></tr>
      <tr><td>SPACE DOES NOTHING</td><td>Click inside the plug-in window first, or use the SEQUENCE button. While Logic plays, Space belongs to Logic.</td></tr>
    </table>
    <div class="note"><span class="tag">FISHER DYNAMICS</span>NEO // REDLINE and REDLINE SYNTH. Free and open source (AGPL-3.0): github.com/MattMyles/NeoRedline</div>
  </div>
</div>""", "助"))

assert len(pages) == TOTAL, len(pages)
build(pages, "REDLINE SYNTH Instructions", "tutorial.html", OUT_PDF, "--html-only" in sys.argv)
