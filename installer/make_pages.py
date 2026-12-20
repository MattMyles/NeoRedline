#!/usr/bin/env python3
"""Writes the styled installer pages (welcome and conclusion) for both Mac installers, and the installer background image.

    installer/resources/welcome.html, conclusion.html           the full installer (all plugins)
    installer-app/resources/welcome.html, conclusion.html       the standalone-app installer
    installer/resources/background.png, background-dark.png     the picture behind the installer window (both installers)

The pages are plain HTML with inline CSS (the installer shows them in a web view). The look follows the app: near-black,
crimson, hazard stripes, Japanese sub-labels. The background is rendered with headless Google Chrome from the inline SVG below.
Usage: python3 installer/make_pages.py
"""
import os, shutil, subprocess, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"

# The installer shows these pages with a simple text engine: it keeps colours, fonts and background on headings, paragraphs,
# lists and spans (and h1), but ignores boxes (div backgrounds and borders), flexbox and gradients. So the pages use only those.
CSS = """
<style>
  html { background: transparent; }
  body { margin: 0; padding: 14px 22px 18px 22px; background: transparent; color: #e6e0d4; font: 13px/1.5 -apple-system, "Helvetica Neue", Helvetica, Arial, sans-serif; }
  h1 { margin: 2px 0 0 0; color: #f2ede3; text-shadow: 2px 0 #d9506a, -2px 0 #4a1a24; font: 800 30px/1.1 "Avenir Next Condensed", "Helvetica Neue", sans-serif; letter-spacing: .06em; text-transform: uppercase; }
  p { margin: 0 0 9px 0; color: #e6e0d4; }
  b { color: #ffffff; }
  code { font: 11px Menlo, monospace; color: #f2ede3; }
  li { margin-bottom: 4px; color: #e6e0d4; }
  .red { color: #d9506a; }
  .hot { color: #e87a8e; }
  .dim { color: #77736d; }
  .tag { background-color: #d9506a; color: #09090b; font: 700 10px Menlo, monospace; }
</style>"""


def page(title_html, jp, body):
    # NOTE: the installer's page viewer shows no images at all (not even embedded ones; it draws a big "?" instead), so the
    # title is text. Pictures only work as the window background.
    return f"""<html><head><meta charset="utf-8">{CSS}</head><body>
<p class="red" style="font:700 11px Menlo,monospace;letter-spacing:.2em;margin:0 0 6px 0">////////////////////////////////////////////</p>
<h1>{title_html}</h1>
<p class="red" style="font:600 12px 'Hiragino Sans','Hiragino Kaku Gothic ProN',sans-serif;letter-spacing:.12em;margin:2px 0 12px 0">{jp}</p>
{body}
</body></html>
"""


def head(text, tag=""):
    t = f' <span class="tag">&nbsp;{tag}&nbsp;</span>' if tag else ""
    return f'<p class="hot" style="font:700 13px \'Avenir Next Condensed\',\'Helvetica Neue\',sans-serif;letter-spacing:.1em;margin:10px 0 1px 0">{text.upper()}{t}</p>'


FULL_TITLE = 'NEO <span class="sl">//</span> REDLINE'
APP_TITLE = 'REDLINE <span class="sl">//</span> SYNTH'

DOTS = "background-image: linear-gradient(%C%, %C%);"
FONTS = "font-family: 'Avenir Next Condensed','Helvetica Neue',sans-serif; font-weight: 800;"
JPFONT = "font-family: 'Hiragino Sans','Hiragino Kaku Gothic ProN',sans-serif; font-weight: 800;"

# The side column of the installer window (the part the page does not cover): a vertical design, 1240 x 840.
BG_HTML = """<!doctype html><meta charset="utf-8">
<style>
  html, body { margin: 0; background: transparent; }
  .bg { position: relative; width: 1240px; height: 840px; overflow: hidden; background: rgba(9, 9, 11, %ALPHA%); }
  .grid { position: absolute; inset: 0; background-image: linear-gradient(rgba(242,237,227,.03) 1px, transparent 1px), linear-gradient(90deg, rgba(242,237,227,.03) 1px, transparent 1px); background-size: 48px 48px; }
  .vstripe { position: absolute; left: 0; top: 0; width: 22px; height: 100%; background: repeating-linear-gradient(135deg, #d9506a 0 14px, transparent 14px 28px); opacity: .85; }
  .vrule { position: absolute; left: 22px; top: 0; width: 4px; height: 100%; background: #d9506a; opacity: .85; }
  .dots { %DOTS% }
  .wm { position: absolute; left: 42px; bottom: 36px; writing-mode: vertical-rl; transform: rotate(180deg); white-space: nowrap; %FONTS% font-size: 58px; line-height: 58px; letter-spacing: .03em; color: transparent; -webkit-background-clip: text; background-clip: text; opacity: .92; }
  .scan { position: absolute; inset: 0; background: repeating-linear-gradient(0deg, rgba(0,0,0,.22) 0 2px, transparent 2px 5px); }
  .fd { position: absolute; left: 364px; top: 758px; white-space: nowrap; font-family: 'DIN Alternate','DIN Condensed','Helvetica Neue',sans-serif; font-weight: 700; font-style: normal; font-size: 22px; line-height: 24px; letter-spacing: .2em; color: #d9506a; opacity: .6; }
  .jpv { position: absolute; writing-mode: vertical-rl; white-space: nowrap; %JPFONT% color: #d9506a; }
  .cap { position: absolute; writing-mode: vertical-rl; transform: rotate(180deg); white-space: nowrap; font: 700 15px Menlo, monospace; letter-spacing: .42em; color: #d9506a; opacity: .7; }
  .sun { position: absolute; border-radius: 50%; background: linear-gradient(#f3a0ae, #e87a8e 40%, #d9506a 72%, #8a2c42); -webkit-mask-image: repeating-linear-gradient(0deg, #000 0 26px, transparent 26px 32px); mask-image: repeating-linear-gradient(0deg, #000 0 26px, transparent 26px 32px); }
</style>
<div class="bg">
  <div class="grid"></div>
  <div class="sun" style="left:-200px;top:130px;width:420px;height:420px;opacity:.22"></div>
  <div class="vstripe"></div><div class="vrule"></div>
  <div class="vstripe" style="left:10px;top:236px;height:44px;opacity:.9"></div>
  <div class="vstripe" style="left:-6px;top:560px;height:30px;opacity:.9"></div>
  <div class="jpv" style="left:210px;top:34px;font-size:190px;opacity:.07;letter-spacing:.05em">和音</div>
  <div class="jpv" style="left:140px;top:560px;font-size:22px;opacity:.28;letter-spacing:.3em">ネオ・レッドライン</div>
  <div class="wm dots">NEO // REDLINE</div>
  <div class="wm dots" style="left:36px;color:#e87a8e;opacity:.55;clip-path:inset(8% 0 80% 0)">NEO // REDLINE</div>
  <div class="wm dots" style="left:50px;opacity:.5;clip-path:inset(52% 0 38% 0)">NEO // REDLINE</div>
  <div class="wm dots" style="left:30px;color:#4a1a24;opacity:.9;clip-path:inset(84% 0 6% 0)">NEO // REDLINE</div>
  <div class="fd">FISHER DYNAMICS</div>
  <div class="fd" style="left:367px;color:#e87a8e;opacity:.3;clip-path:inset(18% 0 58% 0)">FISHER DYNAMICS</div>
  <div class="fd" style="left:361px;color:#e87a8e;opacity:.25;clip-path:inset(62% 0 14% 0)">FISHER DYNAMICS</div>
  <div class="scan"></div>
  <div class="cap" style="left:96px;bottom:36px;font-size:11px">FISHER DYNAMICS</div>
</div>"""

def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


def shot(html, out_png, w, h, scale=1, transparent=False):
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, "x.html")
        write(p, html)
        args = [CHROME, "--headless=new", "--disable-gpu", "--hide-scrollbars", f"--force-device-scale-factor={scale}",
                f"--window-size={w},{h}", f"--screenshot={out_png}", "file://" + p]
        if transparent:
            args.insert(5, "--default-background-color=00000000")
        subprocess.run(args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)


def fill(t):
    return t.replace("%DOTS%", DOTS.replace("%C%", "#d9506a")).replace("%FONTS%", FONTS).replace("%JPFONT%", JPFONT)


def render_background(out_png, dark):
    """The window's side column: a vertical hazard stripe, a half sun, big faint Japanese text and the NEO // REDLINE
    mark in LED dots running up the side. Semi-transparent black (the installer composites it over its own window)."""
    shot(fill(BG_HTML.replace("%ALPHA%", "0.82" if dark else "0.74")), out_png, 1240, 840, 1, transparent=True)


full_welcome = page(FULL_TITLE, "ネオ・レッドライン　全プラグイン", f"""
<p><b>This installs everything:</b> both plugins, the standalone app and all the guides.</p>
{head("NEO // REDLINE", "MIDI FX")}
<p>The chord sequencer with no sound of its own. It sends chords to the instrument on your track.</p>
{head("REDLINE SYNTH", "INSTRUMENT")}
<p>The same sequencer with a built-in synthesizer and 36 factory sounds.</p>
{head("Where things go")}
<p>Audio Units: <code>/Library/Audio/Plug-Ins/Components</code><br>
VST3 (Ableton Live, FL Studio, Cubase, REAPER…): <code>/Library/Audio/Plug-Ins/VST3</code><br>
App and guides: <code>/Applications/Fisher Dynamics</code> (DAW guides are in the <code>DAW Guides</code> folder)</p>
<p class="dim">Only want the standalone app, without Logic Pro? Use REDLINE-SYNTH-macOS-Standalone.pkg instead.</p>
""")

full_conclusion = page("Installed<span class=\"red\">.</span>", "インストール完了", f"""
{head("Logic Pro")}
<ol>
<li>Quit Logic Pro with <b>⌘Q</b> and open it again.</li>
<li><b>MIDI FX</b> slot → <b>Audio Units → Fisher Dynamics → NEO // REDLINE</b></li>
<li><b>Instrument</b> slot → <b>AU Instruments → Fisher Dynamics → REDLINE SYNTH</b></li>
</ol>
{head("Ableton Live, FL Studio, Cubase and others")}
<p>Use the VST3 versions: rescan plugins in your program. Guides are in <b>Applications → Fisher Dynamics → DAW Guides</b>.</p>
{head("No DAW?")}
<p>Open <b>Applications → Fisher Dynamics → REDLINE SYNTH</b>. Its guide is in the same folder.</p>
{head("Not listed in Logic?")}
<p>Open <b>Settings → Plug-in Manager</b> and click <b>Reset &amp; Rescan Selection</b>.</p>
""")

app_welcome = page(APP_TITLE, "レッドライン・シンセ　スタンドアロン", f"""
<p><b>The standalone app</b> runs on its own, with no Logic Pro or other program.</p>
{head("REDLINE SYNTH", "APP")}
<p>The chord sequencer with a built-in synthesizer and 36 factory sounds. Build a chord progression, play it, then export it as MIDI.</p>
{head("Two guides")}
<p><b>REDLINE SYNTH App Guide.pdf</b>: using the app on its own, step by step.<br><b>REDLINE SYNTH Instructions.pdf</b>: using the plugin in Logic Pro.</p>
{head("Where things go")}
<p><code>/Applications/Fisher Dynamics</code></p>
<p class="dim">This does not install the plugins. For NEO // REDLINE and REDLINE SYNTH as Audio Units and VST3, use NEO-REDLINE-Installer.pkg, which includes this app too.</p>
""")

app_conclusion = page("Installed<span class=\"red\">.</span>", "インストール完了", f"""
{head("Open it")}
<p><b>Applications → Fisher Dynamics → REDLINE SYNTH</b></p>
{head("First steps")}
<ol>
<li>In the app's <b>Options → Audio/MIDI Settings</b>, choose your sound output and MIDI keyboard.</li>
<li>Open the <b>SYNTH</b> tab, pick a sound and hold a key.</li>
<li>Open <b>SEQUENCER</b> and build a chord progression. Press <b>SEQUENCE</b> (or Space) to play.</li>
</ol>
{head("Guide")}
<p>The step-by-step guide is in the same folder: <b>REDLINE SYNTH App Guide.pdf</b>.</p>
""")

write(os.path.join(HERE, "resources", "welcome.html"), full_welcome)
write(os.path.join(HERE, "resources", "conclusion.html"), full_conclusion)
write(os.path.join(ROOT, "installer-app", "resources", "welcome.html"), app_welcome)
write(os.path.join(ROOT, "installer-app", "resources", "conclusion.html"), app_conclusion)

res = os.path.join(HERE, "resources")
render_background(os.path.join(res, "background.png"), dark=False)
render_background(os.path.join(res, "background-dark.png"), dark=True)
app_res = os.path.join(ROOT, "installer-app", "resources")
for name in ["background.png", "background-dark.png"]:
    shutil.copy(os.path.join(res, name), os.path.join(app_res, name))
print("wrote installer pages and backgrounds")
