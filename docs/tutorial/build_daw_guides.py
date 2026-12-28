#!/usr/bin/env python3
"""Builds the DAW guides (PDF) that ship with the Mac installer, and the Windows and Linux zips:

    docs/guides/NEO REDLINE - Ableton Live.pdf
    docs/guides/NEO REDLINE - FL Studio.pdf
    docs/guides/NEO REDLINE - Cubase.pdf
    docs/guides/NEO REDLINE - Pro Tools.pdf
    docs/guides/NEO REDLINE - Any VST3 Host.pdf

What each guide says about a DAW comes from that DAW's own documentation (and, where noted, from vendor and
community answers). Nobody has run NEO // REDLINE inside these DAWs yet, and the guides say so.
Usage: python3 docs/tutorial/build_daw_guides.py
"""
import os, sys
from common import *
import common

GUIDES = os.path.join(HERE, "..", "guides")
TOTAL = 7
CAP = 'class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em"'

PATHS = """
<table>
  <tr><th>SYSTEM</th><th>FORMAT</th><th>WHERE THE FILES GO</th></tr>
  <tr><td>WINDOWS</td><td>VST3</td><td><code>C:\\Program Files\\Common Files\\VST3</code></td></tr>
  <tr><td>MACOS</td><td>VST3</td><td><code>/Library/Audio/Plug-Ins/VST3</code></td></tr>
  <tr><td>MACOS</td><td>Audio Unit</td><td><code>/Library/Audio/Plug-Ins/Components</code></td></tr>
  <tr><td>LINUX</td><td>VST3</td><td><code>~/.vst3</code> (or <code>/usr/lib/vst3</code> for all users)</td></tr>
</table>"""

INSTALL_COMMON = """
<h3>THE TWO PLUGINS</h3>
<table>
  <tr><td>REDLINE SYNTH</td><td><span class="chip">INSTRUMENT</span> A synthesizer with the chord sequencer built in. It makes its own sound and answers MIDI notes. In every DAW this is the one to use.</td></tr>
  <tr><td>NEO // REDLINE</td><td><span class="chip">MIDI EFFECT</span> The same sequencer with no sound of its own: it sends chords to an instrument. How well it works depends on the DAW (see page 2). Its VST3 is registered to hosts as an <b>instrument</b> with a silent output (the VST3 format has no MIDI-effect type, and Ableton Live and Cubase only take MIDI from an instrument); its Audio Unit is a MIDI effect.</td></tr>
</table>
<h3>MAC, WINDOWS AND LINUX</h3>
<ul>
  <li><b>Mac:</b> the full-suite installer (<b>NEO-REDLINE-macOS-FullSuite-LogicPro-Installer.pkg</b>) puts the Audio Units, the standalone app and these guides in place (the guides in <code>/Applications/Fisher Dynamics/DAW Guides</code>). The <b>VST3</b> versions are a separate download: unzip <b>NEO-REDLINE-macOS-VST3.zip</b> and <b>REDLINE-SYNTH-macOS-VST3.zip</b> into the VST3 folder below.</li>
  <li><b>Windows and Linux:</b> there is no installer yet. Unzip, then copy the two <code>.vst3</code> folders into the folder below. <code>INSTALL.txt</code> in the zip says the same.</li>
</ul>"""


def page(n, en, ja, inner, ghost, name):
    return common.page(n, TOTAL, en, ja, inner, ghost, label=f"{name.upper()} GUIDE")


def cover(name, ja, blurb):
    return f"""
<section class="page cover">
  <div class="grid"></div><div class="ghost jp" style="font-size:520px;right:-40px;bottom:-140px">和音</div>
  <div class="topstripe hazard" style="height:26px"></div><div class="rule" style="top:26px;height:4px"></div>
  <img class="icon" src="img/icon.png">
  <div class="big">
    <div class="wordmark"><span class="w">NEO</span><span class="sl a"></span><span class="sl b"></span><span class="w">REDLINE</span></div>
    <div class="underline"></div>
    <div class="tagline"><span class="syn">{esc(name.upper())}</span></div>
    <div class="jpt jp">{ja}</div>
    <div class="sub">{blurb}</div>
  </div>
  <div class="meta mono">FISHER DYNAMICS &nbsp;//&nbsp; VERSION 1.4.0 &nbsp;//&nbsp; DECEMBER 2026</div>
  <div class="bottomrule"></div><div class="bottomstripe hazard"></div>
</section>"""


def status_rows(rows):
    out = ['<table><tr><th style="width:190px">WHAT</th><th style="width:150px">IN THIS DAW</th><th>DETAILS</th></tr>']
    for what, st, kind, detail in rows:
        colour = {"yes": "#d9506a", "no": "#77736d", "maybe": "#e87a8e"}[kind]
        out.append(f'<tr><td>{what}</td><td><span class="chip" style="background:{colour}">{st}</span></td><td>{detail}</td></tr>')
    out.append("</table>")
    return "".join(out)


def basics(name, extra_note=""):
    pins = [(735, 27), (136, 127), (300, 127), (160, 547), (200, 685), (1122, 684)]
    leg = [
        "<b>SYNTH tab</b>: choose one of 36 sounds with <b>◀ ▶</b>, and shape it with the knobs.",
        "<b>ROOT</b>: pick the note a chord is built on. Or type <b>A</b> to <b>G</b> (<b>SHIFT</b> for a sharp) if your DAW lets the plugin have those keys.",
        "<b>CHORD</b>: pick the chord (52 types). <b>SHIFT</b>+click stacks chords.",
        "<b>KEYBOARD</b>: on the SYNTH tab, click and hold a key to hear the sound (<b>PLAY</b>). On the SEQUENCER tab it edits the chord's notes (<b>EDIT NOTES</b>).",
        "<b>SEQUENCE timeline</b>: each box is a chord, up to 8 bars. Click a box, then pick a root and a chord.",
        "<b>EXPORT .MID</b> saves the sequence as a MIDI file. <b>EXPORT .MP3</b> (next to it) saves it as sound. <b>UNDO</b> and <b>REDO</b> at the top cover your last 10 changes.",
    ]
    return f"""
<div class="cols">
  <div style="flex:none;width:560px">
    {fig("main.png", 560, pins)}
    <p {CAP}>THE WINDOW OF REDLINE SYNTH (SEQUENCER TAB)</p>
    {legend(leg)}
  </div>
  <div>
    <h3>A FIRST CHORD PROGRESSION</h3>
    <ol>
      <li>Click the <b>SYNTH</b> tab and choose a sound with <b>◀ ▶</b> (try <b>NEON HORIZON</b>). Hold a key to hear it.</li>
      <li>Click <b>SEQUENCER</b>. Click the first box of the timeline, then the root <b>A</b>, then <b>min</b>. You hear A minor.</li>
      <li>Do the same in boxes 2, 3 and 4: <b>F maj</b>, <b>C maj</b>, <b>G maj</b>.</li>
      <li>Press <b>Play in {esc(name)}</b>. The chords loop in time with the project's tempo.</li>
    </ol>
    <div class="note"><span class="tag">HOW IT PLAYS</span>The sequence follows the {esc(name)} transport: tempo, playhead and loop. When the DAW is stopped, <b>SEQUENCE</b> (or <span class="kbd">SPACE</span> when the window has focus) plays a preview at the project tempo. Many DAWs keep the space bar for themselves: use the button.</div>
    <h3>MORE TO TRY</h3>
    <ul>
      <li><b>ARPEGGIO:</b> the dropdown under the chord grid (<b>SIDECHAIN + ARP</b>) has ARP UP, DOWN, UP-DN and RANDOM (its VARIATION arrows &lt; and &gt; pick another random pattern), and ROLL UP and ROLL DOWN (rolled chords: the notes start one after another and ring together).</li>
      <li><b>GLIDE:</b> double-click a diamond between two boxes for SLIDE, GLITCH, FADE, STRUM and TAPE STOP.</li>
      <li><b>SPLIT A BAR:</b> the <b>1 · 1/2 · 1/4</b> buttons above a bar put two or four chords in it.</li>
      <li><b>LAYERS:</b> the buttons <b>1 2 3 4</b> above the timeline are four layers that play together (a bass line under the chords, say). The lamp beside each number switches a layer on or off.</li>
      <li><b>EXPORT .MP3:</b> saves the whole sequence, every layer, as a 320 kbps MP3 with the current sound, no DAW needed.</li>
      <li><b>SAVE / LOAD</b> keep a sequence as a file. The project also stores it.</li>
    </ul>
    {extra_note}
  </div>
</div>"""


def trouble(items, extra=""):
    rows = "".join(f"<tr><td>{a}</td><td>{b}</td></tr>" for a, b in items)
    return f"""
<div class="cols">
  <div><h3>IF SOMETHING'S WRONG</h3><table>{rows}</table></div>
  <div>{extra}</div>
</div>"""


COMMON_TROUBLE = [
    ("WINDOW TOO BIG", "The plugin window is <b>1280 × 900</b> pixels and can't be resized. On a small screen part of it can fall off the edge. Use a bigger display or lower the display's scaling."),
    ("SPACE DOES NOTHING", "The DAW keeps the space bar. Click inside the plugin, or use the <b>SEQUENCE</b> button."),
    ("SAVED, BUT ON THE NEXT OPEN IT'S GONE", "Chords and sound are stored inside the project. If a project was opened without the plugin installed, they can't load."),
]

NOT_TESTED = """
<div class="note"><span class="tag">WHAT WE HAVEN'T TESTED</span>This guide was written from {daw}'s own documentation{extra}. Nobody on our side has run NEO // REDLINE or REDLINE SYNTH inside {daw} yet, and the Windows and Linux builds have only passed automated builds. If a step doesn't match what you see, the menu names may have changed in your version. Tell us and we'll fix the guide.</div>"""

MIDI_FILE_HELP = """
<h3>WHAT IS IN THE MIDI FILE</h3>
<ul>
  <li>The notes of your chords, with the key edits, slot settings, glides and the arpeggio you made.</li>
  <li><b>No sound</b> (it's just notes) and <b>no tempo</b>: the project's tempo is used.</li>
  <li>MIX and LEVEL settings are applied to the velocities.</li>
</ul>"""

DROP_NOTE = """
<div class="note"><span class="tag">THE RED DROP MIDI HANDLE</span>It's made for Logic Pro. In other DAWs, <b>clicking</b> it opens the EXPORT .MID window. You can also try <b>dragging</b> it onto a track; we haven't tested that in this DAW. After a drag, the status box shows <span class="chip">ON TIMELINE</span> and the plugin goes quiet so the region isn't doubled: click that lamp to wake it again.</div>"""

REC_TAKE = """
<h3>RECORDING WHAT IT PLAYS</h3>
<ol>
  <li>With the DAW <b>stopped</b>, click <b>REC TAKE</b>. It reads <b>ARMED</b>.</li>
  <li>Press Play in the DAW. Change chords or settings as you like; it records what the plugin plays.</li>
  <li>Stop the DAW. Click <b>TAKE READY</b> and choose <b>Save take as MIDI file…</b>, then import that file as above.</li>
</ol>
<p class="muted">(The first menu entry, "Place take on selected Logic track", only appears in Logic Pro.)</p>"""


# ====================================================================== ABLETON LIVE
def ableton():
    n = "Ableton Live"
    p = [cover(n, "Ableton Live での使い方ガイド", "How to use REDLINE SYNTH, and the MIDI files from the sequencer, in Ableton Live on Windows and macOS.")]
    p.append(page(2, "WHAT WORKS IN LIVE", "対応状況", f"""
{status_rows([
 ("REDLINE SYNTH<br><span class='muted'>instrument</span>", "YES", "yes", "Live hosts VST3 and Audio Unit instruments. They go on a <b>MIDI track</b>, receive its notes and make sound (Live manual, chapter 25: Using Plug-Ins)."),
 ("NEO // REDLINE<br><span class='muted'>MIDI effect</span>", "TRY IT (UNTESTED)", "maybe", "Live's MIDI Effects category holds Live's own devices, so a third-party plug-in can't sit there. Live can take MIDI from an instrument plug-in on another track, though, and from version 1.3.0 NEO // REDLINE's VST3 is an instrument with a silent output (earlier versions were refused: <i>This VST3 plug-in could not be opened</i>). Steps are on page 3. We haven't tried this in Live yet. REDLINE SYNTH has the same sequencer built in."),
 ("MIDI files<br><span class='muted'>export / import</span>", "YES", "yes", "Save the sequence with <b>EXPORT .MID</b> and drag the file from Explorer or Finder onto a MIDI track (Live manual: MIDI Files). The chords become a clip you can play with any Live instrument."),
])}
<div class="cols" style="margin-top:14px">
  <div class="panel"><p><b>THE SHORT VERSION.</b> Put <b>REDLINE SYNTH</b> on a MIDI track, press Play. Want other instruments to play the chords? <b>EXPORT .MID</b> and drag it in.</p></div>
  <div class="panel dim"><p><b>REQUIREMENTS.</b> Live 11.2 or later for Audio Units v3; VST3 works in Live 11 and 12. Windows 64-bit or macOS (Intel or Apple Silicon).</p></div>
</div>
{NOT_TESTED.format(daw="Ableton Live", extra=" (version 12 manual)")}""", "知", n))
    p.append(page(3, "INSTALL AND FIND THE PLUGINS", "導入", f"""
<div class="cols">
  <div>
    {PATHS}
    {INSTALL_COMMON}
  </div>
  <div>
    <h3>MAKE LIVE FIND THEM</h3>
    <ol>
      <li>Open <b>Settings</b> (Options menu on Windows, Live menu on Mac; <span class="kbd">Ctrl</span>+<span class="kbd">,</span> or <span class="kbd">⌘</span>+<span class="kbd">,</span>) and open the <b>Plug-Ins</b> page.</li>
      <li>Under <b>Plug-In Sources</b>, turn on <b>Use VST3 Plug-In System Folders</b>. On a Mac you can instead (or also) turn on <b>Use Audio Units v2</b>.</li>
      <li>Click <b>Rescan</b>. Live also scans each time it opens. Hold <b>Alt</b> (Windows) or <b>Option</b> (Mac) while clicking Rescan to reset its plug-in database if something looks stale.</li>
      <li>In the browser's left column, click <b>Plug-Ins</b>. <b>REDLINE SYNTH</b> appears with a <b>keyboard</b> in its icon, which marks an instrument.</li>
    </ol>
    <div class="note"><span class="tag">MAC: TWO COPIES?</span>On a Mac, REDLINE SYNTH can show up twice, as an Audio Unit and as a VST3. Use either one, but not both in the same project.</div>
    <div class="note"><span class="tag">NEO // REDLINE IN LIVE (UNTESTED)</span>From 1.3.0 NEO // REDLINE's VST3 is an instrument with a silent output, so it appears among the instruments. To hear its chords: put it on a MIDI track; put the instrument you want on a second MIDI track; on the second track set <b>MIDI From</b> to the first track and, in the box below it, choose <b>NEO // REDLINE</b>; press Play. We haven't tried this in Live. If you see <i>This VST3 plug-in could not be opened</i>, you have 1.2.0 or older: delete the old <code>NEO REDLINE.vst3</code> and install the new one.</div>
  </div>
</div>""", "導", n))
    p.append(page(4, "THE BASICS", "基本", basics(n), "基", n))
    p.append(page(5, "SET UP IN LIVE", "設定", """
<div class="cols">
  <div>
    <h3>STEP BY STEP</h3>
    <ol>
      <li>Choose <b>Create → Insert MIDI Track</b>.</li>
      <li>Drag <b>REDLINE SYNTH</b> from <b>Plug-Ins</b> in the browser onto the track. (Or select it in the browser and press <span class="kbd">Enter</span>.)</li>
      <li>Click the <b>Show/Hide Plug-In Window</b> toggle in the device's title bar. The plugin's own window opens.</li>
      <li>Choose a sound and build four chords (page 4).</li>
      <li>Press Play in Live. Chords play on the track and follow Live's tempo.</li>
    </ol>
    <div class="note"><span class="tag">THE TRACK CAN STAY EMPTY</span>You don't have to record anything. The plugin makes the chords itself from Live's transport. To keep them as notes, use the MIDI file (next page).</div>
    <h3>MORE THAN ONE SOUND</h3>
    <p>Add another MIDI track with another REDLINE SYNTH, for example a bass sound on a lower octave with the same chords. Each copy has its own sequence.</p>
  </div>
  <div>
    <h3>LIVE-SPECIFIC TIPS</h3>
    <ul>
      <li>Live's <b>Auto-Hide Plug-In Windows</b> option (Settings → Plug-Ins) shows the plugin window only for the selected track.</li>
      <li>The plugin's controls can be <b>automated</b> and mapped like any plug-in's: use <b>Configure</b> in the device (Live manual, 25.2.2). The sound knobs are exposed as parameters.</li>
      <li>You can save the plugin's state as a Live preset with the <b>Save Preset</b> button in the title bar.</li>
      <li>Live keeps <span class="kbd">SPACE</span> for its own transport. Use the plugin's <b>SEQUENCE</b> button for a preview while Live is stopped.</li>
    </ul>
    <div class="note"><span class="tag">TEMPO FOLLOWING</span>The sequence takes its tempo and position from Live. If you change Live's tempo or loop, the chords follow.</div>
  </div>
</div>""", "設", n))
    p.append(page(6, "CHORDS AS MIDI CLIPS", "書出", f"""
<div class="cols">
  <div>
    <h3>SEND THE CHORDS TO ANY INSTRUMENT</h3>
    <ol>
      <li>In the plugin window click <b>EXPORT .MID</b> (bottom right, above the timeline) and save the file.</li>
      <li>In Live, drag the <code>.mid</code> file from Explorer or Finder onto a <b>MIDI track</b> that has an instrument. Live creates a MIDI clip from it, and the file isn't used again afterwards.</li>
      <li>Play the clip. You can now edit the notes in Live's MIDI editor, or use Live's own MIDI effects (Arpeggiator, Chord and others) on the track.</li>
    </ol>
    {MIDI_FILE_HELP}
    {DROP_NOTE}
  </div>
  <div>
    {REC_TAKE}
    <h3>DRAG IT IN, EDIT IT, SEND IT BACK</h3>
    <p>To change what you exported, edit the clip in Live, and if you want to keep working on it in the sequencer, the standalone app can <b>IMPORT .MID</b>. (The standalone app is for Mac only; it is in the <b>Fisher Dynamics</b> folder in Applications.)</p>
  </div>
</div>""", "書", n))
    p.append(page(7, "TROUBLESHOOTING", "困った時", trouble([
        ("NOT IN THE BROWSER", "Settings → Plug-Ins: turn on the VST3 (and, on Mac, Audio Units) source and click <b>Rescan</b>. Check the files are in the folder on page 3."),
        ("NO SOUND", "The plugin must be on a <b>MIDI track</b>. Check the track isn't muted, the track's output goes to Main, and REDLINE SYNTH's <b>VOLUME</b> (SYNTH tab) is up. Press Play in Live."),
        ("CHORDS DON'T FOLLOW THE TRANSPORT", "Make sure Live is actually playing (not just previewing). The status box in the plugin says <b>PLAY</b> when it follows Live."),
        ("NEO // REDLINE 'COULD NOT BE OPENED'", "That is version 1.2.0 or older. Delete the old NEO REDLINE.vst3, install 1.3.0 or newer and rescan (hold Alt while clicking Rescan). If it still fails, use REDLINE SYNTH or export the MIDI."),
        ("NEO // REDLINE OPENS BUT NOTHING PLAYS", "Check the second track's MIDI From (page 3). If you can't get the routing working, use REDLINE SYNTH or export the MIDI."),
    ] + COMMON_TROUBLE, NOT_TESTED.format(daw="Ableton Live", extra=" (version 12 manual)") + """
<div class="note"><span class="tag">SOURCES</span>Ableton Reference Manual, version 12: "Using Plug-Ins" and "MIDI Files". Whether Live accepts third-party MIDI effects comes from Ableton's own forum and plug-in makers' guides, not from the manual.</div>"""), "助", n))
    return n, p


# ====================================================================== FL STUDIO
def flstudio():
    n = "FL Studio"
    p = [cover(n, "FL Studio での使い方ガイド", "How to use REDLINE SYNTH, NEO // REDLINE and MIDI files from the sequencer in FL Studio 2026 on Windows and macOS.")]
    p.append(page(2, "WHAT WORKS IN FL STUDIO", "対応状況", f"""
{status_rows([
 ("REDLINE SYNTH<br><span class='muted'>instrument</span>", "YES", "yes", "FL Studio hosts VST3 instruments (and Audio Units on Mac) as channels in the Channel Rack."),
 ("NEO // REDLINE<br><span class='muted'>MIDI effect</span>", "VIA PORTS", "maybe", "FL Studio has no MIDI-effect slot, but its plugin wrapper can send a plug-in's MIDI to a port, and another plug-in can listen on that port. That is how other MIDI-generating plug-ins are used there (FL Studio manual: MIDI Out; Image-Line forum). Steps are on page 5."),
 ("MIDI files<br><span class='muted'>export / import</span>", "YES", "yes", "Save with <b>EXPORT .MID</b> and import it into the Piano roll or Playlist (File → Import → MIDI file, or drag the file in)."),
])}
<div class="cols" style="margin-top:14px">
  <div class="panel"><p><b>THE SHORT VERSION.</b> Add <b>REDLINE SYNTH</b> as a channel and press Play. To use the chords on your own instruments, <b>EXPORT .MID</b> and import it, or route NEO // REDLINE's MIDI out with ports.</p></div>
  <div class="panel dim"><p><b>REQUIREMENTS.</b> FL Studio 2026 (the current version is 2026.2.1) on Windows or macOS. FL Studio doesn't run on Linux.</p></div>
</div>
{NOT_TESTED.format(daw="FL Studio", extra=" and Image-Line's published forum answers")}""", "知", n))
    p.append(page(3, "INSTALL AND FIND THE PLUGINS", "導入", f"""
<div class="cols">
  <div>
    {PATHS}
    {INSTALL_COMMON}
  </div>
  <div>
    <h3>MAKE FL STUDIO FIND THEM</h3>
    <ol>
      <li>Open <b>Options → Manage plugins</b> (it is also under File settings).</li>
      <li>Check the list of plugin search paths includes the VST3 folder on page 3. The standard folder is normally scanned already.</li>
      <li>Turn on <b>Verify plugins</b>. This lets FL Studio work out which plugin is an instrument (a Generator) and which is an effect.</li>
      <li>Click <b>Find installed plugins</b> (also labelled <b>Start scan</b>) and wait for it to finish.</li>
      <li><b>REDLINE SYNTH</b> now appears under <b>Add → More plugins</b> (Generators), and NEO // REDLINE in the effects list.</li>
    </ol>
    <div class="note"><span class="tag">UPDATING LATER?</span>After installing a newer version, tick <b>Rescan previously verified plugins</b> as well, then scan again.</div>
    <div class="note"><span class="tag">MAC: TWO COPIES?</span>On a Mac, FL Studio can load REDLINE SYNTH as a VST3 or as an Audio Unit. Use one of them per project.</div>
  </div>
</div>""", "導", n))
    p.append(page(4, "THE BASICS", "基本", basics(n), "基", n))
    p.append(page(5, "SET UP IN FL STUDIO", "設定", """
<div class="cols">
  <div>
    <h3>A · REDLINE SYNTH AS AN INSTRUMENT</h3>
    <ol>
      <li>In the Channel Rack click <b>+</b> (Add one) and choose <b>More plugins</b>, then <b>REDLINE SYNTH</b>. A new channel appears and its window opens.</li>
      <li>Choose a sound and build your chords (page 4).</li>
      <li>Press <b>Play</b> in FL Studio. The sequence follows FL Studio's transport and tempo. The channel's Piano roll can stay empty.</li>
    </ol>
    <div class="note"><span class="tag">NOT SURE IT FOLLOWS?</span>Watch the status box in the plugin window. It says <b>PLAY</b> when it is following FL Studio. If it doesn't, press the plugin's <b>SEQUENCE</b> button to hear the preview, and see page 7.</div>
  </div>
  <div>
    <h3>B · NEO // REDLINE SENDING MIDI TO ANOTHER INSTRUMENT</h3>
    <p class="muted">This uses FL Studio's plugin wrapper ports, as described in the FL Studio manual and Image-Line's forum for other MIDI-generating plug-ins. We haven't tried it with NEO // REDLINE.</p>
    <ol>
      <li>Add <b>NEO // REDLINE</b> as a channel in the Channel Rack (from 1.3.0 its VST3 is registered as an instrument; older versions as an effect, in a Mixer slot).</li>
      <li>Click the plugin wrapper's <b>gear</b> icon, then the <b>Settings</b> tab. Set the <b>MIDI Output port</b> to a number, for example <b>1</b>. Any number works.</li>
      <li>Add your instrument (any VST) as a channel. In <i>its</i> wrapper settings set the <b>Input port</b> to the same number.</li>
      <li>Press Play. The chords NEO // REDLINE makes should play through your instrument.</li>
    </ol>
    <div class="note"><span class="tag">IF IT WON'T</span>Use REDLINE SYNTH instead, or export the MIDI (next page) and play it with your instrument. That always works.</div>
  </div>
</div>""", "設", n))
    p.append(page(6, "CHORDS AS MIDI", "書出", f"""
<div class="cols">
  <div>
    <h3>BRING THE CHORDS INTO A PIANO ROLL</h3>
    <ol>
      <li>In the plugin window click <b>EXPORT .MID</b> and save the file.</li>
      <li>In FL Studio choose <b>File → Import → MIDI file…</b>, or drag the <code>.mid</code> file from Explorer or Finder into FL Studio.</li>
      <li>Follow the import window's options. The notes land in the Piano roll of a channel, where you can play them with any instrument and edit them.</li>
    </ol>
    {MIDI_FILE_HELP}
    {DROP_NOTE}
  </div>
  <div>
    {REC_TAKE}
    <h3>BROWSER PREVIEW</h3>
    <p>FL Studio 2026.2 can preview MIDI files in its Browser, so you can listen to an exported file before importing it.</p>
  </div>
</div>""", "書", n))
    p.append(page(7, "TROUBLESHOOTING", "困った時", trouble([
        ("PLUGIN NOT LISTED", "Options → Manage plugins → <b>Find installed plugins</b> with <b>Verify plugins</b> on. Check the files are in the folder on page 3."),
        ("IT'S IN THE WRONG LIST", "Without <b>Verify plugins</b>, FL Studio can't tell instruments from effects. Scan again with it on."),
        ("NO SOUND", "Press Play. Check the channel is routed to a Mixer track, the Mixer track is not muted, and REDLINE SYNTH's <b>VOLUME</b> is up."),
        ("CHORDS DON'T START WITH PLAY", "FL Studio plays the pattern or the Playlist. Try Pattern mode with a pattern playing, or use the plugin's SEQUENCE button."),
        ("PORT ROUTING SILENT", "Both port numbers must match, and the receiving instrument must be a channel (not an effect). Use REDLINE SYNTH or the MIDI file instead."),
    ] + COMMON_TROUBLE, NOT_TESTED.format(daw="FL Studio", extra="") + """
<div class="note"><span class="tag">SOURCES</span>FL Studio online manual (MIDI Out, Installing Plugins) and Image-Line's release notes for FL Studio 2026.2.1. The port steps for an effect plug-in come from Image-Line forum answers.</div>"""), "助", n))
    return n, p


# ====================================================================== CUBASE
def cubase():
    n = "Cubase"
    p = [cover(n, "Cubase での使い方ガイド", "How to use REDLINE SYNTH, and the MIDI files from the sequencer, in Steinberg Cubase on Windows and macOS.")]
    p.append(page(2, "WHAT WORKS IN CUBASE", "対応状況", f"""
{status_rows([
 ("REDLINE SYNTH<br><span class='muted'>instrument</span>", "YES", "yes", "Cubase hosts VST3 instruments on <b>Instrument tracks</b>. On a Mac Cubase uses VST3 only, not Audio Units, so the VST3 must be installed."),
 ("NEO // REDLINE<br><span class='muted'>MIDI effect</span>", "TRY IT (UNTESTED)", "maybe", "Cubase's MIDI inserts are for Steinberg's own MIDI modifiers, not third-party VST3 plug-ins. A third-party plug-in can send MIDI to another track only if it is an <b>instrument</b> with a MIDI output (Steinberg forum). From version 1.3.0 NEO // REDLINE's VST3 is exactly that. How you route an instrument's MIDI output to another track depends on your Cubase version, and we haven't tried it. REDLINE SYNTH and the MIDI file always work."),
 ("MIDI files<br><span class='muted'>export / import</span>", "YES", "yes", "Save with <b>EXPORT .MID</b> and import it (File → Import → MIDI File, or drag the file onto a track)."),
])}
<div class="cols" style="margin-top:14px">
  <div class="panel"><p><b>THE SHORT VERSION.</b> Add <b>REDLINE SYNTH</b> on an Instrument track and press Play. To play the chords on other instruments, <b>EXPORT .MID</b> and import it.</p></div>
  <div class="panel dim"><p><b>REQUIREMENTS.</b> A Cubase version with VST3 support (all current ones) on 64-bit Windows or macOS. Cubase doesn't run on Linux.</p></div>
</div>
{NOT_TESTED.format(daw="Cubase", extra=" and Steinberg's forum")}""", "知", n))
    p.append(page(3, "INSTALL AND FIND THE PLUGINS", "導入", f"""
<div class="cols">
  <div>
    {PATHS}
    {INSTALL_COMMON}
  </div>
  <div>
    <h3>MAKE CUBASE FIND THEM</h3>
    <ol>
      <li>Install the plugins (left), then <b>quit and restart Cubase</b>. It reads the VST3 folders when it starts.</li>
      <li>To check, open <b>Studio → VST Plug-in Manager</b>. <b>REDLINE SYNTH</b> should be in the list.</li>
      <li>If it's missing, confirm the <code>.vst3</code> is in the folder for your system and that you are using the 64-bit Cubase.</li>
    </ol>
    <div class="note"><span class="tag">MAC: INSTALL THE VST3</span>Unzip the two VST3 zips (<b>NEO-REDLINE-macOS-VST3.zip</b>, <b>REDLINE-SYNTH-macOS-VST3.zip</b>) into <code>/Library/Audio/Plug-Ins/VST3</code>. Cubase ignores the Audio Units, so a copy of just the Audio Unit won't appear.</div>
    <div class="note"><span class="tag">WHAT YOU'LL SEE</span>From 1.3.0 NEO // REDLINE is registered as an instrument, so Cubase lists it with the instruments. We haven't tried routing its MIDI to another track. If you can't get that working, use REDLINE SYNTH. (Version 1.2.0 and older were registered as an effect, which Cubase can't use for this.)</div>
  </div>
</div>""", "導", n))
    p.append(page(4, "THE BASICS", "基本", basics(n), "基", n))
    p.append(page(5, "SET UP IN CUBASE", "設定", """
<div class="cols">
  <div>
    <h3>STEP BY STEP</h3>
    <ol>
      <li>Choose <b>Project → Add Track → Instrument…</b>.</li>
      <li>In the dialog, pick <b>REDLINE SYNTH</b> as the instrument and click <b>Add Track</b>.</li>
      <li>In the Inspector, click <b>Edit Instrument</b> to open the plugin's window.</li>
      <li>Choose a sound and build four chords (page 4).</li>
      <li>Press Play in Cubase. The sequence follows Cubase's tempo and transport.</li>
    </ol>
    <div class="note"><span class="tag">THE TRACK CAN STAY EMPTY</span>You don't need to record notes. The plugin makes the chords from the transport. To keep them as notes, use the MIDI file.</div>
  </div>
  <div>
    <h3>CUBASE-SPECIFIC TIPS</h3>
    <ul>
      <li>Cubase keeps <span class="kbd">SPACE</span> for the transport. Use the plugin's <b>SEQUENCE</b> button for a preview.</li>
      <li>The sound knobs are plugin parameters. You can automate them in Cubase.</li>
      <li>Several sounds: add more Instrument tracks, each with its own REDLINE SYNTH.</li>
    </ul>
    <h3>WHY NOT AS A MIDI INSERT?</h3>
    <p>Cubase's MIDI insert slots use Steinberg's own MIDI plug-in format, which third-party VST3 plug-ins don't use. A VST3 instrument that outputs MIDI can feed another track's MIDI input, but NEO // REDLINE isn't registered as an instrument. If you want other instruments to play the chords, export the MIDI.</p>
  </div>
</div>""", "設", n))
    p.append(page(6, "CHORDS AS MIDI PARTS", "書出", f"""
<div class="cols">
  <div>
    <h3>SEND THE CHORDS TO ANY INSTRUMENT</h3>
    <ol>
      <li>In the plugin window click <b>EXPORT .MID</b> and save the file.</li>
      <li>In Cubase choose <b>File → Import → MIDI File…</b>, or drag the <code>.mid</code> file from Explorer or Finder onto an Instrument or MIDI track.</li>
      <li>Answer the import prompts. The file has no tempo in it, so leave tempo import off. The notes appear as a part you can edit in the Key Editor and play with any instrument.</li>
    </ol>
    {MIDI_FILE_HELP}
    {DROP_NOTE}
  </div>
  <div>
    {REC_TAKE}
  </div>
</div>""", "書", n))
    p.append(page(7, "TROUBLESHOOTING", "困った時", trouble([
        ("NOT LISTED", "Restart Cubase. On a Mac, make sure the <b>VST3</b> is installed (Cubase doesn't use Audio Units). Check <b>Studio → VST Plug-in Manager</b>."),
        ("NO SOUND", "It must be an <b>Instrument track</b>. Check the track isn't muted, its output goes to Stereo Out, and REDLINE SYNTH's <b>VOLUME</b> is up. Press Play."),
        ("CHORDS DON'T FOLLOW PLAY", "The plugin's status box says <b>PLAY</b> when it follows Cubase. If not, use its <b>SEQUENCE</b> button and use the MIDI file route."),
        ("NEO // REDLINE DOES NOTHING", "It needs its MIDI output routed to another track (page 2), and 1.2.0 and older can't do that at all. Use 1.3.0 or newer; if the routing won't work, use REDLINE SYNTH or export the MIDI."),
    ] + COMMON_TROUBLE, NOT_TESTED.format(daw="Cubase", extra="") + """
<div class="note"><span class="tag">SOURCES</span>Steinberg forum threads on third-party MIDI plug-ins and on routing a VST instrument's MIDI output to another track. Menu names can differ between Cubase versions and between Cubase Elements, Artist and Pro.</div>"""), "助", n))
    return n, p


# ====================================================================== PRO TOOLS
def protools():
    n = "Pro Tools"
    p = [cover(n, "Pro Tools での使い方ガイド", "How to get chord progressions from NEO // REDLINE into Avid Pro Tools. Pro Tools can't load our plugins, so this guide uses MIDI files.")]
    p.append(page(2, "WHAT WORKS IN PRO TOOLS", "対応状況", f"""
{status_rows([
 ("REDLINE SYNTH<br><span class='muted'>plug-in</span>", "NOT AVAILABLE", "no", "Pro Tools loads <b>AAX</b> plug-ins only. It doesn't load VST3 or Audio Units. We build Audio Units and VST3, not AAX, so neither plugin can be inserted in Pro Tools. (AAX needs a developer agreement and signing with Avid, which we don't have.)"),
 ("NEO // REDLINE<br><span class='muted'>plug-in</span>", "NOT AVAILABLE", "no", "Same reason."),
 ("MIDI files<br><span class='muted'>export / import</span>", "YES", "yes", "Build the chords in another program, save them with <b>EXPORT .MID</b>, and import the file into Pro Tools (File → Import → MIDI). The chords become a MIDI track you can play with any Pro Tools instrument."),
])}
<div class="cols" style="margin-top:14px">
  <div class="panel"><p><b>THE SHORT VERSION.</b> Make the chords in the <b>standalone app</b> (Mac) or in another VST3 host, click <b>EXPORT .MID</b>, then import the file in Pro Tools.</p></div>
  <div class="panel dim"><p><b>WHY THIS GUIDE EXISTS.</b> So nobody installs the plugins and wonders why Pro Tools doesn't list them. The MIDI route works, and it needs no plug-in at all in Pro Tools.</p></div>
</div>
{NOT_TESTED.format(daw="Pro Tools", extra=" (Avid's Pro Tools Help)")}""", "知", n))
    p.append(page(3, "WHERE TO MAKE THE CHORDS", "作る場所", """
<div class="cols">
  <div>
    <h3>ON A MAC: THE STANDALONE APP</h3>
    <p>The easiest way. <b>REDLINE SYNTH.app</b> runs on its own, with no DAW, and has the same sequencer.</p>
    <ol>
      <li>Open <b>Applications → Fisher Dynamics → REDLINE SYNTH</b>. (Installed by the full-suite or the standalone installer.)</li>
      <li>Build your chords (page 4). Press <b>SEQUENCE</b> to listen.</li>
      <li>Click <b>EXPORT .MID</b> and save the file.</li>
    </ol>
    <p class="muted">The app's own guide, <b>REDLINE SYNTH App Guide.pdf</b>, is in the same folder.</p>
    <h3>ON WINDOWS (OR LINUX): ANOTHER VST3 HOST</h3>
    <p>There is no standalone app for Windows or Linux yet. Use any program that hosts VST3 plug-ins, for example <b>REAPER</b> or <b>Bitwig Studio</b>:</p>
    <ol>
      <li>Install the plugins (the VST3 folders are in the table on the right).</li>
      <li>Put <b>REDLINE SYNTH</b> on an instrument track in that program, build your chords, and click <b>EXPORT .MID</b>.</li>
      <li>You only need that program for this step. The rest happens in Pro Tools.</li>
    </ol>
  </div>
  <div>
    """ + PATHS + """
    <div class="note"><span class="tag">AAX WRAPPERS</span>Some third-party products load VST3 plug-ins inside Pro Tools by wrapping them as AAX (other plug-in makers' guides mention BlueCat Audio's Patchwork for this). We haven't tried any of them with REDLINE SYNTH, so we can't promise they work.</div>
  </div>
</div>""", "作", n))
    p.append(page(4, "THE BASICS", "基本", basics("your VST3 host or the standalone app"), "基", n))
    p.append(page(5, "IMPORT INTO PRO TOOLS", "取り込む", f"""
<div class="cols">
  <div>
    <h3>STEP BY STEP</h3>
    <ol>
      <li>In Pro Tools choose <b>File → Import → MIDI…</b>, pick the <code>.mid</code> file and click <b>Open</b>.</li>
      <li>In the <b>MIDI Import Options</b> window set the <b>Destination</b> to <b>New Track</b> (or <b>Clip List</b> to import it as a clip without a track) and the <b>Location</b> to <b>Session Start</b>.</li>
      <li>Leave <b>Import Tempo Map</b> off: the file has no tempo in it, so the session's tempo stays.</li>
      <li>Click <b>OK</b>. The chords appear on a new MIDI track.</li>
      <li>Set that MIDI track's <b>output</b> to an instrument. Create an <b>Instrument track</b> with one of Pro Tools' instruments (or any AAX instrument you own) and route the MIDI track to it.</li>
    </ol>
    <div class="note"><span class="tag">YOU CAN ALSO DRAG</span>Dragging the <code>.mid</code> file onto the Edit window opens the same MIDI Import Options.</div>
  </div>
  <div>
    """ + MIDI_FILE_HELP + """
    <h3>EDIT IT IN PRO TOOLS</h3>
    <ul>
      <li>Once imported, the chords are ordinary MIDI notes. Use the MIDI Editor to change the voicing, the length or the velocities.</li>
      <li>Want to change the progression itself? Edit it in the sequencer and export again. The standalone app can also <b>IMPORT .MID</b>, so you can bring an edited file back.</li>
    </ul>
    <div class="note"><span class="tag">THE MIX AND LEVEL KNOBS</span>The sequencer's <b>MIX</b> and <b>LEVEL</b> settings are applied to the velocities in the exported file.</div>
  </div>
</div>""", "取", n))
    p.append(page(6, "TIPS FOR MIDI FROM THE SEQUENCER", "ヒント", """
<div class="cols">
  <div>
    <h3>GET A LONGER OR SHORTER PART</h3>
    <ul>
      <li><b>LENGTH</b> sets how many bars (1 to 8) the exported part has. The file is one pass through the sequence.</li>
      <li>In Pro Tools, copy and paste, or use <b>Repeat</b>, to loop it across the song.</li>
    </ul>
    <h3>ARPEGGIOS, GLIDES AND STRUMS</h3>
    <p>They are part of the exported notes. Arpeggios come out as single notes; strums as notes slightly apart in time. <b>Glides</b> use MIDI pitch bend, and the instrument's bend range must match the glide's <b>BEND RANGE</b> (±2, ±12 or ±24) in the sequencer for them to land on the right note.</p>
    <h3>CHORD EDITS</h3>
    <p>Notes you added or removed on the keyboard, and each slot's own octave, velocity, voicing and inversion, are all in the file.</p>
  </div>
  <div>
    <h3>ONE PART PER SOUND</h3>
    <p>To play bass and chords from the same progression, export it twice (change the octave in the sequencer between exports, or edit the notes in Pro Tools) and put each part on its own instrument track.</p>
    <div class="note"><span class="tag">WANT THE REAL PLUGINS?</span>Pro Tools is a closed plug-in system (AAX only). If you'd like REDLINE SYNTH or NEO // REDLINE as AAX plug-ins, tell us: building them is possible, but needs Avid's developer program.</div>
  </div>
</div>""", "技", n))
    p.append(page(7, "TROUBLESHOOTING", "困った時", trouble([
        ("PRO TOOLS DOESN'T LIST THE PLUGINS", "It never will: Pro Tools loads AAX plug-ins only. Use the MIDI route in this guide."),
        ("IMPORT SAYS NO TEMPO", "The exported file has no tempo. Leave <b>Import Tempo Map</b> off."),
        ("NOTES ARE SILENT", "A MIDI track makes no sound by itself. Route it to an <b>Instrument track</b> with an instrument loaded."),
        ("THE PART IS TOO SHORT", "It is one pass through the sequence. Raise <b>LENGTH</b> in the sequencer, or repeat the part in Pro Tools."),
        ("GLIDES SOUND WRONG", "Match the instrument's pitch-bend range to <b>BEND RANGE</b> in the sequencer."),
    ] + COMMON_TROUBLE[1:], NOT_TESTED.format(daw="Pro Tools", extra="") + """
<div class="note"><span class="tag">SOURCES</span>Avid Pro Tools Help (Importing MIDI Files Using Pro Tools Menu Commands). That Pro Tools loads AAX plug-ins only is stated in Avid's and plug-in makers' documentation.</div>"""), "助", n))
    return n, p


# ====================================================================== ANY VST3 HOST
def generic():
    n = "Any VST3 Host"
    p = [cover(n, "VST3 ホストでの使い方ガイド", "How to use REDLINE SYNTH and NEO // REDLINE in any program that hosts VST3 plug-ins: REAPER, Bitwig Studio, Ardour, Studio One and others, on Windows, macOS and Linux.")]
    p.append(page(2, "WHAT TO EXPECT", "対応状況", f"""
{status_rows([
 ("REDLINE SYNTH<br><span class='muted'>instrument</span>", "YES", "yes", "Any host that loads VST3 instruments: put it on an instrument or MIDI track and send it notes. It makes sound, and its sequencer follows the host's transport."),
 ("NEO // REDLINE<br><span class='muted'>MIDI effect</span>", "DEPENDS", "maybe", "Hosts that let a MIDI plug-in sit before an instrument on the same track can use it directly. REAPER is one (Steinberg forum: \"you can add VSTs pre-track\"). Hosts that don't will not offer it that way, and then REDLINE SYNTH or the MIDI file is the way to go. From 1.3.0 the VST3 is an instrument with a MIDI output, which also suits hosts that route an instrument's MIDI to other tracks (untested)."),
 ("MIDI files<br><span class='muted'>export / import</span>", "YES", "yes", "Every host can import a MIDI file. Save one with <b>EXPORT .MID</b>."),
])}
<div class="cols" style="margin-top:14px">
  <div class="panel"><p><b>THE SHORT VERSION.</b> Install, rescan plug-ins in your host, load <b>REDLINE SYNTH</b> on an instrument track, press Play.</p></div>
  <div class="panel dim"><p><b>THERE'S A DAW-SPECIFIC GUIDE?</b> For Ableton Live, FL Studio, Cubase and Pro Tools see their own guides. This one is for everything else, including Linux.</p></div>
</div>
{NOT_TESTED.format(daw="your host", extra=" and the VST3 standard's installation folders")}""", "知", n))
    p.append(page(3, "INSTALL AND FIND THE PLUGINS", "導入", f"""
<div class="cols">
  <div>
    {PATHS}
    {INSTALL_COMMON}
  </div>
  <div>
    <h3>MAKE YOUR HOST FIND THEM</h3>
    <ol>
      <li>Copy (or install) the plugins into the folder for your system.</li>
      <li>In the host's plug-in settings, check that the VST3 folder is a search path. The standard folders are normally included.</li>
      <li>Start a <b>rescan</b>. Some hosts need a restart.</li>
      <li>Find <b>REDLINE SYNTH</b> in the instrument list and <b>NEO // REDLINE</b> in the effects list.</li>
    </ol>
    <div class="note"><span class="tag">LINUX</span>The Linux build comes from an automated build and hasn't been tried by hand. The VST3 needs the usual desktop libraries (X11, ALSA, FreeType) that JUCE-based plug-ins use. If your host reports a missing library, install it from your distribution.</div>
    <div class="note"><span class="tag">NO INSTALLER ON WINDOWS AND LINUX</span>Copying the <code>.vst3</code> folders is the whole installation. On Windows the system folder needs administrator rights.</div>
  </div>
</div>""", "導", n))
    p.append(page(4, "THE BASICS", "基本", basics("your host"), "基", n))
    p.append(page(5, "SET UP IN YOUR HOST", "設定", """
<div class="cols">
  <div>
    <h3>REDLINE SYNTH, THE EASY WAY</h3>
    <ol>
      <li>Create an <b>instrument</b> or <b>MIDI</b> track and load <b>REDLINE SYNTH</b> as its instrument.</li>
      <li>Open its window, choose a sound and build four chords (page 4).</li>
      <li>Press Play. The sequence follows the host's tempo and playhead.</li>
    </ol>
    <div class="note"><span class="tag">NEED NOTES ON THE TRACK?</span>You don't. The plugin makes the chords from the transport. To keep them as notes, export the MIDI.</div>
  </div>
  <div>
    <h3>NEO // REDLINE BEFORE ANOTHER INSTRUMENT</h3>
    <p>Only hosts that run a MIDI plug-in before an instrument on the same track can do this. In REAPER, for example, put <b>NEO // REDLINE</b> first in the track's FX chain and your instrument after it, and the chords go to the instrument. Other hosts differ: look for "MIDI effect", "note effect" or "plug-in before instrument" in your host's manual.</p>
    <p class="muted">NEO // REDLINE is registered to hosts as an <b>effect</b> that sends MIDI out. If your host doesn't offer it where you'd expect, use REDLINE SYNTH or the MIDI file.</p>
  </div>
</div>""", "設", n))
    p.append(page(6, "CHORDS AS MIDI FILES", "書出", f"""
<div class="cols">
  <div>
    <h3>SEND THE CHORDS TO ANY INSTRUMENT</h3>
    <ol>
      <li>Click <b>EXPORT .MID</b> in the plugin window and save the file.</li>
      <li>In your host, import it: most have <b>File → Import → MIDI</b>, or let you drag the <code>.mid</code> file onto a track.</li>
      <li>Play it with any instrument. Edit the notes in the host's MIDI editor.</li>
    </ol>
    {MIDI_FILE_HELP}
    {DROP_NOTE}
  </div>
  <div>
    {REC_TAKE}
  </div>
</div>""", "書", n))
    p.append(page(7, "TROUBLESHOOTING", "困った時", trouble([
        ("NOT LISTED", "Check the files are in the VST3 folder for your system (page 3) and rescan. On Linux, check the host's VST3 search path includes <code>~/.vst3</code>."),
        ("NO SOUND", "REDLINE SYNTH must be on an instrument track that receives MIDI, the track must be unmuted and sent to the output, and <b>VOLUME</b> (SYNTH tab) must be up."),
        ("CHORDS DON'T FOLLOW PLAY", "The plugin's status box says <b>PLAY</b> when it follows the host. If it never does, the host may not send transport information: use <b>SEQUENCE</b> and the MIDI file."),
        ("NEO // REDLINE DOES NOTHING", "Your host may not support MIDI plug-ins before an instrument. Use REDLINE SYNTH or export the MIDI."),
    ] + COMMON_TROUBLE, NOT_TESTED.format(daw="your host", extra="")), "助", n))
    return n, p


def main():
    os.makedirs(GUIDES, exist_ok=True)
    html_only = "--html-only" in sys.argv
    for fn in (ableton, flstudio, cubase, protools, generic):
        name, pages = fn()
        assert len(pages) == TOTAL, (name, len(pages))
        slug = name.replace(" ", "-").lower()
        common.build(pages, f"NEO REDLINE - {name}", f"guide_{slug}.html", os.path.join(GUIDES, f"NEO REDLINE - {name}.pdf"), html_only)


main()
