"""Shared pieces of the PDF guides in this folder: the page style (dark, crimson, hazard stripes), figure and pin
helpers, and printing the HTML to PDF with Google Chrome (headless)."""
import html, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"

CSS = """
@page { size: 11in 8.5in; margin: 0; }
* { box-sizing: border-box; margin: 0; padding: 0; -webkit-print-color-adjust: exact; print-color-adjust: exact; }
html, body { background: #09090b; }
body { font-family: "Avenir Next", "Helvetica Neue", Helvetica, Arial, sans-serif; color: #f2ede3; font-size: 13.6px; line-height: 1.45; }
.cond { font-family: "Avenir Next Condensed", "Helvetica Neue", Helvetica, Arial, sans-serif; font-weight: 700; }
.mono { font-family: Menlo, "SF Mono", monospace; }
.jp { font-family: "Hiragino Sans", "Hiragino Kaku Gothic ProN", sans-serif; }
.page { width: 1056px; height: 816px; position: relative; overflow: hidden; page-break-after: always; break-after: page; background: #09090b; }
.page:last-child { page-break-after: auto; break-after: auto; }
.hazard { background: repeating-linear-gradient(135deg, #d9506a 0 9px, #09090b 9px 18px); }
.topstripe { position: absolute; left: 0; top: 0; width: 100%; height: 8px; }
.rule { position: absolute; left: 0; top: 8px; width: 100%; height: 3px; background: #d9506a; }
.grid { position: absolute; inset: 11px 0 0 0;
  background-image: linear-gradient(rgba(242,237,227,.025) 1px, transparent 1px), linear-gradient(90deg, rgba(242,237,227,.025) 1px, transparent 1px);
  background-size: 40px 40px; }
.ghost { position: absolute; right: -10px; bottom: -70px; font-size: 330px; font-weight: 800; color: rgba(217,80,106,.05); line-height: 1; }
.head { position: absolute; left: 36px; right: 36px; top: 26px; display: flex; align-items: baseline; justify-content: space-between; }
.head .brand { font-size: 13px; letter-spacing: .18em; color: #77736d; }
.head .brand b { color: #d9506a; font-weight: 700; }
.foot { position: absolute; left: 36px; right: 36px; bottom: 18px; display: flex; justify-content: space-between; font-size: 9.5px; color: #77736d; letter-spacing: .08em; }
.body { position: absolute; left: 36px; right: 36px; top: 62px; bottom: 44px; }
.sh { display: flex; align-items: center; gap: 12px; padding-bottom: 6px; border-bottom: 1px solid #33312f; margin-bottom: 14px; position: relative; }
.sh .bar { width: 5px; height: 26px; background: #d9506a; }
.sh h2 { font-size: 27px; letter-spacing: .12em; font-weight: 700; }
.sh .ja { font-size: 14px; color: #d9506a; }
.sh .code { margin-left: auto; font-size: 10px; color: #77736d; letter-spacing: .1em; }
h3 { font-size: 15px; letter-spacing: .12em; color: #e87a8e; margin: 12px 0 4px; font-weight: 700; }
h3:first-child { margin-top: 0; }
p { margin: 0 0 7px; }
.muted { color: #77736d; }
.red { color: #d9506a; }
b, strong { color: #fff; font-weight: 700; }
code, .kbd { font-family: Menlo, monospace; font-size: 11px; background: #1a1a1e; border: 1px solid #33312f; padding: 0 5px; border-radius: 2px; color: #f2ede3; white-space: nowrap; }
.kbd { border-color: #d9506a; color: #e87a8e; }
ul { list-style: none; margin: 0 0 7px; }
ul li { position: relative; padding-left: 15px; margin-bottom: 4px; }
ul li:before { content: ""; position: absolute; left: 2px; top: 7px; width: 5px; height: 5px; background: #d9506a; }
ol { list-style: none; counter-reset: step; margin: 0 0 7px; }
ol li { counter-increment: step; position: relative; padding-left: 34px; margin-bottom: 9px; min-height: 24px; }
ol li:before { content: counter(step); position: absolute; left: 0; top: -1px; width: 24px; height: 24px; background: #d9506a; color: #09090b; font-weight: 800; font-size: 14px; text-align: center; line-height: 24px; font-family: "Avenir Next Condensed", sans-serif; }
.cols { display: flex; gap: 22px; }
.cols > div { flex: 1; min-width: 0; }
.panel { background: #121215; border: 1px solid #33312f; padding: 12px 14px; position: relative; }
.panel:before { content: ""; position: absolute; left: 0; top: 0; bottom: 0; width: 4px; background: #d9506a; }
.panel.dim:before { background: #4a1a24; }
.note { border-left: 4px solid #e87a8e; background: #1a1a1e; padding: 8px 12px; margin: 8px 0; font-size: 12px; }
.note .tag { font-family: Menlo, monospace; font-size: 9.5px; letter-spacing: .12em; color: #e87a8e; display: block; margin-bottom: 2px; }
.fig { position: relative; overflow: hidden; border: 1px solid #4a1a24; background: #000; }
.fig img { position: absolute; display: block; max-width: none; }
.pin { position: absolute; width: 20px; height: 20px; margin: -10px 0 0 -10px; border-radius: 50%; background: #d9506a; color: #09090b; border: 2px solid #09090b;
  font: 800 12px/16px "Avenir Next Condensed", sans-serif; text-align: center; box-shadow: 0 0 0 1px #e87a8e; }
.legend { list-style: none; margin: 0; }
.legend li { padding-left: 30px; margin-bottom: 5px; min-height: 20px; font-size: 11.6px; line-height: 1.35; }
.legend li:before { display: none; }
.legend li .n { position: absolute; left: 0; top: 0; width: 20px; height: 20px; border-radius: 50%; background: #d9506a; color: #09090b; font: 800 12px/20px "Avenir Next Condensed", sans-serif; text-align: center; }
.legend li em { font-style: italic; color: #e87a8e; }
table { border-collapse: collapse; width: 100%; font-size: 11.4px; }
th { text-align: left; font-family: Menlo, monospace; font-size: 9.5px; letter-spacing: .12em; color: #77736d; font-weight: 400; padding: 3px 8px; border-bottom: 1px solid #d9506a; }
td { padding: 4px 8px; border-bottom: 1px solid #1f1f23; vertical-align: top; }
td:first-child { color: #e87a8e; font-weight: 700; white-space: nowrap; letter-spacing: .04em; }
.chip { display: inline-block; font-family: Menlo, monospace; font-size: 10px; letter-spacing: .08em; padding: 1px 7px; background: #d9506a; color: #09090b; font-weight: 700; }
.brackets { position: relative; }
.brackets:before, .brackets:after { content: ""; position: absolute; width: 14px; height: 14px; border: 2px solid #d9506a; }
.brackets:before { left: -6px; top: -6px; border-right: 0; border-bottom: 0; }
.brackets:after { right: -6px; bottom: -6px; border-left: 0; border-top: 0; }

/* cover */
.cover .big { position: absolute; left: 60px; top: 200px; }
.wordmark { display: flex; align-items: flex-end; height: 100px; }
.wordmark .w { font-family: "Avenir Next Condensed", "Helvetica Neue", sans-serif; font-weight: 800; font-size: 100px; line-height: 100px; letter-spacing: .03em; }
.wordmark .sl { width: 19px; height: 76px; background: #d9506a; transform: skewX(-18deg); margin: 0 4px 8px; }
.wordmark .sl.a { margin-left: 14px; } .wordmark .sl.b { margin-right: 16px; }
.underline { height: 10px; background: #d9506a; margin-top: 4px; width: 270px; margin-left: 252px; }
.tagline { margin-top: 18px; display: flex; align-items: center; gap: 16px; }
.tagline .syn { background: #d9506a; color: #09090b; font-size: 36px; letter-spacing: .34em; padding: 4px 22px 4px 30px; font-family: "Avenir Next Condensed", sans-serif; font-weight: 800; }
.tagline .ins { font-size: 26px; letter-spacing: .24em; font-weight: 700; }
.cover .jpt { margin-top: 14px; color: #d9506a; font-size: 24px; font-weight: 700; letter-spacing: .1em; }
.cover .sub { margin-top: 10px; font-size: 14px; color: #cfc9bf; width: 600px; }
.cover .icon { position: absolute; right: 56px; top: 150px; width: 290px; height: 290px; filter: drop-shadow(0 12px 24px rgba(0,0,0,.6)); }
.cover .meta { position: absolute; left: 60px; bottom: 50px; font-size: 11px; color: #77736d; letter-spacing: .14em; }
.cover .bottomstripe { position: absolute; left: 0; bottom: 0; width: 100%; height: 26px; }
.cover .bottomrule { position: absolute; left: 0; bottom: 26px; width: 100%; height: 4px; background: #d9506a; }
"""


def esc(s):
    return html.escape(s, quote=False)


def fig(src, width, pins=None, crop=None, src_size=(1280, 900), start=1):
    """A screenshot, optionally cropped to (x, y, w, h) in source pixels, with numbered pins at source coordinates."""
    sw, sh = src_size
    cx, cy, cw, ch = crop if crop else (0, 0, sw, sh)
    k = width / cw
    out = [f'<div class="fig" style="width:{width}px;height:{round(ch * k)}px">',
           f'<img src="img/{src}" style="width:{round(sw * k, 2)}px;left:{round(-cx * k, 2)}px;top:{round(-cy * k, 2)}px">']
    for i, (x, y) in enumerate(pins or [], start):
        out.append(f'<div class="pin" style="left:{round((x - cx) * k, 1)}px;top:{round((y - cy) * k, 1)}px">{i}</div>')
    out.append('</div>')
    return "".join(out)


def legend(items):
    return '<ul class="legend">' + "".join(f'<li style="position:relative"><span class="n">{i}</span>{t}</li>' for i, t in enumerate(items, 1)) + '</ul>'


def note(tag, text):
    return f'<div class="note"><span class="tag">{esc(tag)}</span>{text}</div>'




def page(n, total, en, ja, inner, ghost="音", label="INSTRUCTIONS", version="1.3.0"):
    return f"""
<section class="page">
  <div class="grid"></div><div class="ghost jp">{ghost}</div>
  <div class="topstripe hazard"></div><div class="rule"></div>
  <div class="head cond"><span class="brand">NEO <b>//</b> REDLINE <b>SYNTH</b> &nbsp;·&nbsp; {label}</span><span class="mono muted" style="font-size:10px;letter-spacing:.12em">FISHER DYNAMICS</span></div>
  <div class="body">
    <div class="sh"><span class="bar"></span><h2 class="cond">{en}</h2><span class="ja jp">{ja}</span><span class="code mono">{n:02d} / {total}</span></div>
    {inner}
  </div>
  <div class="foot mono"><span>REDLINE SYNTH {version}</span><span>{n:02d}</span></div>
</section>"""


def build(pages, title, html_name, pdf_path, html_only=False):
    doc = f"""<!doctype html><html><head><meta charset="utf-8"><title>{title}</title><style>{CSS}</style></head><body>{''.join(pages)}</body></html>"""
    html_path = os.path.join(HERE, html_name)
    with open(html_path, "w", encoding="utf-8") as f:
        f.write(doc)
    if html_only:
        return
    cmd = [CHROME, "--headless=new", "--disable-gpu", "--no-pdf-header-footer", "--hide-scrollbars", "--allow-file-access-from-files",
           f"--print-to-pdf={os.path.abspath(pdf_path)}", "file://" + html_path]
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=180)
    print("wrote", os.path.abspath(pdf_path))


def layers_mp3_body(standalone=False):
    """The LAYERS and EXPORT .MP3 page, shared by the Logic guide and the App guide."""
    cap = 'class="muted mono" style="font-size:9.5px;margin-top:5px;letter-spacing:.06em"'
    bpm = ("The app always plays at <b>120 BPM</b> in 4/4, so that is the tempo of the file." if standalone
           else "Tempo and time signature are the project's, as the plug-in last saw them in Logic (120 BPM in 4/4 until it has played).")
    pins = [(258, 668), (418, 668), (519, 668), (624, 668), (730, 668)]
    return f"""
<div class="cols">
  <div>
    <h3>FOUR LAYERS</h3>
    <ul>
      <li>The buttons <b>1 2 3 4</b> at the top left of the SEQUENCE panel choose the layer you are editing. Each layer is its own chord sequence, with its own bar splits and transitions. <b>Every layer that is on plays at the same time.</b></li>
      <li>The <b>lamp</b> beside a number switches that layer on or off; an off layer keeps its chords and looks dimmed. A small bar under a number shows the layer has chords. In REDLINE SYNTH <b>every layer has its own sound</b>: pick a layer, then a sound on the SYNTH tab.</li>
      <li><b>CLEAR LAYER</b> empties every slot of the layer you are on. It asks for a second click, so nothing goes by accident. The bar splits stay.</li>
      <li><b>LINK SETTINGS</b> (on): every layer uses layer 1's OCTAVE, VELOCITY, VOICING, INVERSION and <b>SIDECHAIN + ARP</b>. Off: each layer has its own, starting as copies (so one layer can arpeggiate while another holds), and the controls edit the layer you are on, tagged LAYER. LENGTH, MIX, LEVEL and CHANNEL are always shared.</li>
      <li><b>LINK CHORDS</b> (off): switch it on and every layer plays the same chords (layer 1's are copied onto the others, after a check if that replaces anything), and every edit goes to all layers. With LINK SETTINGS off, that gives the same progression at different octaves or voicings.</li>
      <li><b>COMBINE NOTES</b> (on): a note two layers play at once sounds once, as loud as their velocities added, until the last layer lets go. Off: each layer plays its own, so the note is sent twice and one layer letting go cuts the other's. <b>In REDLINE SYNTH it only affects exported MIDI</b>: the synth gives every layer its own voices.</li>
    </ul>
  </div>
  <div style="flex:none;width:430px">
    {fig("layers.png", 430, pins, crop=(170, 660, 640, 44))}
    {legend(["<b>Layer number</b> (edit that layer) and its <b>lamp</b> (on / off)", "<b>CLEAR LAYER</b> (click twice)", "<b>LINK SETTINGS</b>", "<b>LINK CHORDS</b>", "<b>COMBINE NOTES</b>"])}
    <div class="note"><span class="tag">GOOD TO KNOW</span>In <b>REDLINE SYNTH</b> every layer has its own PUMP, FADE, SLIDE and TAPE STOP, and they are in the MP3. In <b>NEO // REDLINE</b>, and in MIDI files, DROP MIDI and REC TAKE, those four are MIDI for the whole channel, so only one layer drives them: a layer set to <b>PUMP</b> if there is one, otherwise the first layer that is on and has chords. CUT, GLITCH and STRUM work on every layer. Layers are saved in the project and in <code>.nrseq</code> files.</div>
  </div>
</div>
<h3 style="margin-top:12px">EXPORT .MP3 {'' if standalone else '(REDLINE SYNTH)'}</h3>
<div class="cols">
  <div>
    <ul>
      <li>Click <b>EXPORT .MP3</b>, choose <b>1, 2 or 4 passes</b> of the loop, then a name. It plays the whole sequence, <b>every layer that is on</b>, through the current sound, and saves a <b>320 kbps stereo MP3</b>. It renders much faster than playing it, and the window waits a moment.</li>
      <li>It uses your MIX and LEVEL, and turns the result down to &minus;1 dB if it is louder (never up), so stacked layers don't clip. {bpm} <b>The end of the file:</b> by default it ends exactly with the last bar (a 4-bar sequence with 2 passes is exactly 8 bars, so it drops straight onto a DAW's grid and loops cleanly), with a tiny fade at the very end so it doesn't click. Notes that were still ringing are cut there. To keep the ring-out instead, open the EXPORT .MP3 menu and choose <b>LET THE SOUND RING OUT</b> under THE END OF THE FILE; the file then runs on until the sound has faded to about &minus;60 dB.</li>
    </ul>
  </div>
  <div style="flex:none;width:430px">
    {fig("layers.png", 430, [(1062, 668)], crop=(790, 660, 470, 44))}
    <p {cap}>EXPORT .MP3 SITS BETWEEN EXPORT .MID AND DROP MIDI</p>
    {'' if standalone else note("NEO // REDLINE", "The MIDI FX plug-in has no sound of its own, so it has no MP3 button. Use <b>EXPORT .MID</b> or <b>DROP MIDI</b> there and record the instrument in your DAW.")}
  </div>
</div>"""
