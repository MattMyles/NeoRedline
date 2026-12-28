#include "PluginEditor.h"
#include "UiStyle.h"
#include "SynthPanel.h"

using namespace c8ui;

namespace
{

const char* kScModeNames[] = { "OFF", "GATE", "PUMP", "PUMP", "TRIGGER", "ARP UP", "ARP DOWN", "ARP UP-DN", "ARP RANDOM", "ARP RANDOM", "ARP ROLL UP", "ARP ROLL DOWN" };
const char* kScModeSub[]   = { "切", "ゲート", "CC11", "CC7", "トリガー", "上昇", "下降", "往復", "乱", "乱", "分散↑", "分散↓" };
const char* kScMenuNames[] = { "OFF", "GATE", "PUMP  (CC11 EXPRESSION)", "PUMP  (CC7 VOLUME)", "TRIGGER", "ARP  UP", "ARP  DOWN", "ARP  UP THEN DOWN", "ARP  RANDOM", "ARP  RANDOM", "ARP  ROLLED CHORD UP", "ARP  ROLLED CHORD DOWN" };

juce::String divLabel (int d) { return d == 1 ? "1" : (d == 2 ? "1/2" : "1/4"); }
const char* kRootJp[] = { "ハ", "嬰ハ", "ニ", "嬰ニ", "ホ", "ヘ", "嬰ヘ", "ト", "嬰ト", "イ", "嬰イ", "ロ" };
} // namespace

// =====================================================================
Crimson8Editor::Crimson8Editor (Crimson8Processor& p) : AudioProcessorEditor (p), proc (p)
{
    familyOrder = { "TRIAD", "6TH", "7TH", "ADD", "9TH", "11TH", "13TH" };
    fileMode = proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
   #if JUCE_IOS
    fileMode = true;
   #endif
    setSize (1280, 900);
   #if NR_SYNTH
    if (fileMode) proc.startUpdateCheckOnce();   // quietly, once: the label turns red if a newer version is out
   #endif
    setWantsKeyboardFocus (true);
    // 10% transparency: Logic's window background shows through slightly
    setOpaque (false);
    setAlpha (0.9f);
    menuLook = std::make_unique<RedlineMenuLook>();
   #if NR_SYNTH
    synthPanel = std::make_unique<SynthPanel> (proc);
    addChildComponent (*synthPanel);
    synthPanel->setBounds (0, 98, getWidth(), 432);   // setSize() above ran before the panel existed
   #endif
    proc.commitUndo();   // what happened while the window was closed
    startTimerHz (30);
}

Crimson8Editor::~Crimson8Editor()
{
    proc.commitUndo();
   #if NR_SYNTH
    stopTestNote();
   #endif
    juce::PopupMenu::dismissAllActiveMenus();
}

void Crimson8Editor::resized()
{
    const int W = getWidth();
    headerR   = { 0, 0, W, 96 };
    takeR      = { W - 372 - 112, 18, 104, 29 };
    playSeqR   = { W - 372 - 112, 51, 104, 29 };
    lampR = { W - 372 + 12, 26, 92, 46 };
    bpmNumR = { W - 254, 26, 90, 30 };
    bpmMinusR = { W - 254, 58, 22, 16 };
    bpmPlusR = { W - 254 + 68, 58, 22, 16 };
    {
        const int px = (int) std::ceil (headerTextX());
        const int pw = playSeqR.getX() - 12 - px;
       #if NR_SYNTH
        tabR[0] = { px + 210, 14, 104, 26 };
        tabR[1] = { px + 320, 14, 84, 26 };
       #endif
        const int barW = pw - 128;   // UNDO and REDO sit at the right of the preset bar
        presetPrevR = { px, 53, 24, 27 };
        presetNextR = { px + barW - 24, 53, 24, 27 };
        presetNameR = { px + 27, 53, barW - 54, 27 };
        undoR[0] = { px + pw - 120, 53, 58, 27 };
        undoR[1] = { px + pw - 58, 53, 58, 27 };
    }
    rootsR    = { 24, 114, 120, 404 };
    chordsR   = { 160, 114, 676, 354 };
    sidechainR = { 160, 476, 676, 46 };
    readoutR  = { 852, 114, 304, 404 };
    outputR   = { readoutR.getRight() + 12, 114, W - readoutR.getRight() - 12 - 24, 404 };
    {
        // two tall faders, MIX above LEVEL, with CHANNEL at the bottom
        const int fw = 26, cx = outputR.getCentreX();
        faderR[0] = { cx - fw / 2, outputR.getY() + 80, fw, 120 };
        faderR[1] = { cx - fw / 2, outputR.getY() + 250, fw, 74 };
        levelModeR = { outputR.getX() + 8, faderR[1].getBottom() + 7, outputR.getWidth() - 16, 18 };
    }
   #if NR_SYNTH
    if (synthPanel != nullptr) synthPanel->setBounds (0, 98, W, 432);
   #endif
    keyboardR = { 24, 534, W - 48, 118 };
   #if NR_SYNTH
    {
        // [PLAY | EDIT NOTES] at the right end of the KEYBOARD title bar
        const int y = keyboardR.getY() + 3;
        keyModeR[1] = { keyboardR.getRight() - 96, y, 96, 20 };
        keyModeR[0] = { keyModeR[1].getX() - 3 - 56, y, 56, 20 };
    }
   #endif
    timelineR = { 24, 672, W - 48, 210 };
    updateR = { timelineR.getRight() - 340, timelineR.getBottom() + 2, 340, getHeight() - timelineR.getBottom() - 4 };
    {
        // APPLY TO switch at the right end of the SLOT panel's title bar: [SEQUENCE | SLOT | reset]
        const int right = readoutR.getRight(), y = readoutR.getY() + 2;
        scopeR[2] = { right - 24, y, 24, 20 };
        scopeR[1] = { right - 24 - 3 - 50, y, 50, 20 };
        scopeR[0] = { right - 24 - 3 - 50 - 78, y, 78, 20 };
    }
    {
        // keys are laid out relative to keyboardLowNote() at paint time; here we only build geometry
        keys.clear();
        auto r = keyboardR.withTrimmedTop (32);
        const int whites = kKeyboardOctaves * 7 + 1;
        const float ww = (float) r.getWidth() / (float) whites;
        static const int whiteSemis[] = { 0, 2, 4, 5, 7, 9, 11 };
        static const int blackSemis[] = { 1, 3, 6, 8, 10 };
        static const float blackPos[] = { 1.f, 2.f, 4.f, 5.f, 6.f }; // boundary index between whites
        for (int w = 0; w < whites; ++w)
        {
            const int oct = w / 7, sem = whiteSemis[w % 7];
            keys.push_back ({ oct * 12 + sem, false, juce::Rectangle<float> (r.getX() + w * ww, (float) r.getY(), ww - 1.f, (float) r.getHeight()).toNearestInt() });
        }
        const float bw = ww * 0.62f;
        for (int o = 0; o < kKeyboardOctaves; ++o)
            for (int k = 0; k < 5; ++k)
            {
                const float cx = r.getX() + (o * 7 + blackPos[k]) * ww;
                keys.push_back ({ o * 12 + blackSemis[k], true, juce::Rectangle<float> (cx - bw / 2.f, (float) r.getY(), bw, r.getHeight() * 0.6f).toNearestInt() });
            }
    }

    // roots
    rootRects.clear();
    {
        auto r = rootsR.withTrimmedTop (34);
        const int h = r.getHeight() / 12;
        for (int i = 0; i < 12; ++i) rootRects.push_back ({ r.getX(), r.getY() + i * h, r.getWidth(), h - 3 });
    }

    // chords, grouped by family, 8 per row
    chordRects.assign ((size_t) c8::numChordTypes(), {});
    familyLabels.clear();
    {
        auto area = chordsR.withTrimmedTop (34);
        const int labelW = 64, gap = 4, perRow = 8, rowH = 40;
        const int bw = (area.getWidth() - labelW - gap * perRow) / perRow;
        int y = area.getY();
        for (auto& fam : familyOrder)
        {
            std::vector<int> idx;
            for (int i = 0; i < c8::numChordTypes(); ++i)
                if (fam == c8::chordTypes()[(size_t) i].family) idx.push_back (i);
            const int rows = ((int) idx.size() + perRow - 1) / perRow;
            familyLabels.push_back ({ fam, { area.getX(), y, labelW - 6, rows * rowH - gap } });
            for (size_t k = 0; k < idx.size(); ++k)
            {
                const int row = (int) k / perRow, col = (int) k % perRow;
                chordRects[(size_t) idx[k]] = { area.getX() + labelW + col * (bw + gap), y + row * rowH, bw, rowH - gap };
            }
            y += rows * rowH;
        }
    }

    // sidechain strip: title | MODE dropdown | up to three steppers
    {
        auto r = sidechainR;
        r.removeFromLeft (132);
        auto menuCol = r.removeFromLeft (150);
        scMenuR = { menuCol.getX(), menuCol.getY() + 16, menuCol.getWidth(), 28 };
        r.removeFromLeft (12);
        scHintR = r.withTrimmedTop (16).withHeight (28);
        scAreaR = r;
    }

    // readout: buttons + steppers
    buttons.clear();
    steppers.clear();
    {
        auto r = readoutR.withTrimmedTop (34);
        auto btnRow = juce::Rectangle<int> (r.getX(), r.getY() + 132, r.getWidth(), 34);
        const char* ids[] = { "stack", "clear", "copy", "paste" };
        const char* lbl[] = { "STACK", "CLEAR", "COPY", "PASTE" };
        const char* jps[] = { "重ね", "消去", "複写", "貼付" };
        const int bw = (btnRow.getWidth() - 3 * 5) / 4;
        for (int i = 0; i < 4; ++i)
            buttons.push_back ({ ids[i], lbl[i], juce::String::fromUTF8 (jps[i]), { btnRow.getX() + i * (bw + 5), btnRow.getY(), bw, btnRow.getHeight() } });

        const char* pids[] = { "length", "octave", "velocity", "voicing", "inversion", "channel" };
        const char* plb[]  = { "LENGTH", "OCTAVE", "VELOCITY", "VOICING", "INVERSION", "CHANNEL" };
        const char* pjp[]  = { "小節数", "オクターブ", "強さ", "配置", "転回", "チャンネル" };
        int y = btnRow.getBottom() + 14;
        for (int i = 0; i < 6; ++i)
        {
            if (i == 5)
            {
                // CHANNEL lives at the bottom of the OUTPUT column
                Stepper s;
                s.param = pids[i]; s.label = plb[i]; s.jp = juce::String::fromUTF8 (pjp[i]);
                auto row = juce::Rectangle<int> (outputR.getX() + 4, outputR.getBottom() - 30, outputR.getWidth() - 8, 26);
                s.minus = row.removeFromLeft (22);
                s.plus  = row.removeFromRight (22);
                row.reduce (2, 0);
                s.value = row;
                steppers.push_back (s);
                continue;
            }
            juce::Rectangle<int> row (r.getX(), y, r.getWidth(), 30);
            Stepper s;
            s.param = pids[i]; s.label = plb[i]; s.jp = juce::String::fromUTF8 (pjp[i]);
            s.plus  = row.removeFromRight (30);
            row.removeFromRight (3);
            s.value = row.removeFromRight (78);
            row.removeFromRight (3);
            s.minus = row.removeFromRight (30);
            steppers.push_back (s);
            y += 34;
        }
    }

    // sequence tools in the SEQUENCE header, right-aligned
    {
        auto row = juce::Rectangle<int> (timelineR.getX(), timelineR.getY(), timelineR.getWidth(), 24);
        infoR = row.removeFromRight (24);
        row.removeFromRight (4);
        dragR = row.removeFromRight (112);
        row.removeFromRight (6);
       #if NR_SYNTH
        mp3R = row.removeFromRight (96); row.removeFromRight (5);
        const int w[3] = { 52, 52, 96 };
       #else
        mp3R = {};
        const int w[3] = { 64, 64, 104 };
       #endif
        for (int i = 2; i >= 0; --i) { seqBtnR[i] = row.removeFromRight (w[i]); row.removeFromRight (5); }

        // layers 1 to 4 (number + lamp) and CLEAR LAYER, just right of the SEQUENCE title
        const int lx = timelineR.getX() + 164, ly = timelineR.getY() + 2;
        for (int i = 0; i < c8::kLayers; ++i)
        {
            layerBoxR[i]  = { lx + i * 46, ly, 26, 20 };
            layerLampR[i] = { lx + i * 46 + 27, ly, 16, 20 };
        }
        layerClearR = { lx + c8::kLayers * 46 + 6, ly, 80, 20 };
        linkSettingsR = { layerClearR.getRight() + 8, ly, 106, 20 };
        linkChordsR = { linkSettingsR.getRight() + 5, ly, 94, 20 };
        combineR = { linkChordsR.getRight() + 5, ly, 108, 20 };
    }

    // timeline
    {
        auto r = timelineR.withTrimmedTop (34);
        const int mw = r.getWidth() / c8::kMaxMeasures;
        for (int m = 0; m < c8::kMaxMeasures; ++m)
        {
            auto col = juce::Rectangle<int> (r.getX() + m * mw, r.getY(), mw - 6, r.getHeight());
            auto top = col.removeFromTop (26);
            top.removeFromLeft (40);
            const int dw = top.getWidth() / 3;
            for (int d = 0; d < 3; ++d) divRects[m][d] = { top.getX() + d * dw, top.getY() + 3, dw - 2, top.getHeight() - 6 };
            col.removeFromTop (4);
            measureRects[m] = col;
        }
    }
}

// =====================================================================
void Crimson8Editor::timerCallback()
{
    ++uiTicks;
    // close an undo step about four times a second, but never in the middle of a drag
    if (uiTicks % 8 == 0 && ! juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown()) proc.commitUndoWhenSettled();
    proc.selectedCell.store (selected);
    pollUpdater();
    repaint();
}

void Crimson8Editor::paint (juce::Graphics& g)
{
    const auto pat = proc.getPattern();
    const auto& cell = pat.cells[selected];

    g.fillAll (kBg);
    drawBackdrop (g);
    drawHeader (g);
    drawRoots (g, cell);
    drawChords (g, cell);
    drawSidechain (g);
    drawOutput (g);
    drawReadout (g, pat);
    drawKeyboard (g, cell);
    drawTimeline (g, pat);

   #if NR_DIAG
    {
        juce::String d;
        d << "DIAG  blocks " << (juce::int64) proc.diagBlocks.load() << "  n " << proc.diagSamples.load()
          << "  ch " << proc.diagChannels.load() << "  playhead " << proc.diagHasPlayhead.load()
          << "  midiOut " << (juce::int64) proc.diagEventsOut.load() << "  noteOns " << (juce::int64) proc.diagNoteOns.load()
          << "  ppq " << juce::String (proc.uiPpq.load(), 2) << "  ui " << (juce::int64) uiTicks;
        auto r = juce::Rectangle<int> (0, getHeight() - 18, getWidth(), 18);
        g.setColour (juce::Colours::black); g.fillRect (r);
        g.setColour (juce::Colours::yellow); g.setFont (mono (11.f));
        g.drawText (d, r.reduced (6, 0), juce::Justification::centredLeft);
    }
   #endif

    // scanlines over everything
    g.setColour (juce::Colours::black.withAlpha (0.16f));
    for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
}

void Crimson8Editor::drawBackdrop (juce::Graphics& g)
{
    // faint oversized kanji and a technical grid
    g.setColour (kRed.withAlpha (0.045f));
    g.setFont (jp (300.f));
    g.drawText (juce::String::fromUTF8 ("和音"), getLocalBounds().withTrimmedLeft (520).withTrimmedTop (300), juce::Justification::bottomRight);

    g.setColour (kInk.withAlpha (0.025f));
    for (int x = 0; x < getWidth(); x += 40) g.fillRect (x, 96, 1, getHeight());
    for (int y = 96; y < getHeight(); y += 40) g.fillRect (0, y, getWidth(), 1);

    // vertical katakana down the right edge
    g.setFont (jp (11.f, false));
    g.setColour (kGrey.withAlpha (0.6f));
    const juce::String vert = juce::String::fromUTF8 ("ネオ・レッドライン・和音機関");
    for (int i = 0; i < vert.length(); ++i)
        g.drawText (vert.substring (i, i + 1), getWidth() - 18, 120 + i * 15, 14, 15, juce::Justification::centred);
}

void Crimson8Editor::drawHeader (juce::Graphics& g)
{
    auto r = headerR.toFloat();
    g.setColour (kPanel);
    g.fillRect (r);
    hazard (g, r.withHeight (7.f), kRed, kBg, 9.f);
    g.setColour (kRed);
    g.fillRect (r.getX(), r.getBottom() - 3.f, r.getWidth(), 3.f);

    // wordmark: NEO // REDLINE in plain heavy condensed type
    const auto wordFont = latin (54.f).withExtraKerningFactor (0.03f);
    float x = 24.f;
    auto word = [&] (const juce::String& t, juce::Colour c)
    {
        const float w = (float) juce::GlyphArrangement::getStringWidthInt (wordFont, t);
        g.setColour (c); g.setFont (wordFont);
        g.drawText (t, juce::Rectangle<float> (x, 14.f, w + 4.f, 64.f), juce::Justification::centredLeft);
        x += w;
    };
    word ("NEO", kInk);
    // two slanted red bars for the "//"
    x += 10.f;
    for (int i = 0; i < 2; ++i)
    {
        juce::Path pth;
        const float bx = x + i * 17.f;
        pth.startNewSubPath (bx, 70.f); pth.lineTo (bx + 16.f, 22.f); pth.lineTo (bx + 25.f, 22.f); pth.lineTo (bx + 9.f, 70.f); pth.closeSubPath();
        g.setColour (kRed); g.fillPath (pth);
    }
    x += 52.f;
    const float redX = x;
    word ("REDLINE", kInk);
    g.setColour (kRed);
    g.fillRect (redX, 71.f, x - redX, 4.f);

    const float tx = x + 22.f;
    g.setColour (kRed);
    g.setFont (jp (19.f));
   #if NR_SYNTH
    g.drawText (juce::String::fromUTF8 ("レッドライン・シンセ"), juce::Rectangle<float> (tx, 13.f, 240.f, 26.f), juce::Justification::centredLeft);
    g.setColour (kGrey);
    g.setFont (mono (9.f));
    g.drawText ("REDLINE SYNTH  //  SEQUENCE PRESET", juce::Rectangle<float> (tx, 38.f, 240.f, 13.f), juce::Justification::centredLeft);
    for (int i = 0; i < 2; ++i)
    {
        const auto tr = tabR[i].toFloat();
        const bool on = page == i, hov = hover.kind == HitKind::Tab && hover.a == i;
        g.setColour (on ? kRed : (hov ? kPanel2.brighter (0.25f) : kPanel2));
        g.fillRect (tr);
        if (! on) { g.setColour (kGreyDim); g.drawRect (tr, 1.f); }
        g.setColour (on ? kBg : kInk);
        g.setFont (latin (13.f).withExtraKerningFactor (0.1f));
        g.drawText (i == 0 ? "SEQUENCER" : "SYNTH", tr, juce::Justification::centred);
    }
   #else
    g.drawText (juce::String::fromUTF8 ("ネオ・レッドライン"), juce::Rectangle<float> (tx, 13.f, 240.f, 26.f), juce::Justification::centredLeft);
    g.setColour (kGrey);
    g.setFont (mono (9.f));
    g.drawText ("MIDI CHORD SEQUENCER  //  PRESET", juce::Rectangle<float> (tx, 38.f, 240.f, 13.f), juce::Justification::centredLeft);
   #endif
    drawPresetBar (g);
    for (int i = 0; i < 2; ++i)
    {
        const bool can = (i == 0 ? proc.undoCount() : proc.redoCount()) > 0;
        const bool hov = can && hover.kind == HitKind::Undo && hover.a == i;
        g.setColour (hov ? kPanel2.brighter (0.25f) : kPanel2);
        g.fillRect (undoR[i]);
        g.setColour (kGreyDim);
        g.drawRect (undoR[i], 1);
        g.setColour (can ? kInk : kGreyDim);
        g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
        g.drawText (i == 0 ? "UNDO" : "REDO", undoR[i], juce::Justification::centred);
    }

    // transport status block
    auto st = juce::Rectangle<float> (r.getRight() - 372.f, 18.f, 348.f, 62.f);
    g.setColour (kBg);
    g.fillRect (st);
    brackets (g, st, kRed, 9.f, 2.f);
    const bool playing = proc.uiPlaying.load();
    const bool internal = proc.uiInternal.load();
    const double ppq = proc.uiPpq.load();
    const int tsN = proc.uiTsNum.load(), tsD = proc.uiTsDen.load();
    const double barLen = tsN * 4.0 / juce::jmax (1, tsD);
    const int len = proc.getLength();
    double pos = std::fmod (juce::jmax (0.0, ppq), barLen * len);
    const int bar = (int) (pos / barLen) + 1;
    const int beat = (int) ((pos - (bar - 1) * barLen) / (4.0 / tsD)) + 1;

    auto c1 = st.reduced (12.f, 8.f);
    auto lamp = c1.removeFromLeft (92.f);
    const bool printed = proc.isPrinted() && ! internal;
    const auto takeState = proc.takeState();
    const bool recording = takeState == c8::LiveTake::Recording || (proc.uiRecording.load() && ! printed);
    if (printed)
    {
        // ON TIMELINE: the region on the timeline plays the chords, NEO stays quiet. Click (or edit anything) to wake it.
        const bool hovL = hover.kind == HitKind::Lamp;
        g.setColour (hovL ? kRedHot : kInk);
        g.fillRect (lamp.removeFromTop (24.f));
        g.setColour (kBg);
        g.setFont (latin (11.5f).withExtraKerningFactor (0.06f));
        g.drawText ("ON TIMELINE", lamp.withY (c1.getY()).withHeight (24.f), juce::Justification::centred);
        g.setFont (mono (8.5f));
        g.setColour (hovL ? kRedHot : kRed);
        g.drawText ("CLICK TO PLAY", lamp.withTrimmedTop (4.f), juce::Justification::centred);
    }
    else if (recording)
    {
        g.setColour (kRedHot);
        g.fillRect (lamp.removeFromTop (24.f));
        g.setColour (kBg);
        g.fillEllipse (lamp.getX() + 12.f, c1.getY() + 8.f, 8.f, 8.f);
        g.setFont (latin (16.f).withExtraKerningFactor (0.15f));
        g.drawText ("REC", lamp.withY (c1.getY()).withHeight (24.f).withTrimmedLeft (10.f), juce::Justification::centred);
        g.setFont (jp (11.f));
        g.setColour (kRedHot);
        g.drawText (juce::String::fromUTF8 ("録音中"), lamp.withTrimmedTop (4.f), juce::Justification::centred);
    }
    else
    {
        g.setColour (playing ? kRed : kGreyDim);
        g.fillRect (lamp.removeFromTop (24.f));
        g.setColour (playing ? kBg : kGrey);
        g.setFont (latin (16.f).withExtraKerningFactor (0.15f));
        g.drawText (internal ? "PREVIEW" : (playing ? "PLAY" : "STOP"), lamp.withY (c1.getY()).withHeight (24.f), juce::Justification::centred);
        g.setFont (jp (11.f));
        g.setColour (playing ? kRed : kGrey);
        g.drawText (juce::String::fromUTF8 (internal ? "試聴中" : (playing ? "再生中" : "停止")), lamp.withTrimmedTop (4.f), juce::Justification::centred);
    }

    c1.removeFromLeft (14.f);
    auto col = [&] (juce::Rectangle<float> rr, const juce::String& big, const juce::String& small)
    {
        g.setColour (kInk);
        g.setFont (mono (24.f));
        g.drawText (big, rr.withHeight (30.f), juce::Justification::centredLeft);
        g.setColour (kGrey);
        g.setFont (mono (9.5f));
        g.drawText (small, rr.withTrimmedTop (32.f), juce::Justification::centredLeft);
    };
    if (fileMode)
    {
        // the standalone app has no host: its tempo is set here, with [<] and [>] (Shift: 10 at a time), the mouse wheel, or a double-click to type
        c1.removeFromLeft (90.f);
        const bool hovNum = hover.kind == HitKind::Bpm && hover.a == 0;
        g.setColour (hovNum ? kRedHot : kInk);
        g.setFont (mono (24.f));
        g.drawText (juce::String (proc.getPreviewBpm(), 1), bpmNumR.toFloat(), juce::Justification::centredLeft);
        for (int k = 0; k < 2; ++k)
        {
            const auto br = (k == 0 ? bpmMinusR : bpmPlusR).toFloat();
            const bool hv = hover.kind == HitKind::Bpm && hover.a == (k == 0 ? -1 : 1);
            g.setColour (hv ? kRed : kPanel2);
            g.fillRect (br);
            g.setColour (hv ? kBg : kInk);
            g.setFont (latin (13.f));
            g.drawText (k == 0 ? "<" : ">", br, juce::Justification::centred);
        }
        g.setColour (kGrey);
        g.setFont (mono (9.5f));
        g.drawText ("BPM", juce::Rectangle<float> ((float) bpmMinusR.getRight(), (float) bpmMinusR.getY(), (float) (bpmPlusR.getX() - bpmMinusR.getRight()), 16.f), juce::Justification::centred);
    }
    else
        col (c1.removeFromLeft (90.f), juce::String (proc.uiBpm.load(), 1), "BPM");
    col (c1.removeFromLeft (66.f), juce::String (bar) + "." + juce::String (beat), "BAR.BEAT");
    col (c1, juce::String (tsN) + "/" + juce::String (tsD), "METER");

    // sequence preview button
    const bool seqOn = proc.isSequencePreviewing();
    const auto br = playSeqR.toFloat();
    g.setColour (seqOn ? kRed : (hover.kind == HitKind::PlaySeq ? kPanel2.brighter (0.25f) : kPanel2));
    g.fillRect (br);
    if (! seqOn) { g.setColour (kGreyDim); g.drawRect (br, 1.f); }
    const auto ic = br.withWidth (24.f).reduced (7.f, 8.f);
    g.setColour (seqOn ? kBg : kRed);
    if (seqOn) g.fillRect (ic);
    else { juce::Path tri; tri.addTriangle (ic.getX(), ic.getY(), ic.getX(), ic.getBottom(), ic.getRight(), ic.getCentreY()); g.fillPath (tri); }
    g.setColour (seqOn ? kBg : kInk);
    g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
    g.drawText ("SEQUENCE", br.withTrimmedLeft (24.f).withTrimmedBottom (11.f), juce::Justification::centredLeft);
    g.setFont (mono (8.5f));
    g.setColour (seqOn ? kBg : kGrey);
    g.drawText ("SPACE", br.withTrimmedLeft (24.f).withTrimmedTop (16.f), juce::Justification::centredLeft);

    const bool capturing = takeState == c8::LiveTake::Recording;
    const bool armed = takeState == c8::LiveTake::Armed;
    const bool ready = takeState == c8::LiveTake::Ready || takeState == c8::LiveTake::Full;
    const bool hot = capturing || armed || ready;
    g.setColour (capturing ? kRedHot : (hot ? kRed : (hover.kind == HitKind::Take ? kPanel2.brighter (0.25f) : kPanel2)));
    g.fillRect (takeR);
    if (! hot) { g.setColour (kGreyDim); g.drawRect (takeR, 1); }
    g.setColour (hot ? kBg : kInk);
    g.setFont (latin (11.f).withExtraKerningFactor (0.1f));
    g.drawText (capturing ? "RECORDING" : armed ? "ARMED" : ready ? "TAKE READY" : "REC TAKE",
                takeR.withTrimmedBottom (11), juce::Justification::centred);
    g.setFont (mono (8.f));
    g.drawText (capturing ? "STOP IN LOGIC" : armed ? "PLAY IN LOGIC" : takeState == c8::LiveTake::Full ? "BUFFER FULL"
                         : ready ? "PLACE / SAVE" : takeState == c8::LiveTake::Empty ? "NO NOTES" : "LIVE MIDI",
                takeR.withTrimmedTop (16), juce::Justification::centred);
}

void Crimson8Editor::drawRoots (juce::Graphics& g, const c8::Cell& cell)
{
    sectionHeader (g, rootsR.withHeight (26), "ROOT", juce::String::fromUTF8 ("根音"), "");
    for (int i = 0; i < 12; ++i)
    {
        auto r = rootRects[(size_t) i].toFloat();
        const bool on = cell.root == i;
        const bool hov = hover.kind == HitKind::Root && hover.a == i;
        const bool sharp = juce::String (c8::noteName (i)).contains ("#");
        g.setColour (on ? kRed : (hov ? kPanel2.brighter (0.15f) : (sharp ? kPanel : kPanel2)));
        g.fillRect (r);
        if (! on) { g.setColour (kGreyDim); g.drawRect (r, 1.f); }
        g.setColour (on ? kBg : kInk);
        g.setFont (latin (19.f));
        g.drawText (c8::noteName (i), r.withTrimmedLeft (12.f), juce::Justification::centredLeft);
        g.setFont (jp (10.f, false));
        g.setColour (on ? kBg.withAlpha (0.8f) : kGrey);
        g.drawText (juce::String::fromUTF8 (kRootJp[i]), r.withTrimmedRight (8.f), juce::Justification::centredRight);
    }
    g.setColour (kGrey);
    g.setFont (mono (8.5f));
    g.drawText ("TYPE A-G, SHIFT = #", rootsR.withTop (rootsR.getBottom() - 8).withHeight (16), juce::Justification::centred);
}

void Crimson8Editor::drawChords (juce::Graphics& g, const c8::Cell& cell)
{
    sectionHeader (g, chordsR.withHeight (26), "CHORD", juce::String::fromUTF8 ("和音"),
                   stackMode ? "STACK MODE: CLICK TO ADD / REMOVE" : "CLICK = SET  //  SHIFT-CLICK = STACK");
    for (auto& fl : familyLabels)
    {
        auto r = fl.second.toFloat();
        g.setColour (kRedDim);
        g.fillRect (r.withWidth (3.f));
        g.setColour (kGrey);
        g.setFont (latin (12.f).withExtraKerningFactor (0.15f));
        g.drawText (fl.first, r.withTrimmedLeft (8.f).withHeight (36.f), juce::Justification::centredLeft);
    }
    const int nOn = c8::popcount64 (cell.mask);
    for (int i = 0; i < c8::numChordTypes(); ++i)
    {
        auto r = chordRects[(size_t) i].toFloat();
        const bool on = (cell.mask >> i) & 1;
        const bool hov = hover.kind == HitKind::Chord && hover.a == i;
        g.setColour (on ? kRed : (hov ? kPanel2.brighter (0.2f) : kPanel2));
        g.fillRect (r);
        if (on && nOn > 1)
        {
            // stacked chord: notch in the corner
            juce::Path p; p.addTriangle (r.getRight() - 12.f, r.getY(), r.getRight(), r.getY(), r.getRight(), r.getY() + 12.f);
            g.setColour (kInk); g.fillPath (p);
        }
        if (! on) { g.setColour (kGreyDim); g.drawRect (r, 1.f); }
        g.setColour (on ? kBg : kInk);
        g.setFont (latin (15.f));
        const juce::String label = (cell.root >= 0 ? juce::String (c8::noteName (cell.root)) : juce::String()) + c8::chordTypes()[(size_t) i].name;
        g.drawFittedText (label, r.reduced (4.f, 0.f).toNearestInt(), juce::Justification::centred, 1, 0.7f);
    }
}

void Crimson8Editor::drawReadout (juce::Graphics& g, const c8::Pattern& pat)
{
    sectionHeader (g, readoutR.withHeight (26), "SLOT", juce::String::fromUTF8 ("選択"), "");
    {
        // APPLY TO: do OCTAVE / VELOCITY / VOICING / INVERSION edit the whole sequence or just this slot?
        const auto& sc = pat.cells[selected];
        g.setColour (kGrey);
        g.setFont (mono (8.5f));
        g.drawText ("APPLY TO", scopeR[0].withX (scopeR[0].getX() - 52).withWidth (48), juce::Justification::centredRight);
        const char* lbl[] = { "SEQUENCE", "SLOT", "" };
        for (int i = 0; i < 3; ++i)
        {
            auto br = scopeR[i].toFloat();
            const bool on = i < 2 && (i == 1) == slotScope;
            const bool can = i < 2 || sc.hasOverrides();
            const bool hov = hover.kind == HitKind::SlotOct && hover.a == i && can;
            g.setColour (on ? kRed : (hov ? kPanel2.brighter (0.25f) : kPanel2));
            g.fillRect (br);
            if (i < 2)
            {
                g.setColour (on ? kBg : kInk);
                g.setFont (latin (11.f).withExtraKerningFactor (0.1f));
                g.drawText (lbl[i], br, juce::Justification::centred);
            }
            else
            {
                // reset: a small circular arrow, live only when the slot has its own settings
                juce::Path arc;
                const float cx = br.getCentreX(), cy = br.getCentreY(), rr = 5.f;
                arc.addCentredArc (cx, cy, rr, rr, 0.f, 0.6f, 5.6f, true);
                g.setColour (can ? (hov ? kRedHot : kInk) : kGreyDim);
                g.strokePath (arc, juce::PathStrokeType (1.6f));
                juce::Path tip;
                const float ax = cx + rr * std::sin (0.6f), ay = cy - rr * std::cos (0.6f);
                tip.addTriangle (ax - 3.f, ay - 3.5f, ax + 3.5f, ay - 0.5f, ax - 1.f, ay + 3.f);
                g.fillPath (tip);
            }
        }
    }
    auto r = readoutR.withTrimmedTop (34).toFloat();
    const auto& cell = pat.cells[selected];
    const int m = selected / 4, q = selected % 4, div = pat.division[m];
    const int slotNo = q / (4 / div) + 1;

    auto box = r.removeFromTop (124.f);
    g.setColour (kPanel);
    g.fillRect (box);
    brackets (g, box, kRed, 12.f, 2.f);
    auto in = box.reduced (14.f, 10.f);
    g.setColour (kGrey);
    g.setFont (mono (11.f));
    juce::String where = "BAR " + juce::String (m + 1) + "  /  " + divLabel (div) + " NOTE";
    if (div > 1) where << "  #" << slotNo;
    if (m >= proc.getLength()) where << "   [OUTSIDE LOOP]";
    g.drawText (where, in.removeFromTop (16.f), juce::Justification::centredLeft);

    juce::String name = c8::chordName (cell.root, cell.mask, cell.addMask, cell.remMask);
    if (cell.octShift != 0 && ! cell.isRest()) name << "  " << (cell.octShift > 0 ? "OCT+" : "OCT") << cell.octShift;
    g.setColour (cell.isRest() ? kGrey : kInk);
    g.setFont (latin (34.f));
    g.drawFittedText (name, in.removeFromTop (46.f).toNearestInt(), juce::Justification::centredLeft, 1, 0.5f);

    juce::String notes;
    auto s = proc.currentSettings();
    for (int n : cell.notes (s)) notes << c8::midiNoteName (n) << "  ";
    g.setColour (kRed);
    g.setFont (mono (13.f));
    g.drawFittedText (notes.isEmpty() ? juce::String ("-- no notes --") : notes.trim(), in.removeFromTop (22.f).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
    g.setColour (kGrey);
    g.setFont (jp (10.f, false));
    g.drawText (juce::String::fromUTF8 ("右クリックで消去 / RIGHT-CLICK A SLOT TO CLEAR"), in, juce::Justification::bottomLeft);

    for (auto& b : buttons)
    {
        auto br = b.r.toFloat();
        const bool active = (b.id == "stack" && stackMode);
        const bool disabled = (b.id == "paste" && ! hasClip);
        const bool hov = hover.kind == HitKind::Button && buttons[(size_t) hover.a].id == b.id;
        g.setColour (active ? kRed : (hov ? kPanel2.brighter (0.2f) : kPanel2));
        g.fillRect (br);
        if (! active) { g.setColour (kGreyDim); g.drawRect (br, 1.f); }
        g.setColour (active ? kBg : (disabled ? kGreyDim : kInk));
        g.setFont (latin (13.f).withExtraKerningFactor (0.1f));
        g.drawText (b.label, br.withTrimmedBottom (11.f), juce::Justification::centredBottom);
        g.setFont (jp (9.f, false));
        g.setColour (active ? kBg.withAlpha (0.8f) : kGrey);
        g.drawText (b.jp, br.withTrimmedTop (19.f), juce::Justification::centred);
    }

    for (auto& st : steppers)
    {
        if (st.param == "channel")
        {
            // compact: label above, [-] n [+]
            g.setColour (kInk);
            g.setFont (latin (10.f).withExtraKerningFactor (0.1f));
            g.drawText ("CHANNEL", st.value.withY (st.value.getY() - 16).withHeight (14).expanded (30, 0), juce::Justification::centred);
            g.setColour (kBg); g.fillRect (st.value.toFloat());
            g.setColour (kRedDim); g.drawRect (st.value.toFloat(), 1.f);
            g.setColour (slotScope ? kGrey : kInk); g.setFont (mono (12.f));
            g.drawText (proc.params.getParameter ("channel")->getCurrentValueAsText(), st.value, juce::Justification::centred);
            for (int k = 0; k < 2; ++k)
            {
                auto br = (k == 0 ? st.minus : st.plus).toFloat();
                const bool hov = hover.kind == HitKind::Step && &steppers[(size_t) hover.a] == &st && hover.b == (k == 0 ? -1 : 1);
                g.setColour (hov ? kRed : kPanel2); g.fillRect (br);
                g.setColour (hov ? kBg : kInk); g.setFont (latin (15.f));
                g.drawText (k == 0 ? "-" : "+", br, juce::Justification::centred);
            }
            continue;
        }
        auto row = juce::Rectangle<float> (readoutR.getX(), (float) st.value.getY(), (float) (st.minus.getX() - readoutR.getX()), 30.f);
        g.setColour (kInk);
        g.setFont (latin (13.f).withExtraKerningFactor (0.1f));
        g.drawText (st.label, row.withTrimmedLeft (2.f), juce::Justification::centredLeft);
        const int lw = juce::GlyphArrangement::getStringWidthInt (latin (13.f).withExtraKerningFactor (0.1f), st.label);
        g.setColour (kRed);
        g.setFont (jp (10.f));
        g.drawText (st.jp, row.withTrimmedLeft ((float) lw + 10.f), juce::Justification::centredLeft);

        auto* prm = proc.params.getParameter (paramFor (st.param));
        juce::String val = prm->getCurrentValueAsText();
        if (st.param == "octave") val = "C" + val;
        if (st.param == "length") val << (val == "1" ? " BAR" : " BARS");
        const bool slotParam = slotScope && isSlotParam (st.param);
        bool overridden = false;
        if (slotParam) val = slotValueText (st.param, pat.cells[selected], overridden);
        const bool dimmed = slotScope && ! slotParam;          // length / channel always apply to the whole sequence
        g.setColour (kBg);
        g.fillRect (st.value.toFloat());
        g.setColour (slotParam ? kRed : kRedDim);
        g.drawRect (st.value.toFloat(), slotParam ? 1.5f : 1.f);
        if (slotParam)
        {
            // a small SLOT tag so it's obvious which slot this edits; hot when the slot has its own value
            auto tag = st.value.toFloat().withWidth (30.f).withHeight (11.f).translated (2.f, 2.f);
            g.setColour (overridden ? kRedHot : kRedDim);
            g.fillRect (tag);
            g.setColour (kBg);
            g.setFont (mono (7.5f));
            g.drawText ("SLOT", tag, juce::Justification::centred);
        }
        if (! slotParam && ! proc.isSettingsLinked() && isSlotParam (st.param))
        {
            // settings are per layer: say which layer this value belongs to
            auto tag = st.value.toFloat().withWidth (44.f).withHeight (11.f).translated (2.f, 2.f);
            g.setColour (kRedDim);
            g.fillRect (tag);
            g.setColour (kBg);
            g.setFont (mono (7.5f));
            g.drawText ("LAYER " + juce::String (proc.activeLayer.load() + 1), tag, juce::Justification::centred);
        }
        g.setColour (overridden ? kRedHot : (dimmed ? kGrey : kInk));
        g.setFont (mono (13.f));
        g.drawText (val.toUpperCase(), st.value, juce::Justification::centred);
        for (int k = 0; k < 2; ++k)
        {
            auto br = (k == 0 ? st.minus : st.plus).toFloat();
            const bool hov = hover.kind == HitKind::Step && &steppers[(size_t) hover.a] == &st && hover.b == (k == 0 ? -1 : 1);
            g.setColour (hov ? kRed : kPanel2);
            g.fillRect (br);
            g.setColour (hov ? kBg : kInk);
            g.setFont (latin (18.f));
            g.drawText (k == 0 ? "-" : "+", br, juce::Justification::centred);
        }
    }
}

void Crimson8Editor::drawTimeline (juce::Graphics& g, const c8::Pattern& pat)
{
    sectionHeader (g, timelineR.withHeight (26), "SEQUENCE", juce::String::fromUTF8 ("シーケンス"), "");
    drawSequenceTools (g);
    const int len = proc.getLength();
    struct DrawIconsLater { Crimson8Editor& e; juce::Graphics& g; const c8::Pattern& p; ~DrawIconsLater() { e.drawTransitionIcons (g, p); } } later { *this, g, pat };
    const int playingCell = proc.uiPlaying.load() ? proc.uiPlayingCell.load() : -1;

    for (int m = 0; m < c8::kMaxMeasures; ++m)
    {
        const bool inLoop = m < len;
        auto mr = measureRects[m].toFloat();
        // bar number
        auto numR = juce::Rectangle<float> (mr.getX(), (float) divRects[m][0].getY() - 3.f, 38.f, 26.f);
        g.setColour (inLoop ? kRed : kGreyDim);
        g.fillRect (numR);
        g.setColour (kBg);
        g.setFont (latin (17.f));
        g.drawText (juce::String (m + 1).paddedLeft ('0', 2), numR, juce::Justification::centred);

        for (int d = 0; d < 3; ++d)
        {
            const int dv = d == 0 ? 1 : (d == 1 ? 2 : 4);
            auto dr = divRects[m][d].toFloat();
            const bool on = pat.division[m] == dv;
            const bool hov = hover.kind == HitKind::Division && hover.a == m && hover.b == dv;
            g.setColour (on ? kInk : (hov ? kPanel2.brighter (0.2f) : kPanel2));
            g.fillRect (dr);
            g.setColour (on ? kBg : kGrey);
            g.setFont (mono (11.f));
            g.drawText (divLabel (dv), dr, juce::Justification::centred);
        }

        // slots
        const int div = pat.division[m];
        const float sw = mr.getWidth() / div;
        for (int s = 0; s < div; ++s)
        {
            const int ci = m * 4 + s * (4 / div);
            const auto& c = pat.cells[ci];
            auto sr = juce::Rectangle<float> (mr.getX() + s * sw, mr.getY(), sw - (s < div - 1 ? 3.f : 0.f), mr.getHeight());
            const bool sel = ci == selected;
            const bool play = ci == playingCell;
            const bool hov = hover.kind == HitKind::Cell && hover.a == ci;
            g.setColour (sel ? kRed : (c.isRest() ? kPanel : kPanel2.brighter (hov ? 0.2f : 0.05f)));
            g.fillRect (sr);
            if (! inLoop)
            {
                hazard (g, sr, kBg.withAlpha (0.65f), juce::Colours::transparentBlack, 5.f);
            }
            if (play)
            {
                g.setColour (kInk);
                g.drawRect (sr, 3.f);
                g.fillRect (sr.getX(), sr.getBottom() - 8.f, sr.getWidth(), 8.f);
            }
            else if (! sel)
            {
                g.setColour (kGreyDim);
                g.drawRect (sr, 1.f);
            }

            // text: root big, chord types below (stacked types on separate lines)
            const bool narrow = div == 4;
            auto tr = sr.reduced (narrow ? 4.f : 6.f, 7.f);
            if (c.isRest())
            {
                g.setColour (sel ? kBg : kGreyDim);
                g.setFont (latin (narrow ? 11.f : 13.f).withExtraKerningFactor (0.12f));
                g.drawText (narrow ? "-" : "REST", tr, juce::Justification::centred);
            }
            else
            {
                // bottom tags: octave shift, keyboard edits, and the slot's own velocity / voicing / inversion
                juce::String tag;
                if (c.octShift) tag << (c.octShift > 0 ? "+" : "") << c.octShift << (narrow ? "" : " OCT");
                if (c.addMask || c.remMask) tag << (tag.isEmpty() ? "" : " ") << (narrow ? "*" : "EDIT");
                if (c.vel > 0 || c.voicing >= 0 || c.inversion >= 0 || c.hasScOverride()) tag << (tag.isEmpty() ? "" : " ") << (narrow ? "S" : "SET");
                if (tag.isNotEmpty())
                {
                    auto tagR = tr.removeFromBottom (14.f);
                    g.setColour (sel ? kBg : kInk);
                    g.fillRect (tagR.withWidth ((float) juce::GlyphArrangement::getStringWidthInt (mono (9.f), tag) + 8.f));
                    g.setColour (sel ? kRed : kBg);
                    g.setFont (mono (9.f));
                    g.drawText (tag, tagR.withTrimmedLeft (4.f), juce::Justification::centredLeft);
                }
                g.setColour (sel ? kBg : kInk);
                g.setFont (latin (narrow ? 19.f : 28.f));
                g.drawText (c8::noteName (c.root), tr.removeFromTop (narrow ? 24.f : 34.f), juce::Justification::centredLeft);
                const float lineH = narrow ? 13.f : 18.f;
                g.setFont (latin (narrow ? 10.5f : 14.f, false));
                g.setColour (sel ? kBg : kRed);
                if (c.mask == 0) g.drawText ("custom", tr.removeFromTop (lineH), juce::Justification::centredLeft);
                bool first = true;
                for (int i = 0; i < c8::numChordTypes() && tr.getHeight() >= lineH; ++i)
                    if ((c.mask >> i) & 1)
                    {
                        g.drawFittedText ((first ? "" : "+") + juce::String (c8::chordTypes()[(size_t) i].name),
                                          tr.removeFromTop (lineH).toNearestInt(), juce::Justification::centredLeft, 1, 0.55f);
                        first = false;
                    }
            }
        }
    }

    // the layer being edited is switched off: show it dimmed, so it is clear it isn't heard
    if (! proc.isLayerOn (proc.activeLayer.load()))
    {
        for (int m = 0; m < c8::kMaxMeasures; ++m)
        {
            g.setColour (kBg.withAlpha (0.6f));
            g.fillRect (measureRects[m]);
        }
        g.setColour (kInk);
        g.setFont (latin (22.f).withExtraKerningFactor (0.15f));
        g.drawText ("LAYER " + juce::String (proc.activeLayer.load() + 1) + " IS OFF", timelineR.withTrimmedTop (34 + 30).withHeight (60), juce::Justification::centred);
    }

    // playhead line
    if (proc.uiPlaying.load())
    {
        const int tsN = proc.uiTsNum.load(), tsD = proc.uiTsDen.load();
        const double barLen = tsN * 4.0 / juce::jmax (1, tsD);
        double pos = std::fmod (juce::jmax (0.0, proc.uiPpq.load()), barLen * len);
        const int m = juce::jlimit (0, c8::kMaxMeasures - 1, (int) (pos / barLen));
        const double frac = (pos - m * barLen) / barLen;
        auto mr = measureRects[m].toFloat();
        const float x = mr.getX() + (float) frac * mr.getWidth();
        g.setColour (kInk);
        g.fillRect (x - 1.f, mr.getY() - 4.f, 2.f, mr.getHeight() + 8.f);
    }
}

// =====================================================================
Crimson8Editor::Hit Crimson8Editor::hitTest (juce::Point<int> p) const
{
    if (fileMode)
    {
        if (hasUpdater() && updateR.contains (p)) return { HitKind::Update, 0, 0 };
        if (bpmMinusR.contains (p)) return { HitKind::Bpm, -1, 0 };
        if (bpmPlusR.contains (p))  return { HitKind::Bpm, 1, 0 };
        if (bpmNumR.contains (p))   return { HitKind::Bpm, 0, 0 };
    }
    if (playSeqR.contains (p))   return { HitKind::PlaySeq, 0, 0 };
    for (int i = 0; i < 2; ++i) if (undoR[i].contains (p)) return { HitKind::Undo, i, 0 };
    if (takeR.contains (p)) return { HitKind::Take, 0, 0 };
   #if NR_SYNTH
    for (int i = 0; i < 2; ++i) if (tabR[i].contains (p)) return { HitKind::Tab, i, 0 };
   #endif
    if (lampR.contains (p) && proc.isPrinted()) return { HitKind::Lamp, 0, 0 };
    if (presetPrevR.contains (p)) return { HitKind::PresetPrev, 0, 0 };
    if (presetNextR.contains (p)) return { HitKind::PresetNext, 0, 0 };
    if (presetNameR.contains (p)) return { HitKind::PresetMenu, 0, 0 };
    if (infoR.contains (p) && ! fileMode) return { HitKind::DropInfo, 0, 0 };
    if (levelModeR.contains (p)) return { HitKind::LevelMode, 0, 0 };
    for (int i = 0; i < 2; ++i) if (faderR[i].expanded (14, 8).contains (p)) return { HitKind::Fader, i, 0 };
    for (int i = 0; i < c8::kLayers; ++i)
    {
        if (layerBoxR[i].contains (p))  return { HitKind::Layer, i, 0 };
        if (layerLampR[i].contains (p)) return { HitKind::LayerLamp, i, 0 };
    }
    if (layerClearR.contains (p)) return { HitKind::LayerClear, 0, 0 };
    if (linkSettingsR.contains (p)) return { HitKind::LinkSettings, 0, 0 };
    if (linkChordsR.contains (p)) return { HitKind::LinkChords, 0, 0 };
    if (combineR.contains (p)) return { HitKind::Combine, 0, 0 };
    if (! mp3R.isEmpty() && mp3R.contains (p)) return { HitKind::Mp3, 0, 0 };
    if (dragR.contains (p)) return fileMode ? Hit { HitKind::SeqFile, 3, 0 } : Hit { HitKind::DragMidi, 0, 0 };
    for (int i = 0; i < 3; ++i) if (seqBtnR[i].contains (p)) return { HitKind::SeqFile, i, 0 };
    for (int i = 0; i < 12; ++i) if (rootRects[(size_t) i].contains (p)) return { HitKind::Root, i, 0 };
    for (int i = 0; i < (int) chordRects.size(); ++i) if (chordRects[(size_t) i].contains (p)) return { HitKind::Chord, i, 0 };
    const auto pat = proc.getPattern();
    for (const auto& ic : transitionIcons (pat))
        if (ic.centre.getDistanceFrom (p.toFloat()) <= 10.f) return { HitKind::Transition, ic.cell, 0 };
    for (int m = 0; m < c8::kMaxMeasures; ++m)
    {
        for (int d = 0; d < 3; ++d) if (divRects[m][d].contains (p)) return { HitKind::Division, m, d == 0 ? 1 : (d == 1 ? 2 : 4) };
        if (measureRects[m].contains (p))
        {
            const int div = pat.division[m];
            int s = (int) ((p.x - measureRects[m].getX()) * div / measureRects[m].getWidth());
            s = juce::jlimit (0, div - 1, s);
            return { HitKind::Cell, m * 4 + s * (4 / div), 0 };
        }
    }
    for (int i = 0; i < (int) buttons.size(); ++i) if (buttons[(size_t) i].r.contains (p)) return { HitKind::Button, i, 0 };
   #if NR_SYNTH
    for (int i = 0; i < 2; ++i) if (keyModeR[i].contains (p)) return { HitKind::KeyMode, i, 0 };
   #endif
    for (int i = (int) keys.size() - 1; i >= 0; --i) if (keys[(size_t) i].r.contains (p)) return { HitKind::Key, keyboardLowNote() + keys[(size_t) i].note, 0 };
    for (int i = 0; i < 3; ++i) if (scopeR[i].contains (p)) return { HitKind::SlotOct, i, 0 };
    if (scMenuR.contains (p)) return { HitKind::ScMenu, 0, 0 };
    {
        const auto ctl = sidechainControls();
        for (int i = 0; i < (int) ctl.size(); ++i)
        {
            const auto c = scCol (i, (int) ctl.size() > 3 ? 4 : 3);
            if (c.minus.contains (p)) return { HitKind::ScStep, i, -1 };
            if (c.plus.contains (p))  return { HitKind::ScStep, i, 1 };
        }
    }
    for (int i = 0; i < (int) steppers.size(); ++i)
    {
        if (steppers[(size_t) i].minus.contains (p)) return { HitKind::Step, i, -1 };
        if (steppers[(size_t) i].plus.contains (p))  return { HitKind::Step, i, 1 };
    }
    return {};
}

void Crimson8Editor::mouseMove (const juce::MouseEvent& e)
{
    auto h = hitTest (e.getPosition());
    if (h.kind != hover.kind || h.a != hover.a || h.b != hover.b) { hover = h; repaint(); }
    setMouseCursor (h.kind == HitKind::None ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
}

void Crimson8Editor::mouseExit (const juce::MouseEvent&) { hover = {}; repaint(); }

void Crimson8Editor::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    proc.commitUndo();   // the previous action is finished; this click starts a new one
    const auto h = hitTest (e.getPosition());
    switch (h.kind)
    {
        case HitKind::PlaySeq: proc.toggleSequencePreview(); break;
        case HitKind::Undo: undoStep (h.a == 0); break;
        case HitKind::Update: clickUpdate(); break;
        case HitKind::Bpm: if (h.a != 0) nudgeBpm (h.a * (e.mods.isShiftDown() ? 10.0 : 1.0)); break;
        case HitKind::Take: clickTake(); break;
        case HitKind::Tab:
           #if NR_SYNTH
            showSynthPage (h.a == 1);
           #endif
            break;
        case HitKind::Root:  applyRoot (h.a); break;
        case HitKind::Chord: applyChord (h.a, stackMode || e.mods.isShiftDown() || e.mods.isCommandDown()); break;
        case HitKind::Cell:
        {
            selected = h.a;
            proc.selectedCell.store (selected);
            if (e.mods.isPopupMenu())
            {
                auto p = proc.getPattern();
                p.cells[selected] = {};
                editPattern (p);
            }
            else proc.previewSlot (selected);
            break;
        }
        case HitKind::Division: setDivision (h.a, h.b); break;
        case HitKind::Button:
        {
            const auto id = buttons[(size_t) h.a].id;
            auto p = proc.getPattern();
            if (id == "stack") stackMode = ! stackMode;
            else if (id == "clear") { p.cells[selected] = {}; editPattern (p); }
            else if (id == "copy")  { clip = p.cells[selected]; hasClip = true; }
            else if (id == "paste" && hasClip) { p.cells[selected] = clip; editPattern (p); }
            break;
        }
        case HitKind::Step:
            wake();
        {
            const auto& id = steppers[(size_t) h.a].param;
            if (slotScope && isSlotParam (id))
            {
                if (e.mods.isPopupMenu()) resetSlotField (id);   // right-click: this setting follows the sequence again
                else stepSlot (id, h.b);
            }
            else step (id, h.b);
            break;
        }
        case HitKind::ScMenu:
            if (slotScope) { if (e.mods.isPopupMenu()) resetSlotSidechain (0); else showSlotSidechainMenu(); }
            else showSidechainMenu();
            break;
        case HitKind::DropInfo: showDropInfo(); break;
        case HitKind::LevelMode:
        {
            // VEL -> CC7 -> CC11 -> VEL (right-click goes backwards)
            auto* prm = proc.params.getParameter ("levelMode");
            const int cur = (int) proc.params.getRawParameterValue ("levelMode")->load();
            const int nxt = (cur + (e.mods.isPopupMenu() ? 2 : 1)) % 3;
            prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) nxt)); prm->endChangeGesture();
            const char* tips[] = { "LEVEL VIA VELOCITY - WORKS WITH ANY VELOCITY-SENSITIVE SOUND",
                                   "LEVEL VIA CC7 VOLUME - ONLY IF THE INSTRUMENT RESPONDS TO CC7",
                                   "LEVEL VIA CC11 EXPRESSION - ONLY IF THE INSTRUMENT RESPONDS TO CC11" };
            say (tips[nxt]);
            repaint();
            break;
        }
        case HitKind::Fader:
        {
            auto* prm = proc.params.getParameter (h.a == 0 ? "mix" : "level");
            if (e.getNumberOfClicks() >= 2 || e.mods.isAltDown())
            {
                // double-click (or option-click) resets: MIX to 50 (both), LEVEL to 100
                prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->getDefaultValue()); prm->endChangeGesture();
                break;
            }
            draggingFader = h.a;
            prm->beginChangeGesture();
            setFaderFromY (h.a, e.getPosition().y);
            break;
        }
        case HitKind::Transition:
            if (e.getNumberOfClicks() < 2) say ("DOUBLE-CLICK A DIAMOND TO SET THE TRANSITION INTO THAT SLOT");
            break;
        case HitKind::Lamp: proc.setPrinted (false); say ("CHORDS ON  //  NEO // REDLINE IS PLAYING THE SEQUENCE AGAIN"); break;
        case HitKind::PresetPrev: stepPreset (-1); break;
        case HitKind::PresetNext: stepPreset (1); break;
        case HitKind::PresetMenu: showPresetMenu(); break;
        case HitKind::SeqFile:
            if (h.a == 0) saveSequenceAs();
            else if (h.a == 1) showPresetMenu();
            else if (h.a == 3) importMidiFrom();
            else exportMidiAs();
            break;
        case HitKind::Layer: clickLayer (h.a); break;
        case HitKind::LayerLamp: clickLayerLamp (h.a); break;
        case HitKind::LayerClear: clickLayerClear(); break;
        case HitKind::LinkSettings: clickLinkSettings(); break;
        case HitKind::LinkChords: clickLinkChords(); break;
        case HitKind::Combine: clickCombine(); break;
        case HitKind::Mp3: showMp3Menu(); break;
        case HitKind::DragMidi:
        {
            dragFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                           .getChildFile ("NEO REDLINE").getChildFile (sequenceTitle() + ".mid");
            dragFile.getParentDirectory().createDirectory();
            dragArmed = proc.exportMidi (dragFile);
            if (! dragArmed) say ("COULD NOT WRITE THE MIDI FILE");
            break;
        }
        case HitKind::ScStep:
            wake();
        {
            const auto ctl = sidechainControls();
            if (h.a >= (int) ctl.size()) break;
            const juce::String param = ctl[(size_t) h.a].param;
            if (param == "arpVar" || param == "arpRoll") step (param, h.b);   // these belong to the layer, in either scope
            else if (slotScope && (param == "scRate" || param == "scGate" || param == "arpOct"))
            {
                if (e.mods.isPopupMenu()) resetSlotSidechain (param == "scRate" ? 1 : param == "scGate" ? 2 : 3);   // right-click: back to the layer's value
                else stepSlotSidechain (param, h.b);
            }
            else if (! slotScope) step (param, h.b);
            break;
        }
        case HitKind::Key:
           #if NR_SYNTH
            if (keysPlay) { startTestNote (h.a); break; }
           #endif
            toggleKey (h.a);
            break;
        case HitKind::KeyMode:
           #if NR_SYNTH
            stopTestNote();
            keysPlay = h.a == 0;
           #endif
            break;
        case HitKind::SlotOct:
            if (h.a == 0) slotScope = false;
            else if (h.a == 1) slotScope = true;
            else
            {
                auto p = proc.getPattern();
                p.cells[selected].clearOverrides();
                editPattern (p);
                say ("SLOT RESET  //  IT FOLLOWS THE SEQUENCE AGAIN");
            }
            break;
        case HitKind::None: break;
    }
    repaint();
}

void Crimson8Editor::mouseDrag (const juce::MouseEvent& e)
{
   #if NR_SYNTH
    if (heldTestNote >= 0)
    {
        // sliding across the keys plays each one in turn
        const auto h = hitTest (e.getPosition());
        if (h.kind == HitKind::Key && h.a != heldTestNote) startTestNote (h.a);
        return;
    }
   #endif
    if (draggingFader >= 0) { setFaderFromY (draggingFader, e.getPosition().y); return; }
    if (! dragArmed || e.getDistanceFromDragStart() < 5) return;
    dragArmed = false;
    // the region will play the chords from now on: stop generating so they don't double or loop on
    proc.setPrinted (true);
    say ("DROPPED  //  ON TIMELINE - THE REGION PLAYS THE CHORDS NOW. EDIT ANYTHING TO WAKE NEO");
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ dragFile.getFullPathName() }, false, this);
}

void Crimson8Editor::mouseUp (const juce::MouseEvent&)
{
   #if NR_SYNTH
    if (heldTestNote >= 0) { stopTestNote(); repaint(); return; }
   #endif
    if (draggingFader >= 0)
    {
        proc.params.getParameter (draggingFader == 0 ? "mix" : "level")->endChangeGesture();
        draggingFader = -1;
        return;
    }
    // DROP MIDI clicked (not dragged): the helper places it at the playhead on the selected track
    if (! dragArmed) return;
    dragArmed = false;
    if (dropViaHelper())
    {
        proc.setPrinted (true);
        say ("DROPPING AT THE PLAYHEAD  //  NEO GOES QUIET WHILE THE REGION PLAYS");
    }
    else say ("ONE-CLICK DROP NEEDS NEO REDLINE HELPER  //  OR DRAG THIS ONTO A TRACK");
}

bool Crimson8Editor::dropViaHelper()
{
    return sendToHelper (proc.renderMidi(), proc.getLength(), sequenceTitle());
}

bool Crimson8Editor::sendToHelper (const juce::MidiFile& midi, int bars, const juce::String& title)
{
    juce::MemoryOutputStream mo;
    if (! midi.writeTo (mo, 1)) return false;
    auto b64 = juce::Base64::toBase64 (mo.getData(), mo.getDataSize())
                   .replaceCharacter ('+', '-').replaceCharacter ('/', '_').removeCharacters ("=");
    const juce::String url = "neoredline://drop?len=" + juce::String (bars)
                            + "&name=" + juce::URL::addEscapeChars (title, true)
                            + "&midi=" + b64;
    return juce::URL (url).launchInDefaultBrowser();
}

void Crimson8Editor::armTake()
{
    if (proc.armTake()) say ("TAKE ARMED  //  START LOGIC'S TRANSPORT, THEN STOP TO FINISH");
    else say ("STOP LOGIC BEFORE ARMING A TAKE");
}

void Crimson8Editor::clickTake()
{
    using Take = c8::LiveTake;
    switch (proc.takeState())
    {
        case Take::Armed: proc.cancelTake(); say ("TAKE DISARMED"); return;
        case Take::Recording: say ("STOP LOGIC TO FINISH THIS TAKE"); return;
        case Take::Idle:
        case Take::Empty: armTake(); return;
        case Take::Ready:
        case Take::Full: break;
    }
    juce::PopupMenu menu;
    menu.setLookAndFeel (menuLook.get());
   #if JUCE_MAC
    if (! fileMode) menu.addItem (1, "Place take on selected Logic track", ! proc.uiHostPlaying.load());
   #endif
    menu.addItem (2, "Save take as MIDI file...");
    menu.addItem (3, "Arm new take (replace this take)", ! proc.uiHostPlaying.load());
    menu.addSeparator();
    menu.addItem (4, "Standby for timeline playback", ! proc.isPrinted());
    menu.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (takeR)).withParentComponent (this)),
                        [safe = juce::Component::SafePointer<Crimson8Editor> (this)] (int result)
                        {
                            if (! safe) return;
                            if (result == 1)
                            {
                                if (safe->proc.uiHostPlaying.load()) { safe->say ("STOP LOGIC BEFORE PLACING A TAKE"); return; }
                                const auto midi = safe->proc.renderTake();
                                juce::MemoryOutputStream sizeCheck;
                                if (midi.getNumTracks() == 0) return;
                                if (! midi.writeTo (sizeCheck, 1) || sizeCheck.getDataSize() > 24000
                                    || ! safe->sendToHelper (midi, safe->proc.takeBars(), "NEO REDLINE Take " + juce::Time::getCurrentTime().formatted ("%H%M%S")))
                                    safe->saveTakeAs();
                                else
                                    safe->say ("AFTER PLACEMENT, CHOOSE STANDBY IN THE TAKE MENU");
                            }
                            else if (result == 2) safe->saveTakeAs();
                            else if (result == 3) safe->armTake();
                            else if (result == 4) safe->proc.setPrinted (true);
                        });
}

void Crimson8Editor::saveTakeAs()
{
    auto midi = proc.renderTake();
    if (midi.getNumTracks() == 0) return;
    chooser = std::make_unique<juce::FileChooser> ("Save NEO's live take", userFolder ("Takes").getChildFile ("NEO REDLINE Take.mid"), "*.mid");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                            | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe = juce::Component::SafePointer<Crimson8Editor> (this), midi = std::move (midi)] (const juce::FileChooser& fc)
                          {
                              if (! safe || fc.getResult() == juce::File()) return;
                              const auto file = fc.getResult().withFileExtension ("mid");
                              juce::TemporaryFile tmp (file);
                              bool written = false;
                              {
                                  juce::FileOutputStream stream (tmp.getFile());
                                  written = stream.openedOk() && midi.writeTo (stream, 1);
                                  stream.flush();
                                  written = written && stream.getStatus().wasOk();
                              }
                              safe->say (written && tmp.overwriteTargetFileWithTemporary() ? "LIVE TAKE SAVED" : "COULD NOT SAVE THE TAKE");
                          });
}

void Crimson8Editor::applyRoot (int root)
{
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    c.root = root;
    if (c.mask == 0 && c.addMask == 0) c.mask = lastMask ? lastMask : 1;
    lastRoot = root;
    editPattern (p);
}

void Crimson8Editor::applyChord (int type, bool stack)
{
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    const uint64_t b = uint64_t (1) << type;
    if (c.root < 0) c.root = lastRoot;
    if (stack)
    {
        c.mask ^= b;
        if (c.mask == 0) c.mask = b; // keep at least one type when un-stacking the last
    }
    else { c.mask = b; c.addMask = 0; c.remMask = 0; } // a plain click starts a fresh chord
    lastMask = c.mask;
    editPattern (p);
}

void Crimson8Editor::setDivision (int m, int div)
{
    auto p = proc.getPattern();
    const int old = p.division[m];
    if (old == div) return;
    auto* cells = &p.cells[m * 4];
    // spread existing chords into the new slots so splitting keeps the music
    if (old == 1 && div == 2) cells[2] = cells[0];
    else if (old == 1 && div == 4) cells[1] = cells[2] = cells[3] = cells[0];
    else if (old == 2 && div == 4) { cells[1] = cells[0]; cells[3] = cells[2]; }
    p.division[m] = div;
    editPattern (p);
    if (selected / 4 == m) selected = p.cellFor (m, selected % 4);
    // extend the loop if the user is working past its end
    if (m + 1 > proc.getLength())
        if (auto* prm = proc.params.getParameter ("length"))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (m + 1)));
            prm->endChangeGesture();
        }
}

juce::String Crimson8Editor::paramFor (const juce::String& id) const
{
    if (isLayerParam (id) && ! proc.isSettingsLinked()) return Crimson8Processor::layerParamId (id, proc.activeLayer.load());
    return id;
}

void Crimson8Editor::step (const juce::String& id, int delta)
{
    if (id == "scGate" || id == "scDepth" || id == "scRelease" || id == "velocity" || id == "arpRoll")
        delta *= 5;   // percentages and velocity move in steps of 5
    auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.params.getParameter (paramFor (id)));
    if (prm == nullptr) return;
    const auto range = prm->getNormalisableRange();
    const float cur = prm->convertFrom0to1 (prm->getValue());
    float nv = juce::jlimit (range.start, range.end, cur + (float) delta);
    if (id == "arpVar")   // the variations go round: after 99 comes 1
        nv = cur + (float) delta > range.end ? range.start : cur + (float) delta < range.start ? range.end : cur + (float) delta;
    prm->beginChangeGesture();
    prm->setValueNotifyingHost (prm->convertTo0to1 (nv));
    prm->endChangeGesture();
}

// ---------------- keyboard & slot octave ----------------
int Crimson8Editor::keyboardLowNote() const
{
    // show one octave below the slot's octave and three above
    const auto& c = proc.getPattern().cells[selected];
    const int oct = proc.currentSettings().octave + c.octShift;
    return juce::jlimit (0, 127 - kKeyboardOctaves * 12, c8::rootBase (0, oct) - 12);
}

void Crimson8Editor::toggleKey (int note)
{
    proc.previewKey (note);
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    const auto s = proc.currentSettings();
    if (c.root < 0)
    {
        // empty slot: the first key you press becomes the root of a custom chord
        c.root = ((note % 12) + 12) % 12;
        c.mask = 0; c.addMask = 0; c.remMask = 0;
        lastRoot = c.root;
    }
    const int base = c8::rootBase (c.root, s.octave + c.octShift);
    const int off = note - base;
    if (! c8::offsetInRange (off)) return;
    const auto bit = c8::offsetBit (off);
    const auto cur = c.notes (s);
    const bool sounding = std::find (cur.begin(), cur.end(), note) != cur.end();
    if (sounding)
    {
        if (c.addMask & bit) c.addMask &= ~bit; // undo an added note
        else c.remMask |= bit;                  // mute a chord tone
    }
    else
    {
        if (c.remMask & bit) c.remMask &= ~bit; // bring a chord tone back
        else c.addMask |= bit;                  // add a new note
    }
    editPattern (p);
}

void Crimson8Editor::drawKeyboard (juce::Graphics& g, const c8::Cell& cell)
{
   #if NR_SYNTH
    sectionHeader (g, keyboardR.withHeight (26), "KEYBOARD", juce::String::fromUTF8 ("鍵盤"), "");
    {
        g.setColour (kGrey);
        g.setFont (mono (9.f));
        g.drawText (keysPlay ? "CLICK AND HOLD A KEY TO HEAR THE SOUND  //  THE CHORDS ARE NOT CHANGED"
                             : "LIT = IN CHORD  //  CLICK TO ADD OR REMOVE NOTES  //  RING = ADDED  //  X = REMOVED",
                    keyModeR[0].withX (keyboardR.getX() + 230).withRight (keyModeR[0].getX() - 10), juce::Justification::centredRight);
        const char* lbl[] = { "PLAY", "EDIT NOTES" };
        for (int i = 0; i < 2; ++i)
        {
            const bool on = (i == 0) == keysPlay;
            const bool hov = hover.kind == HitKind::KeyMode && hover.a == i;
            g.setColour (on ? kRed : (hov ? kPanel2.brighter (0.25f) : kPanel2));
            g.fillRect (keyModeR[i].toFloat());
            g.setColour (on ? kBg : kInk);
            g.setFont (latin (11.f).withExtraKerningFactor (0.1f));
            g.drawText (lbl[i], keyModeR[i], juce::Justification::centred);
        }
    }
   #else
    sectionHeader (g, keyboardR.withHeight (26), "KEYBOARD", juce::String::fromUTF8 ("鍵盤"),
                   "LIT = IN CHORD  //  CLICK TO ADD OR REMOVE NOTES  //  RING = ADDED  //  X = REMOVED");
   #endif
    const auto s = proc.currentSettings();
    const auto notes = cell.notes (s);
    const int low = keyboardLowNote();
    const int base = cell.root >= 0 ? c8::rootBase (cell.root, s.octave + cell.octShift) : -1000;
    auto has = [&] (int n) { return std::find (notes.begin(), notes.end(), n) != notes.end(); };

    for (int pass = 0; pass < 2; ++pass)
        for (auto& k : keys)
        {
            if (k.black != (pass == 1)) continue;
            const int n = low + k.note;
            auto r = k.r.toFloat();
            const bool on = has (n);
            const int off = n - base;
            const bool added = cell.root >= 0 && c8::offsetInRange (off) && (cell.addMask & c8::offsetBit (off));
            const bool removed = cell.root >= 0 && c8::offsetInRange (off) && (cell.remMask & c8::offsetBit (off));
            const bool hov = hover.kind == HitKind::Key && hover.a == n;
            juce::Colour fill = k.black ? juce::Colour (0xff151517) : kInk.withAlpha (0.92f);
            if (hov) fill = k.black ? juce::Colour (0xff3a3a40) : kInk.darker (0.15f);
            if (on) fill = n == base ? kRedHot : kRed;
           #if NR_SYNTH
            if (n == heldTestNote) fill = juce::Colour (0xfff6c4cd);   // the key being played
           #endif
            g.setColour (fill);
            g.fillRect (r);
            g.setColour (kBg);
            g.drawRect (r, 1.f);
            if (added)
            {
                g.setColour (kInk);
                g.drawEllipse (r.getCentreX() - 6.f, r.getBottom() - 18.f, 12.f, 12.f, 2.5f);
            }
            if (removed)
            {
                g.setColour (k.black ? kInk : kRed);
                const float cx = r.getCentreX(), cy = r.getBottom() - 12.f;
                g.drawLine (cx - 5.f, cy - 5.f, cx + 5.f, cy + 5.f, 2.f);
                g.drawLine (cx - 5.f, cy + 5.f, cx + 5.f, cy - 5.f, 2.f);
            }
            if (! k.black && n % 12 == 0)
            {
                g.setColour (on ? kBg : kGrey);
                g.setFont (mono (9.f));
                g.drawText (c8::midiNoteName (n), r.withTrimmedBottom (2.f).withTrimmedTop (r.getHeight() - 14.f), juce::Justification::centred);
            }
        }
}

// ---------------- computer keyboard: A to G pick the root, space bar plays ----------------
bool Crimson8Editor::keyPressed (const juce::KeyPress& k)
{
    {
        // Command-Z / Shift-Command-Z (Control on Windows and Linux)
        const auto m = k.getModifiers();
        if (m.isCommandDown() && ! m.isAltDown() && juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) k.getKeyCode()) == 'Z')
        {
            proc.commitUndo();
            // with nothing of NEO's to undo or redo, the key belongs to the host
            if (proc.undoCount() == 0 && proc.redoCount() == 0) return false;
            undoStep (! m.isShiftDown());
            return true;
        }
    }
    if (k.getKeyCode() != juce::KeyPress::spaceKey) return rootKeyPressed (k);
    if (proc.uiHostPlaying.load()) return false; // let the host handle its own transport
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() && ! mods.isCtrlDown()) return false;
    if (mods.isAltDown()) return false;
    if (seqKeyDown) return true;   // ignore auto-repeat until the key comes back up
    seqKeyDown = true;
    if (mods.isCtrlDown() || mods.isShiftDown())
        proc.restartSequencePreview();
    else
        proc.toggleSequencePreview();
    repaint();
    return true;
}

// A to G set the selected slot's root, like clicking the ROOT column; Shift makes it sharp (E# is F, B# is C).
bool Crimson8Editor::rootKeyPressed (const juce::KeyPress& k)
{
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return false;   // the host's shortcuts
   #if NR_SYNTH
    if (page != 0) return false;   // the SYNTH page has no ROOT column
   #endif
    const auto letter = juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) k.getKeyCode());
    if (letter < 'A' || letter > 'G') return false;
    static const int semis[] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    proc.commitUndo();
    applyRoot ((semis[letter - 'A'] + (mods.isShiftDown() ? 1 : 0)) % 12);
    repaint();
    return true;
}

bool Crimson8Editor::keyStateChanged (bool)
{
    if (juce::KeyPress::isKeyCurrentlyDown (juce::KeyPress::spaceKey)) return false;
    const bool wasDown = seqKeyDown;
    seqKeyDown = false;
    return wasDown;
}

void Crimson8Editor::focusLost (FocusChangeType)
{
    seqKeyDown = false;
}


// ---------------- undo / redo ----------------
void Crimson8Editor::undoStep (bool backwards)
{
    // a popup shows the values from before the step, so close it
    for (int i = getNumChildComponents() - 1; i >= 0; --i)
        if (auto* box = dynamic_cast<juce::CallOutBox*> (getChildComponent (i))) box->dismiss();

    const int layers = backwards ? proc.undo() : proc.redo();
    if (layers < 0) { say (backwards ? "NOTHING MORE TO UNDO" : "NOTHING TO REDO"); return; }

    // show the layer that changed, if the one on screen didn't
    if (layers != 0 && (layers & (1 << proc.activeLayer.load())) == 0)
        for (int l = 0; l < c8::kLayers; ++l)
            if ((layers & (1 << l)) != 0) { selectLayer (l); break; }
    selected = proc.getPattern().cellFor (selected / 4, selected % 4);   // the bar may be split differently now
    proc.selectedCell.store (selected);
    if (layers != 0) wake();
    const int left = backwards ? proc.undoCount() : proc.redoCount();
    say (juce::String (backwards ? "UNDONE" : "REDONE") + "  //  " + juce::String (left) + " MORE TO " + (backwards ? "UNDO" : "REDO"));
    repaint();
}

// ---------------- sidechain ----------------
int Crimson8Editor::layerScMode() const
{
    return juce::jlimit (0, 11, (int) proc.params.getRawParameterValue (paramFor ("scMode"))->load());
}

int Crimson8Editor::sidechainMode() const
{
    if (slotScope)
    {
        const int own = proc.getPattern().cells[selected].scMode;
        if (own >= 0) return juce::jlimit (0, 11, own);
    }
    return layerScMode();
}

bool Crimson8Editor::slotScOverridden (int field) const
{
    const auto& c = proc.getPattern().cells[selected];
    return field == 0 ? c.scMode >= 0 : field == 1 ? c.scRate >= 0 : field == 2 ? c.scGate >= 0 : c.scArpOct >= 0;
}

// the value a control of the strip shows: the layer's, or in SLOT mode the slot's own when it has one
juce::String Crimson8Editor::scValueText (const juce::String& param) const
{
    auto* prm = proc.params.getParameter (paramFor (param));
    const auto& c = proc.getPattern().cells[selected];
    if (slotScope)
    {
        if (param == "scRate" && c.scRate >= 0) return c8::scRates()[(size_t) c.scRate].first;
        if (param == "scGate" && c.scGate >= 0) return juce::String (c.scGate);
        if (param == "arpOct" && c.scArpOct >= 0) return juce::String (c.scArpOct);
    }
    return prm->getCurrentValueAsText();
}

void Crimson8Editor::stepSlotSidechain (const juce::String& param, int delta)
{
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    auto layerValue = [&] (const char* id) { return (int) proc.params.getRawParameterValue (paramFor (id))->load(); };
    if (param == "scRate")
        c.scRate = juce::jlimit (0, (int) c8::scRates().size() - 1, (c.scRate >= 0 ? c.scRate : layerValue ("scRate")) + delta);
    else if (param == "scGate")
        c.scGate = juce::jlimit (5, 100, (c.scGate >= 0 ? c.scGate : layerValue ("scGate")) + delta * 5);
    else if (param == "arpOct")
        c.scArpOct = juce::jlimit (1, 3, (c.scArpOct >= 0 ? c.scArpOct : layerValue ("arpOct")) + delta);
    else return;
    editPattern (p);
}

void Crimson8Editor::resetSlotSidechain (int field)
{
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    if (field < 0 || field == 0) c.scMode = -1;
    if (field < 0 || field == 1) c.scRate = -1;
    if (field < 0 || field == 2) c.scGate = -1;
    if (field < 0 || field == 3) c.scArpOct = -1;
    editPattern (p);
    say (field == 0 ? "THIS SLOT'S SIDECHAIN FOLLOWS THE LAYER AGAIN" : "THIS SLOT FOLLOWS THE LAYER'S SIDECHAIN SETTING AGAIN");
}

void Crimson8Editor::showSlotSidechainMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (menuLook.get());
    const int own = proc.getPattern().cells[selected].scMode;
    m.addSectionHeader ("THIS SLOT");
    m.addItem (juce::PopupMenu::Item ("FOLLOW THE LAYER   -   use the layer's sidechain / arp").setID (100).setTicked (own < 0));
    const int allowed[] = { 0, 1, 5, 6, 7, 9, 10, 11 };
    const char* desc[] = { "hold the chord", "chop the chord into stabs", "", "", "", "play the notes one by one, climbing",
                           "play the notes one by one, descending", "climb, then come back down", "pick the notes in a fixed random order",
                           "random notes; < > picks one of 99 random patterns",
                           "rolled chord: the notes start one after another, low to high, and ring together",
                           "rolled chord: the notes start one after another, high to low, and ring together" };
    for (int i : allowed)
    {
        if (i == 5) { m.addSeparator(); m.addSectionHeader ("ARPEGGIATOR"); }
        m.addItem (juce::PopupMenu::Item (juce::String (kScMenuNames[i]) + "   -   " + desc[i]).setID (i + 1).setTicked (own == i || (i == 9 && own == 8)));
    }
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    m.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetComponent (this)
                                               .withTargetScreenArea (localAreaToGlobal (scMenuR))
                                               .withMinimumWidth (scMenuR.getWidth())),
                     [safe] (int result)
                     {
                         if (safe == nullptr || result <= 0) return;
                         auto p = safe->proc.getPattern();
                         p.cells[safe->selected].scMode = result == 100 ? -1 : result - 1;
                         safe->editPattern (p);
                         safe->repaint();
                     });
}

std::vector<Crimson8Editor::ScControl> Crimson8Editor::sidechainControls() const
{
    switch (sidechainMode())
    {
        case 1:  return { { "scRate", "RATE", "速さ" }, { "scGate", "GATE", "長さ" } };
        case 2:
        case 3:  return slotScope ? std::vector<ScControl>{} : std::vector<ScControl> { { "scRate", "RATE", "速さ" }, { "scDepth", "DEPTH", "深さ" }, { "scRelease", "RELEASE", "戻り" } };
        case 5:
        case 6:
        case 7:  return { { "scRate", "RATE", "速さ" }, { "scGate", "GATE", "長さ" }, { "arpOct", "OCTAVES", "音域" } };
        case 8:   // a project from before 1.3 that chose the old ARP RANDOM: it plays as the new one
        case 9:  return { { "scRate", "RATE", "速さ" }, { "scGate", "GATE", "長さ" }, { "arpOct", "OCTAVES", "音域" }, { "arpVar", "VARIATION", "変化" } };
        case 10:
        case 11: return { { "scRate", "RATE", "速さ" }, { "scGate", "GATE", "長さ" }, { "arpOct", "OCTAVES", "音域" }, { "arpRoll", "ROLL", "流れ" } };
        default: return {};
    }
}

Crimson8Editor::ScCol Crimson8Editor::scCol (int index, int count) const
{
    const int cw = scAreaR.getWidth() / juce::jmax (1, count);
    auto c = juce::Rectangle<int> (scAreaR.getX() + index * cw, scAreaR.getY(), cw - 8, scAreaR.getHeight());
    ScCol col;
    col.label = c.removeFromTop (16);
    auto row = c.withHeight (28);
    col.minus = row.removeFromLeft (26);
    col.plus  = row.removeFromRight (26);
    row.reduce (3, 0);
    col.value = row;
    return col;
}

void Crimson8Editor::showSidechainMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (menuLook.get());
    const int cur = layerScMode();
    const char* desc[] = { "chords hold for the whole slot", "chop chords into rhythmic stabs",
                           "duck and swell, sent as MIDI expression", "duck and swell, sent as MIDI volume",
                           "notes on this track fire the chord",
                           "play the chord's notes one by one, climbing", "play the chord's notes one by one, descending",
                           "climb, then come back down", "pick the notes in a fixed random order",
                           "random notes; < > picks one of 99 random patterns",
                           "rolled chord: the notes start one after another, low to high, and ring together",
                           "rolled chord: the notes start one after another, high to low, and ring together" };
    m.addSectionHeader ("SIDECHAIN");
    for (int i = 0; i < 5; ++i)
        m.addItem (juce::PopupMenu::Item (juce::String (kScMenuNames[i]) + "   -   " + desc[i]).setID (i + 1).setTicked (i == cur));
    m.addSeparator();
    m.addSectionHeader ("ARPEGGIATOR");
    for (int i = 5; i < 12; ++i)
        if (i != 8)   // the old ARP RANDOM is gone from the list; ARP RANDOM (index 9) is the one
            m.addItem (juce::PopupMenu::Item (juce::String (kScMenuNames[i]) + "   -   " + desc[i]).setID (i + 1).setTicked (i == cur || (i == 9 && cur == 8)));
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    m.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetComponent (this)
                                               .withTargetScreenArea (localAreaToGlobal (scMenuR))
                                               .withMinimumWidth (scMenuR.getWidth())),
                     [safe] (int result)
                     {
                         if (safe == nullptr || result <= 0) return;
                         if (auto* prm = safe->proc.params.getParameter (safe->paramFor ("scMode")))
                         {
                             prm->beginChangeGesture();
                             prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (result - 1)));
                             prm->endChangeGesture();
                         }
                         safe->repaint();
                     });
}

void Crimson8Editor::drawSidechain (juce::Graphics& g)
{
    const int mode = sidechainMode();
    const bool on = mode != 0;
    auto r = sidechainR.toFloat();

    // backing strip with a red rail
    g.setColour (kPanel);
    g.fillRect (r);
    g.setColour (on ? kRed : kRedDim);
    g.fillRect (r.withWidth (5.f));
    g.setColour (kGreyDim);
    g.drawRect (r, 1.f);

    // title
    auto title = sidechainR.withTrimmedLeft (14).withWidth (118);
    g.setColour (kInk);
    g.setFont (latin (16.f).withExtraKerningFactor (0.12f));
    g.drawText ("SIDECHAIN + ARP", title.withTrimmedBottom (16), juce::Justification::bottomLeft);
    g.setColour (kRed);
    g.setFont (jp (10.f));
    g.drawText (juce::String::fromUTF8 ("サイドチェイン"), title.withTrimmedTop (28), juce::Justification::topLeft);

    // which layer or slot this strip edits
    {
        auto tag = [&] (juce::Rectangle<float> r, const juce::String& text, bool hot)
        {
            g.setColour (hot ? kRedHot : kRedDim);
            g.fillRect (r);
            g.setColour (kBg);
            g.setFont (mono (7.5f));
            g.drawText (text, r, juce::Justification::centred);
        };
        if (! proc.isSettingsLinked()) tag ({ (float) sidechainR.getX() + 14.f, (float) sidechainR.getY() + 4.f, 44.f, 11.f }, "LAYER " + juce::String (proc.activeLayer.load() + 1), false);
        if (slotScope) tag ({ (float) scMenuR.getRight() - 32.f, (float) sidechainR.getY() + 4.f, 32.f, 11.f }, "SLOT", slotScOverridden (0));
    }

    // MODE dropdown
    g.setColour (kGrey);
    g.setFont (mono (9.f));
    g.drawText ("MODE", scMenuR.withY (sidechainR.getY() + 2).withHeight (14), juce::Justification::centredLeft);
    auto mr = scMenuR.toFloat();
    const bool hov = hover.kind == HitKind::ScMenu;
    g.setColour (on ? kRed : (hov ? kPanel2.brighter (0.2f) : kPanel2));
    g.fillRect (mr);
    if (! on) { g.setColour (hov ? kRed : kGreyDim); g.drawRect (mr, 1.f); }
    auto txt = mr.reduced (10.f, 0.f);
    auto arrow = txt.removeFromRight (12.f);
    g.setColour (on ? kBg : kInk);
    g.setFont (latin (14.f).withExtraKerningFactor (0.08f));
    g.drawText (kScModeNames[mode], txt, juce::Justification::centredLeft);
    const int tw = juce::GlyphArrangement::getStringWidthInt (latin (14.f).withExtraKerningFactor (0.08f), kScModeNames[mode]);
    g.setFont (mode == 2 || mode == 3 ? mono (11.f) : jp (9.f, false));
    g.setColour (on ? kBg.withAlpha (0.75f) : kGrey);
    g.drawText (juce::String::fromUTF8 (kScModeSub[mode]), txt.withTrimmedLeft ((float) tw + 8.f), juce::Justification::centredLeft);
    juce::Path tri;
    const float cx = arrow.getCentreX(), cy = arrow.getCentreY();
    tri.addTriangle (cx - 5.f, cy - 3.f, cx + 5.f, cy - 3.f, cx, cy + 4.f);
    g.setColour (on ? kBg : kRed);
    g.fillPath (tri);

    // controls for the mode, or a one-line explanation
    const auto ctl = sidechainControls();
    if (ctl.empty())
    {
        g.setColour (mode == 4 ? kInk : kGrey);
        g.setFont (mono (10.5f));
        const juce::String hint = slotScope && (mode == 2 || mode == 3) ? "PUMP BELONGS TO THE WHOLE LAYER  //  SET APPLY TO: SEQUENCE TO EDIT IT"
                                : mode == 4 ? "NOTES ON THIS TRACK FIRE THE CHORD  //  KEY UP RELEASES"
                                            : "CHORDS HOLD FOR THE WHOLE SLOT";
        g.drawFittedText (hint, scHintR, juce::Justification::centredLeft, 1, 0.8f);
        if (mode == 4)
        {
            g.setColour (kGrey);
            g.setFont (mono (9.f));
            g.drawText ("DRAW A KICK PATTERN IN THE REGION, OR PLAY KEYS", scHintR.withY (sidechainR.getY() + 2).withHeight (14), juce::Justification::centredLeft);
        }
        return;
    }
    for (size_t i = 0; i < ctl.size(); ++i)
    {
        const auto c = scCol ((int) i, (int) ctl.size() > 3 ? 4 : 3);
        g.setColour (kInk);
        g.setFont (latin (11.f).withExtraKerningFactor (0.1f));
        g.drawText (ctl[i].label, c.label, juce::Justification::centredLeft);
        const int lw = juce::GlyphArrangement::getStringWidthInt (latin (11.f).withExtraKerningFactor (0.1f), ctl[i].label);
        g.setColour (kRed);
        g.setFont (jp (9.f));
        g.drawText (juce::String::fromUTF8 (ctl[i].jp), c.label.withTrimmedLeft (lw + 6), juce::Justification::centredLeft);

        juce::String val = scValueText (ctl[i].param);
        const bool isVar = juce::String (ctl[i].param) == "arpVar";
        const bool layerOnly = isVar || juce::String (ctl[i].param) == "arpRoll";   // not overridable per slot
        if (juce::String (ctl[i].param) != "scRate" && juce::String (ctl[i].param) != "arpOct" && ! isVar) val << "%";
        g.setColour (kBg);
        g.fillRect (c.value.toFloat());
        g.setColour (kRedDim);
        g.drawRect (c.value.toFloat(), 1.f);
        const bool own = slotScope && ! layerOnly && slotScOverridden (juce::String (ctl[i].param) == "scRate" ? 1 : juce::String (ctl[i].param) == "scGate" ? 2 : 3);
        if (slotScope && ! layerOnly)
        {
            auto tagR = c.value.toFloat().withWidth (26.f).withHeight (9.f).translated (2.f, 2.f);
            g.setColour (own ? kRedHot : kRedDim);
            g.fillRect (tagR);
            g.setColour (kBg);
            g.setFont (mono (7.f));
            g.drawText ("SLOT", tagR, juce::Justification::centred);
        }
        g.setColour (own ? kRedHot : kInk);
        g.setFont (mono (12.f));
        g.drawText (val.toUpperCase(), c.value, juce::Justification::centred);
        for (int k = 0; k < 2; ++k)
        {
            auto br = (k == 0 ? c.minus : c.plus).toFloat();
            const bool h = hover.kind == HitKind::ScStep && hover.a == (int) i && hover.b == (k == 0 ? -1 : 1);
            g.setColour (h ? kRed : kPanel2);
            g.fillRect (br);
            g.setColour (h ? kBg : kInk);
            g.setFont (latin (16.f));
            g.drawText (isVar ? (k == 0 ? "<" : ">") : (k == 0 ? "-" : "+"), br, juce::Justification::centred);
        }
    }
}


// ---------------- sequence files & MIDI export ----------------
juce::File Crimson8Editor::userFolder (const juce::String& sub)
{
    auto f = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("NEO REDLINE").getChildFile (sub);
    f.createDirectory();
    return f;
}

// e.g. "NEO REDLINE - Am F C G"
juce::String Crimson8Editor::sequenceTitle() const
{
    const auto pat = proc.getPattern();
    juce::StringArray names;
    for (int m = 0; m < pat.numMeasures && names.size() < 8; ++m)
        for (int sl = 0; sl < pat.division[m]; ++sl)
        {
            const auto& c = pat.cells[m * 4 + sl * (4 / pat.division[m])];
            if (c.isRest()) continue;
            juce::String n (c8::noteName (c.root));
            for (int i = 0; i < c8::numChordTypes(); ++i)
                if ((c.mask >> i) & 1) { juce::String t (c8::chordTypes()[(size_t) i].name); if (t == "maj") t = ""; if (t == "min") t = "m"; n << t; break; }
            if (names.isEmpty() || names[names.size() - 1] != n) names.add (n);
        }
    auto t = "NEO REDLINE - " + names.joinIntoString (" ");
    return juce::File::createLegalFileName (t.replace ("#", "s").replace ("/", "-")).trim();
}

void Crimson8Editor::saveSequenceAs()
{
    chooser = std::make_unique<juce::FileChooser> ("Save NEO // REDLINE sequence",
                                                   userFolder ("Sequences").getChildFile (sequenceTitle() + ".nrseq"), "*.nrseq");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension ("nrseq");
                              safe->say (safe->proc.saveSequence (f) ? "SAVED  " + f.getFileName().toUpperCase()
                                                                     : juce::String ("COULD NOT SAVE THE SEQUENCE"));
                          });
}

void Crimson8Editor::loadSequenceFrom()
{
    chooser = std::make_unique<juce::FileChooser> ("Load NEO // REDLINE sequence", userFolder ("Sequences"), "*.nrseq");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              auto f = fc.getResult();
                              if (! f.existsAsFile()) return;
                              safe->proc.captureForUndo();
                              const bool loaded = safe->proc.loadSequence (f);
                              safe->proc.commitUndo();
                              if (loaded) { safe->wake(); safe->selected = 0; safe->say ("LOADED  " + f.getFileName().toUpperCase()); }
                              else safe->say ("NOT A NEO // REDLINE SEQUENCE");
                          });
}

void Crimson8Editor::importMidiFrom()
{
    chooser = std::make_unique<juce::FileChooser> ("Import a MIDI file as a chord sequence", userFolder ("MIDI"), "*.mid;*.midi");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              const auto f = fc.getResult();
                              if (! f.existsAsFile()) return;
                              juce::String msg;
                              safe->proc.captureForUndo();
                              const bool imported = safe->proc.importMidi (f, msg);
                              safe->proc.commitUndo();
                              if (imported) { safe->wake(); safe->selected = 0; }
                              safe->say (msg);
                              safe->repaint();
                          });
}

void Crimson8Editor::exportMidiAs()
{
    chooser = std::make_unique<juce::FileChooser> ("Export sequence as MIDI",
                                                   userFolder ("MIDI").getChildFile (sequenceTitle() + ".mid"), "*.mid");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension ("mid");
                              safe->say (safe->proc.exportMidi (f) ? "EXPORTED  " + f.getFileName().toUpperCase()
                                                                   : juce::String ("COULD NOT WRITE THE MIDI FILE"));
                          });
}

// ---------------- layers ----------------
void Crimson8Editor::clickLayer (int layer)
{
    if (layer == proc.activeLayer.load()) return;
   #if NR_SYNTH
    proc.seedLayerSound (layer);   // a layer nobody gave a sound yet starts with layer 1's
   #endif
    proc.activeLayer.store (layer);
    clearArmedUntil = 0;
    say ("LAYER " + juce::String (layer + 1) + (proc.isLayerOn (layer) ? "  //  EDITING THIS LAYER" : "  //  OFF - IT STAYS SILENT UNTIL YOU TURN ITS LAMP ON"));
}

void Crimson8Editor::clickLayerLamp (int layer)
{
    const bool nowOn = ! proc.isLayerOn (layer);
    proc.setLayerOn (layer, nowOn);
    wake();
    say ("LAYER " + juce::String (layer + 1) + (nowOn ? " ON" : " OFF  //  MUTED, ITS CHORDS ARE KEPT"));
}

void Crimson8Editor::clickLayerClear()
{
    const int layer = proc.activeLayer.load();
    if (! clearIsArmed())
    {
        armClearLayer();
        say ("CLICK AGAIN TO ERASE EVERY CHORD ON LAYER " + juce::String (layer + 1));
        return;
    }
    clearArmedUntil = 0;
    proc.clearLayer (layer);
    wake();
    say ("LAYER " + juce::String (layer + 1) + " CLEARED");
}

void Crimson8Editor::clickLinkSettings()
{
    const bool nowLinked = ! proc.isSettingsLinked();
    proc.setSettingsLinked (nowLinked);
    wake();
    say (nowLinked ? "SETTINGS LINKED  //  EVERY LAYER USES LAYER 1'S OCTAVE, VELOCITY, VOICING AND INVERSION"
                   : "SETTINGS UNLINKED  //  EACH LAYER HAS ITS OWN OCTAVE, VELOCITY, VOICING AND INVERSION (THEY START AS LAYER 1'S)");
}

void Crimson8Editor::clickCombine()
{
    auto* prm = proc.params.getParameter ("combineNotes");
    const bool nowOn = ! proc.isCombiningNotes();
    prm->beginChangeGesture(); prm->setValueNotifyingHost (nowOn ? 1.f : 0.f); prm->endChangeGesture();
    wake();
   #if NR_SYNTH
    say (juce::String (nowOn ? "COMBINE NOTES ON" : "COMBINE NOTES OFF") + "  //  FOR EXPORTED MIDI ONLY: REDLINE SYNTH ITSELF GIVES EVERY LAYER ITS OWN VOICES, SO EACH LAYER'S EFFECTS ALWAYS WORK");
   #else
    say (nowOn ? "COMBINE NOTES ON  //  A NOTE TWO LAYERS PLAY AT ONCE SOUNDS ONCE, AS LOUD AS THEIR VELOCITIES ADDED"
               : "COMBINE NOTES OFF  //  EACH LAYER PLAYS ITS OWN NOTES: A SHARED NOTE IS SENT TWICE, AND ONE LAYER LETTING GO ENDS BOTH");
   #endif
}

void Crimson8Editor::clickLinkChords()
{
    if (proc.isChordsLinked())
    {
        proc.setChordsLinked (false);
        say ("CHORDS UNLINKED  //  EACH LAYER KEEPS ITS OWN COPY AND EDITS NO LONGER REACH THE OTHERS");
        return;
    }
    auto same = [] (const c8::Pattern& a, const c8::Pattern& b)
    {
        for (int m = 0; m < c8::kMaxMeasures; ++m) if (a.division[m] != b.division[m]) return false;
        for (int i = 0; i < c8::kCells; ++i)
        {
            const auto &x = a.cells[i], &y = b.cells[i];
            if (x.root != y.root || x.mask != y.mask || x.addMask != y.addMask || x.remMask != y.remMask || x.octShift != y.octShift || x.vel != y.vel
                || x.voicing != y.voicing || x.inversion != y.inversion || x.trMask != y.trMask) return false;
            for (int t = 1; t < c8::TrNumTypes; ++t) if (x.hasTr (t) && ! (x.tr[t] == y.tr[t])) return false;
        }
        return true;
    };
    bool replaces = false;
    for (int l = 1; l < c8::kLayers; ++l)
        if (! proc.getPattern (l).isBlank() && ! same (proc.getPattern (l), proc.getPattern (0))) replaces = true;
    if (replaces && juce::Time::getMillisecondCounter() >= linkArmedUntil)
    {
        linkArmedUntil = juce::Time::getMillisecondCounter() + 3000;
        say ("LINKING REPLACES THE CHORDS OF LAYERS 2 TO 4 WITH LAYER 1'S  //  CLICK LINK CHORDS AGAIN TO DO IT");
        return;
    }
    linkArmedUntil = 0;
    proc.setChordsLinked (true);
    wake();
    say ("CHORDS LINKED  //  ALL LAYERS PLAY LAYER 1'S CHORDS, AND EVERY EDIT GOES TO ALL OF THEM. GIVE EACH LAYER ITS OWN OCTAVE OR VOICING WITH LINK SETTINGS OFF");
}

void Crimson8Editor::drawLayers (juce::Graphics& g)
{
    auto toggle = [&] (juce::Rectangle<int> r, const char* label, bool on, bool hov, bool armed)
    {
        auto br = r.toFloat();
        g.setColour (hov ? kPanel2.brighter (0.25f) : kPanel2);
        g.fillRect (br);
        g.setColour (armed ? kRedHot : (hov ? kRed : kGreyDim));
        g.drawRect (br, 1.f);
        auto dot = juce::Rectangle<float> (8.f, 8.f).withCentre ({ br.getX() + 12.f, br.getCentreY() });
        if (on) { g.setColour (kRedHot.withAlpha (0.25f)); g.fillEllipse (dot.expanded (3.f)); g.setColour (kRedHot); g.fillEllipse (dot); }
        else { g.setColour (kGrey); g.drawEllipse (dot, 1.3f); }
        g.setColour (on ? kInk : kGrey);
        g.setFont (latin (11.f).withExtraKerningFactor (0.08f));
        g.drawText (label, br.withTrimmedLeft (22.f), juce::Justification::centredLeft);
    };
    toggle (linkSettingsR, "LINK SETTINGS", proc.isSettingsLinked(), hover.kind == HitKind::LinkSettings, false);
    toggle (combineR, "COMBINE NOTES", proc.isCombiningNotes(), hover.kind == HitKind::Combine, false);
    toggle (linkChordsR, "LINK CHORDS", proc.isChordsLinked(), hover.kind == HitKind::LinkChords, juce::Time::getMillisecondCounter() < linkArmedUntil);

    const int active = proc.activeLayer.load();
    for (int i = 0; i < c8::kLayers; ++i)
    {
        const bool isActive = i == active, on = proc.isLayerOn (i), has = proc.layerHasChords (i);
        const bool hovBox = hover.kind == HitKind::Layer && hover.a == i;
        const bool hovLamp = hover.kind == HitKind::LayerLamp && hover.a == i;

        auto br = layerBoxR[i].toFloat();
        g.setColour (isActive ? kRed : (hovBox ? kPanel2.brighter (0.25f) : kPanel2));
        g.fillRect (br);
        if (! isActive)
        {
            g.setColour (hovBox ? kRed : kGreyDim);
            g.drawRect (br, 1.f);
        }
        g.setColour (isActive ? kBg : (has && on ? kInk : kGrey));
        g.setFont (latin (15.f));
        g.drawText (juce::String (i + 1), br, juce::Justification::centred);
        if (has && ! isActive)
        {
            g.setColour (on ? kRed : kGreyDim);
            g.fillRect (br.getX() + 3.f, br.getBottom() - 3.f, br.getWidth() - 6.f, 2.f);   // this layer holds chords
        }

        auto lr = layerLampR[i].toFloat();
        g.setColour (hovLamp ? kPanel2.brighter (0.25f) : kPanel2);
        g.fillRect (lr);
        g.setColour (hovLamp ? kRed : kGreyDim);
        g.drawRect (lr, 1.f);
        auto dot = juce::Rectangle<float> (9.f, 9.f).withCentre (lr.getCentre());
        if (on)
        {
            g.setColour (kRedHot.withAlpha (0.25f));
            g.fillEllipse (dot.expanded (3.f));
            g.setColour (kRedHot);
            g.fillEllipse (dot);
        }
        else
        {
            g.setColour (kGrey);
            g.drawEllipse (dot, 1.3f);
        }
    }

    const bool armed = clearIsArmed();
    const bool hov = hover.kind == HitKind::LayerClear;
    auto cr = layerClearR.toFloat();
    g.setColour (armed ? kRedHot : (hov ? kPanel2.brighter (0.25f) : kPanel2));
    g.fillRect (cr);
    g.setColour (armed ? kRedHot : (hov ? kRed : kGreyDim));
    g.drawRect (cr, 1.f);
    g.setColour (armed ? kBg : kInk);
    g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
    g.drawText (armed ? "SURE? CLICK" : "CLEAR LAYER", cr, juce::Justification::centred);
}

// ---------------- MP3 export (REDLINE SYNTH) ----------------
void Crimson8Editor::showMp3Menu()
{
   #if NR_SYNTH
    const int bars = proc.getLength();
    juce::PopupMenu m;
    m.setLookAndFeel (menuLook.get());
    m.addSectionHeader ("EXPORT MP3  //  EVERY LAYER THAT IS ON");
    const int passes[] = { 1, 2, 4 };
    for (int i = 0; i < 3; ++i)
        m.addItem (i + 1, juce::String (passes[i]) + (passes[i] == 1 ? " PASS" : " PASSES") + "  (" + juce::String (bars * passes[i]) + (bars * passes[i] == 1 ? " BAR)" : " BARS)"));
    m.addSeparator();
    m.addSectionHeader ("THE END OF THE FILE");
    const bool ring = proc.mp3RingOut.load();
    m.addItem (4, "ENDS AT THE LAST BAR   -   exactly " + juce::String (bars) + (bars == 1 ? " BAR" : " BARS") + " per pass, a tiny fade at the very end", true, ! ring);
    m.addItem (5, "LET THE SOUND RING OUT   -   keeps going until it has faded away", true, ring);
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    m.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetComponent (this)
                                               .withTargetScreenArea (localAreaToGlobal (mp3R))
                                               .withMinimumWidth (mp3R.getWidth() + 80)),
                     [safe, passes] (int r)
                     {
                         if (safe == nullptr) return;
                         if (r >= 1 && r <= 3) safe->exportMp3As (passes[r - 1]);
                         else if (r == 4 || r == 5)
                         {
                             safe->proc.mp3RingOut.store (r == 5);
                             safe->say (r == 5 ? "MP3 END  //  THE SOUND RINGS OUT AFTER THE LAST BAR" : "MP3 END  //  THE FILE ENDS EXACTLY AT THE LAST BAR");
                             juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->showMp3Menu(); });   // back to the list, to pick the passes
                         }
                     });
   #endif
}

void Crimson8Editor::exportMp3As (int loops)
{
   #if NR_SYNTH
    chooser = std::make_unique<juce::FileChooser> ("Export the sequence as an MP3",
                                                   userFolder ("Audio").getChildFile (sequenceTitle().replace ("NEO REDLINE", "REDLINE SYNTH") + ".mp3"), "*.mp3");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe, loops] (const juce::FileChooser& fc)
                          {
                              if (safe == nullptr) return;
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              f = f.withFileExtension ("mp3");
                              juce::String msg;
                              {
                                  juce::MouseCursor::showWaitCursor();   // rendering takes a moment, and the window waits for it
                                  safe->proc.exportMp3 (f, loops, msg);
                                  juce::MouseCursor::hideWaitCursor();
                              }
                              safe->say (msg);
                          });
   #else
    juce::ignoreUnused (loops);
   #endif
}

void Crimson8Editor::drawSequenceTools (juce::Graphics& g)
{
    // hint, or a short status message after saving / exporting
    drawLayers (g);

    // hint, or a short status message after saving / exporting, in the strip under the sequence
    const bool showToast = toast.isNotEmpty() && juce::Time::getMillisecondCounter() < toastUntil;
    auto hintR = juce::Rectangle<int> (timelineR.getX(), timelineR.getBottom() + 2, timelineR.getWidth(), getHeight() - timelineR.getBottom() - 4);
    g.setFont (mono (10.f));
   #if NR_SYNTH
    if (fileMode && hasUpdater())
    {
        hintR.removeFromRight (updateR.getWidth() + 8);
        const auto st = proc.updater->state();
        const bool hot = st == c8::Updater::Available || st == c8::Updater::Downloading || st == c8::Updater::Ready;
        const bool hov = hover.kind == HitKind::Update;
        g.setColour (hot ? kRedHot : (hov ? kRed : kGrey));
        g.drawFittedText (updateLabel(), updateR, juce::Justification::centredRight, 1, 0.7f);
    }
   #endif
    g.setFont (mono (10.f));
    g.setColour (showToast ? kRedHot : kGrey);
    g.drawFittedText (showToast ? toast : juce::String ("CLICK A SLOT, THEN PICK ROOT + CHORD  //  SPLIT BARS WITH 1 . 1/2 . 1/4"),
                      hintR, juce::Justification::centredLeft, 1, 0.7f);

    const char* lbl[] = { "SAVE", "LOAD", "EXPORT .MID" };
    for (int i = 0; i < 3; ++i)
    {
        auto br = seqBtnR[i].toFloat();
        const bool hov = hover.kind == HitKind::SeqFile && hover.a == i;
        g.setColour (hov ? kPanel2.brighter (0.25f) : kPanel2);
        g.fillRect (br);
        g.setColour (hov ? kRed : kGreyDim);
        g.drawRect (br, 1.f);
        g.setColour (kInk);
        g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
        g.drawText (lbl[i], br, juce::Justification::centred);
    }

    if (! mp3R.isEmpty())
    {
        auto br = mp3R.toFloat();
        const bool hov = hover.kind == HitKind::Mp3;
        g.setColour (hov ? kPanel2.brighter (0.25f) : kPanel2);
        g.fillRect (br);
        g.setColour (hov ? kRed : kGreyDim);
        g.drawRect (br, 1.f);
        g.setColour (kInk);
        g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
        g.drawText ("EXPORT .MP3", br, juce::Justification::centred);
    }

    if (fileMode)
    {
        // IMPORT .MID, in the place of the drop handle
        auto br = dragR.toFloat();
        const bool ih = hover.kind == HitKind::SeqFile && hover.a == 3;
        g.setColour (ih ? kRedHot : kRed);
        g.fillRect (br);
        g.setColour (kBg);
        g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
        g.drawText ("IMPORT .MID", br, juce::Justification::centred);
        return;
    }

    // drag handle: solid crimson with a grip and an arrow
    auto dr = dragR.toFloat();
    const bool hov = hover.kind == HitKind::DragMidi;
    g.setColour (hov ? kRedHot : kRed);
    g.fillRect (dr);
    g.setColour (kBg.withAlpha (0.55f));
    for (int k = 0; k < 3; ++k)
        for (int j = 0; j < 2; ++j)
            g.fillRect (dr.getX() + 7.f + j * 4.f, dr.getY() + 6.f + k * 4.f, 2.f, 2.f);
    g.setColour (kBg);
    g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
    {
        auto ir = infoR.toFloat();
        const bool ih = hover.kind == HitKind::DropInfo;
        g.setColour (ih ? kRed : kPanel2);
        g.fillEllipse (ir.reduced (1.f));
        g.setColour (ih ? kBg : kInk);
        g.setFont (latin (14.f));
        g.drawText ("?", ir, juce::Justification::centred);
        g.setColour (kBg);
        g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
    }
    g.drawText ("DROP MIDI", dr.withTrimmedLeft (18.f).withTrimmedRight (18.f), juce::Justification::centred);
    juce::Path arrow;
    const float ax = dr.getRight() - 13.f, ay = dr.getCentreY();
    arrow.addTriangle (ax - 4.f, ay - 5.f, ax - 4.f, ay + 5.f, ax + 4.f, ay);
    g.fillPath (arrow);
}


// ---------------- preset bar ----------------
float Crimson8Editor::headerTextX() const
{
    // mirrors the wordmark layout in drawHeader
    const auto wordFont = latin (54.f).withExtraKerningFactor (0.03f);
    float x = 24.f + (float) juce::GlyphArrangement::getStringWidthInt (wordFont, "NEO") + 10.f + 52.f
                   + (float) juce::GlyphArrangement::getStringWidthInt (wordFont, "REDLINE");
    return x + 22.f;
}

std::vector<Crimson8Editor::PresetEntry> Crimson8Editor::presetList() const
{
    std::vector<PresetEntry> v;
    int n = 0; auto* fp = c8::factoryPresets (n);
    for (int i = 0; i < n; ++i) v.push_back ({ fp[i].name, i, {} });
    auto files = userFolder ("Sequences").findChildFiles (juce::File::findFiles, false, "*.nrseq");
    files.sort();
    for (auto& f : files) v.push_back ({ f.getFileNameWithoutExtension(), -1, f });
    return v;
}

void Crimson8Editor::loadPresetEntry (const PresetEntry& e)
{
    proc.captureForUndo();
    const bool ok = e.factory >= 0 ? proc.loadFactoryPreset (e.factory) : proc.loadSequence (e.file);
    proc.commitUndo();
    if (ok) wake();
    if (ok) { selected = 0; say ("LOADED  " + e.name.toUpperCase()); }
    else say ("COULD NOT LOAD " + e.name.toUpperCase());
    repaint();
}

void Crimson8Editor::stepPreset (int delta)
{
    const auto list = presetList();
    if (list.empty()) return;
    int cur = -1;
    for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].name == proc.presetName) cur = i;
    int next = cur < 0 ? (delta > 0 ? 0 : (int) list.size() - 1) : (cur + delta + (int) list.size()) % (int) list.size();
    loadPresetEntry (list[(size_t) next]);
}

void Crimson8Editor::showPresetMenu()
{
    const auto list = presetList();
    juce::PopupMenu m;
    m.setLookAndFeel (menuLook.get());
    m.addSectionHeader ("DEMO SEQUENCES");
    bool userHeader = false;
    for (int i = 0; i < (int) list.size(); ++i)
    {
        if (list[(size_t) i].factory < 0 && ! userHeader) { m.addSeparator(); m.addSectionHeader ("MY SEQUENCES"); userHeader = true; }
        m.addItem (juce::PopupMenu::Item (list[(size_t) i].name.toUpperCase()).setID (100 + i).setTicked (list[(size_t) i].name == proc.presetName));
    }
    m.addSeparator();
    m.addItem (1, "SAVE AS...");
    m.addItem (2, "LOAD FROM FILE...");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    m.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetComponent (this)
                                               .withTargetScreenArea (localAreaToGlobal (presetNameR))
                                               .withMinimumWidth (presetNameR.getWidth())),
                     [safe, list] (int r)
                     {
                         if (safe == nullptr || r <= 0) return;
                         if (r == 1) safe->saveSequenceAs();
                         else if (r == 2) safe->loadSequenceFrom();
                         else if (r - 100 < (int) list.size()) safe->loadPresetEntry (list[(size_t) (r - 100)]);
                     });
}

void Crimson8Editor::drawPresetBar (juce::Graphics& g)
{
    for (int k = 0; k < 2; ++k)
    {
        auto br = (k == 0 ? presetPrevR : presetNextR).toFloat();
        const bool hov = hover.kind == (k == 0 ? HitKind::PresetPrev : HitKind::PresetNext);
        g.setColour (hov ? kRed : kPanel2);
        g.fillRect (br);
        juce::Path tri;
        const float cx = br.getCentreX(), cy = br.getCentreY(), d = k == 0 ? -1.f : 1.f;
        tri.addTriangle (cx - 4.f * d, cy - 5.f, cx - 4.f * d, cy + 5.f, cx + 4.f * d, cy);
        g.setColour (hov ? kBg : kInk);
        g.fillPath (tri);
    }
    auto nr = presetNameR.toFloat();
    const bool hov = hover.kind == HitKind::PresetMenu;
    g.setColour (kBg);
    g.fillRect (nr);
    g.setColour (hov ? kRed : kRedDim);
    g.drawRect (nr, 1.f);
    g.setColour (kRed);
    g.fillRect (nr.withWidth (3.f));
    auto txt = nr.reduced (10.f, 0.f);
    auto arrow = txt.removeFromRight (12.f);
    txt.removeFromRight (6.f);
    g.setColour (kInk);
    g.setFont (latin (13.f).withExtraKerningFactor (0.05f));
    g.drawFittedText (proc.presetName.toUpperCase(), txt.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    juce::Path tri;
    tri.addTriangle (arrow.getCentreX() - 5.f, arrow.getCentreY() - 3.f, arrow.getCentreX() + 5.f, arrow.getCentreY() - 3.f, arrow.getCentreX(), arrow.getCentreY() + 4.f);
    g.setColour (kRed);
    g.fillPath (tri);
}


// ---------------- APPLY TO: per-slot settings ----------------
juce::String Crimson8Editor::slotValueText (const juce::String& id, const c8::Cell& c, bool& overridden) const
{
    const auto s = proc.currentSettings();
    auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.params.getParameter (id));
    if (id == "octave")    { overridden = c.octShift != 0; return "C" + juce::String (s.octave + c.octShift); }
    if (id == "velocity")  { overridden = c.vel > 0;       return juce::String (c.velocity (s)); }
    if (id == "voicing")   { overridden = c.voicing >= 0;  const int v = c.voicing >= 0 ? c.voicing : s.voicing; return prm->getText (prm->convertTo0to1 ((float) v), 32); }
    if (id == "inversion") { overridden = c.inversion >= 0; return juce::String (c.inversion >= 0 ? c.inversion : s.inversion); }
    return {};
}

void Crimson8Editor::stepSlot (const juce::String& id, int delta)
{
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    const auto s = proc.currentSettings();
    if (id == "octave")
    {
        // the slot's octave is an offset from the sequence octave (-3..+3), kept inside the plugin's range
        const int next = juce::jlimit (-1, 7, s.octave + c.octShift + delta);
        c.octShift = juce::jlimit (-3, 3, next - s.octave);
    }
    else if (id == "velocity")  c.vel = juce::jlimit (1, 127, c.velocity (s) + delta * 5);
    else if (id == "voicing")   c.voicing = juce::jlimit (0, 2, (c.voicing >= 0 ? c.voicing : s.voicing) + delta);
    else if (id == "inversion") c.inversion = juce::jlimit (0, 3, (c.inversion >= 0 ? c.inversion : s.inversion) + delta);
    editPattern (p);
}

void Crimson8Editor::resetSlotField (const juce::String& id)
{
    auto p = proc.getPattern();
    auto& c = p.cells[selected];
    if (id == "octave") c.octShift = 0;
    else if (id == "velocity") c.vel = 0;
    else if (id == "voicing") c.voicing = -1;
    else if (id == "inversion") c.inversion = -1;
    editPattern (p);
    say (id.toUpperCase() + " FOLLOWS THE SEQUENCE AGAIN");
}


// ---------------- transitions ----------------
namespace
{
const int kTrLens[] = { 1, 2, 3, 4, 6, 8, 12, 16 };   // in 16th notes
juce::String trLenText (int sixteenths)
{
    switch (sixteenths)
    {
        case 1: return "1/16"; case 2: return "1/8"; case 3: return "3/16"; case 4: return "1/4";
        case 6: return "3/8";  case 8: return "1/2"; case 12: return "3/4"; case 16: return "1 BAR";
        default: return juce::String (sixteenths) + "/16";
    }
}
const char* kTrJp[] = { "切替", "グリッチ", "スライド", "フェード", "ストラム", "テープ停止" };
const char* kTrHelp[] = {
    "STRAIGHT CHANGE, NO TRANSITION",
    "STUTTERS THE OUTGOING CHORD BEFORE THE CHANGE  //  GATE = HOW MUCH OF EACH STEP SOUNDS",
    "GLIDES INTO THE NEXT CHORD  //  DRAG THE DOTS, SET RANGE TO MATCH YOUR SYNTH",
    "FADES OUT AND BACK IN (CC11)  //  DRAG THE DOTS",
    "ROLLS THE NEXT CHORD'S NOTES IN ONE BY ONE",
    "PITCH AND VOLUME DIVE INTO THE CHANGE  //  DRAG THE LEFT DOT" };

// the popup: pick a transition type, then its settings. Glide (SLIDE), TAPE STOP and FADE get a small
// picture of the curve with draggable dots: left/right sets how long it takes, up/down how far it goes.
struct TransitionPanel : juce::Component
{
    TransitionPanel (Crimson8Editor& ed, int cellIndex, juce::String fromTo) : editor (ed), cell (cellIndex), title (std::move (fromTo))
    {
        setSize (372, 404);
        setWantsKeyboardFocus (true);
        const auto c = get();
        for (int t = c8::TrNumTypes - 1; t >= 1; --t) if (c.hasTr (t)) sel = t;   // the first effect that is on
    }

    c8::Cell get() const { return editor.processor().getPattern().cells[cell]; }
    void set (const std::function<void (c8::Cell&)>& f) const
    {
        auto p = editor.processor().getPattern();
        f (p.cells[cell]);
        editor.processor().setPattern (p);
        const_cast<TransitionPanel*> (this)->repaint();
        editor.repaint();
    }

    // the glide's natural distance: nearest way from the slot before to this slot's root, limited by the bend range
    struct SlideInfo { int range = 2; bool autoMode = true; int natural = 0; int naturalClamped = 0; int semis = 0; };
    SlideInfo slideInfo (const c8::Cell& c) const
    {
        SlideInfo si;
        const auto& ts = c.tr[std::max (1, sel)];
        si.range = c8::trBendRange (ts.a);
        const auto pat = editor.processor().getPattern();
        const auto& in = pat.cells[pat.previousCell (cell)];
        if (! in.isRest() && ! c.isRest())
        {
            int iv = ((c.root - in.root) % 12 + 12) % 12;
            if (iv > 6) iv -= 12;
            si.natural = iv;
        }
        si.naturalClamped = juce::jlimit (-si.range, si.range, si.natural);
        si.autoMode = ts.d == c8::kSlideAuto;
        si.semis = si.autoMode ? si.naturalClamped : juce::jlimit (-si.range, si.range, ts.d);
        return si;
    }

    static int snapLength (int sixteenths)
    {
        int best = kTrLens[0];
        for (int v : kTrLens) if (std::abs (v - sixteenths) < std::abs (best - sixteenths)) best = v;
        return best;
    }

    struct Row { juce::String label, value; std::function<void (int)> step; };
    std::vector<Row> rows() const
    {
        const auto c = get();
        std::vector<Row> r;
        if (sel <= 0) return r;
        const int t = sel;                 // the effect being edited
        const auto& ts = c.tr[t];
        auto lenRow = [&] {
            return Row { "LENGTH", trLenText (ts.len), [this, t] (int d) { set ([d, t] (c8::Cell& x) {
                int i = 0; while (i < 7 && kTrLens[i] < x.tr[t].len) ++i;
                x.tr[t].len = kTrLens[juce::jlimit (0, 7, i + d)]; }); } };
        };
        auto rangeRow = [&] {
            return Row { "BEND RANGE", juce::String::fromUTF8 ("±") + juce::String (c8::trBendRange (ts.a)), [this, t] (int d) { set ([d, t] (c8::Cell& x) {
                x.tr[t].a = juce::jlimit (0, 2, (x.tr[t].a < 0 ? 0 : x.tr[t].a) + d); }); } };
        };
        auto curveRow = [&] {
            return Row { "CURVE", c8::trCurveName (c8::trCurveOf (t, ts.c)), [this, t] (int d) { set ([d, t] (c8::Cell& x) {
                x.tr[t].c = juce::jlimit (0, (int) c8::CurveCount - 1, c8::trCurveOf (t, x.tr[t].c) + d); }); } };
        };
        switch (t)
        {
            case c8::TrGlitch:
                r.push_back (lenRow());
                r.push_back ({ "RATE", c8::trGlitchRateName (ts.a), [this] (int d) { set ([d] (c8::Cell& x) { auto& g = x.tr[c8::TrGlitch]; g.a = juce::jlimit (0, 4, (g.a < 0 ? 1 : g.a) + d); }); } });
                r.push_back ({ "GATE", juce::String (c8::trGlitchGatePct (ts.b)) + "%", [this] (int d) { set ([d] (c8::Cell& x) { auto& g = x.tr[c8::TrGlitch]; g.b = juce::jlimit (10, 90, c8::trGlitchGatePct (g.b) + d * 10); }); } });
                break;
            case c8::TrSlide:
            {
                r.push_back (lenRow());
                r.push_back (curveRow());
                const auto si = slideInfo (c);
                const juce::String amt = juce::String (si.semis > 0 ? "+" : "") + juce::String (si.semis) + " ST";
                r.push_back ({ "AMOUNT", si.autoMode ? "AUTO  " + amt : amt, [this] (int d) { set ([d, this] (c8::Cell& x) {
                    const auto info = slideInfo (x);
                    x.tr[c8::TrSlide].d = juce::jlimit (-info.range, info.range, info.semis + d); }); } });
                r.push_back (rangeRow());
                break;
            }
            case c8::TrTapeStop: r.push_back (lenRow()); r.push_back (curveRow()); r.push_back (rangeRow()); break;
            case c8::TrFade:
                r.push_back (lenRow());
                r.push_back (curveRow());
                r.push_back ({ "DEPTH", juce::String (c8::trFadeDepth (ts.a)) + "%", [this] (int d) { set ([d] (c8::Cell& x) { auto& f = x.tr[c8::TrFade]; f.a = juce::jlimit (10, 100, c8::trFadeDepth (f.a) + d * 10); }); } });
                break;
            case c8::TrStrum:
                r.push_back ({ "SPEED", juce::String (c8::trStrumMs (ts.a)) + " MS", [this] (int d) { set ([d] (c8::Cell& x) { auto& m = x.tr[c8::TrStrum]; m.a = juce::jlimit (10, 200, c8::trStrumMs (m.a) + d * 10); }); } });
                r.push_back ({ "DIRECTION", c8::trStrumDown (ts.b) ? "DOWN" : "UP", [this] (int) { set ([] (c8::Cell& x) { auto& m = x.tr[c8::TrStrum]; m.b = c8::trStrumDown (m.b) ? 0 : 1; }); } });
                break;
            default: break;
        }
        return r;
    }

    juce::Rectangle<int> typeRect (int t) const { return { 10 + (t % 3) * 118, 40 + (t / 3) * 34, 114, 30 }; }
    juce::Rectangle<int> boxR() const           { return { 10, 112, 352, 126 }; }
    juce::Rectangle<int> rowRect (int i) const  { return { 10, 246 + i * 34, 352, 30 }; }
    juce::Rectangle<int> autoR() const          { return { boxR().getRight() - 52, boxR().getY() + 5, 46, 16 }; }

    // the curve picture: time runs left to right and ends at the chord change (80% across), pitch or level runs up the side
    struct Geo { float x0, xb, unit, yc, halfH, yTop, yBot; };
    Geo geo() const
    {
        const auto b = boxR().toFloat().reduced (10.f, 8.f);
        Geo g;
        g.x0 = b.getX(); g.xb = b.getX() + b.getWidth() * 0.8f; g.unit = (g.xb - g.x0) / 16.f;
        g.yc = b.getCentreY(); g.halfH = b.getHeight() * 0.5f - 14.f; g.yTop = b.getY() + 14.f; g.yBot = b.getBottom() - 14.f;
        return g;
    }
    bool hasCurveBox (int type) const { return type == c8::TrSlide || type == c8::TrTapeStop || type == c8::TrFade; }
    juce::Rectangle<int> closeR (int t) const { auto r = typeRect (t); return r.removeFromRight (20).withHeight (16); }   // the small x on a chip that is on

    // the dot at the start of the curve, and the dot at its end (where the change happens)
    juce::Point<float> startDot (const c8::Cell& c) const
    {
        const auto g = geo();
        return { g.xb - (float) juce::jlimit (1, 16, c.tr[sel].len) * g.unit, sel == c8::TrFade ? g.yTop : g.yc };
    }
    juce::Point<float> endDot (const c8::Cell& c) const
    {
        const auto g = geo();
        if (sel == c8::TrFade) return { g.xb, g.yTop + (g.yBot - g.yTop) * (float) c8::trFadeDepth (c.tr[sel].a) / 100.f };
        const auto si = slideInfo (c);
        if (sel == c8::TrTapeStop) return { g.xb, g.yc + (float) std::min (12, si.range) / (float) si.range * g.halfH };
        return { g.xb, g.yc - (float) si.semis / (float) si.range * g.halfH };
    }

    void drawCurve (juce::Graphics& g, const c8::Cell& c)
    {
        const auto gm = geo();
        const auto a = startDot (c), b = endDot (c);
        const int curve = c8::trCurveOf (sel, c.tr[sel].c);
        const float rightEdge = boxR().toFloat().reduced (10.f, 8.f).getRight();

        juce::Path before, glide, after, drop;
        before.startNewSubPath (gm.x0, a.y); before.lineTo (a.x, a.y);
        glide.startNewSubPath (a.x, a.y);
        for (int i = 1; i <= 48; ++i)
        {
            const float t = (float) i / 48.f;
            glide.lineTo (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * (float) c8::trCurve (curve, t));
        }
        float afterY = b.y;
        if (sel == c8::TrTapeStop || (sel == c8::TrSlide && c.tr[sel].d != c8::kSlideAuto))
        {
            afterY = gm.yc;   // the bend springs back at the change
            drop.startNewSubPath (b.x, b.y); drop.lineTo (b.x, afterY);
        }
        if (sel == c8::TrFade)
        {
            // the next slot fades back in over the same length
            after.startNewSubPath (b.x, b.y);
            const float len = juce::jmin (rightEdge - b.x, (float) juce::jlimit (1, 16, c.tr[sel].len) * gm.unit);
            for (int i = 1; i <= 24; ++i) { const float t = (float) i / 24.f; after.lineTo (b.x + len * t, b.y + (gm.yTop - b.y) * (float) c8::trCurve (curve, t)); }
            after.lineTo (rightEdge, gm.yTop);
        }
        else
        {
            after.startNewSubPath (b.x, afterY); after.lineTo (rightEdge, afterY);
        }

        g.setColour (kGreyDim);
        g.drawLine (gm.x0, gm.yc, rightEdge, gm.yc, 1.f);                    // the starting level
        g.setColour (kRedDim);
        g.drawLine (gm.xb, gm.yTop - 6.f, gm.xb, gm.yBot + 6.f, 1.f);        // the chord change
        g.setColour (kGrey);
        g.setFont (mono (8.f));
        g.drawText ("CHANGE", (int) gm.xb - 24, (int) gm.yBot + 4, 48, 10, juce::Justification::centred);

        g.setColour (kInk.withAlpha (0.55f));
        g.strokePath (before, juce::PathStrokeType (2.f));
        g.strokePath (after, juce::PathStrokeType (2.f));
        if (! drop.isEmpty())
        {
            juce::Path dashed; const float d[] = { 3.f, 3.f };
            juce::PathStrokeType (1.5f).createDashedStroke (dashed, drop, d, 2);
            g.fillPath (dashed);
        }
        g.setColour (kRed);
        g.strokePath (glide, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // the dots
        auto dot = [&] (juce::Point<float> p, bool movable, bool lit)
        {
            g.setColour (kBg);
            g.fillEllipse (p.x - 6.f, p.y - 6.f, 12.f, 12.f);
            g.setColour (movable ? (lit ? kRedHot : kInk) : kGrey);
            g.drawEllipse (p.x - 6.f, p.y - 6.f, 12.f, 12.f, 2.f);
            if (movable) { g.setColour (lit ? kRedHot : kRed); g.fillEllipse (p.x - 2.5f, p.y - 2.5f, 5.f, 5.f); }
        };
        dot (a, true, dragging == 1 || hoverDot == 1);
        dot (b, sel != c8::TrTapeStop, dragging == 2 || hoverDot == 2);

        // readouts
        g.setFont (mono (9.5f));
        g.setColour (kInk);
        g.drawText ("LENGTH  " + trLenText (c.tr[sel].len), boxR().getX() + 8, boxR().getY() + 4, 150, 14, juce::Justification::centredLeft);
        if (sel == c8::TrSlide)
        {
            const auto si = slideInfo (c);
            g.drawText ("AMOUNT  " + juce::String (si.semis > 0 ? "+" : "") + juce::String (si.semis) + " ST", boxR().getX() + 130, boxR().getY() + 4, 120, 14, juce::Justification::centredLeft);
            const auto ar = autoR();
            g.setColour (si.autoMode ? kRed : kPanel2);
            g.fillRect (ar);
            g.setColour (si.autoMode ? kBg : kGrey);
            g.setFont (latin (10.f).withExtraKerningFactor (0.1f));
            g.drawText ("AUTO", ar, juce::Justification::centred);
            if (si.autoMode && si.natural != si.naturalClamped)
            {
                g.setColour (kRedHot);
                g.setFont (mono (8.5f));
                g.drawText ("NEXT ROOT IS " + juce::String (si.natural > 0 ? "+" : "") + juce::String (si.natural) + " ST AWAY  //  BEND RANGE LIMITS IT TO "
                                + juce::String (si.naturalClamped > 0 ? "+" : "") + juce::String (si.naturalClamped),
                            boxR().getX() + 8, boxR().getBottom() - 14, boxR().getWidth() - 16, 12, juce::Justification::centredLeft);
            }
            else if (si.autoMode && si.natural == 0)
            {
                g.setColour (kGrey);
                g.setFont (mono (8.5f));
                g.drawText ("SAME ROOT, SO AUTO STAYS PUT  //  DRAG THE RIGHT DOT TO SET AN AMOUNT",
                            boxR().getX() + 8, boxR().getBottom() - 14, boxR().getWidth() - 16, 12, juce::Justification::centredLeft);
            }
        }
        else if (sel == c8::TrFade)
            g.drawText ("DEPTH  " + juce::String (c8::trFadeDepth (c.tr[sel].a)) + "%", boxR().getX() + 130, boxR().getY() + 4, 120, 14, juce::Justification::centredLeft);
        else
            g.drawText ("DIVES " + juce::String (std::min (12, c8::trBendRange (c.tr[sel].a))) + " ST", boxR().getX() + 130, boxR().getY() + 4, 120, 14, juce::Justification::centredLeft);
    }

    // nothing chosen: a plain cut, or a hint to pick the effect to edit
    void drawEmpty (juce::Graphics& g, const c8::Cell& c)
    {
        const auto gm = geo();
        const float rightEdge = boxR().toFloat().reduced (10.f, 8.f).getRight();
        g.setColour (kGreyDim);
        g.drawLine (gm.x0, gm.yc, rightEdge, gm.yc, 1.f);
        g.setColour (kRedDim);
        g.drawLine (gm.xb, gm.yTop - 6.f, gm.xb, gm.yBot + 6.f, 1.f);
        g.setColour (kGrey);
        g.setFont (mono (8.f));
        g.drawText ("CHANGE", (int) gm.xb - 24, (int) gm.yBot + 4, 48, 10, juce::Justification::centred);
        g.setColour (kInk.withAlpha (0.55f));
        g.fillRect (gm.x0, gm.yc - 4.f, gm.xb - gm.x0, 8.f);
        g.fillRect (gm.xb, gm.yc - 4.f, rightEdge - gm.xb, 8.f);
        g.setColour (kGrey);
        g.setFont (mono (9.5f));
        g.drawText (c.hasAnyTr() ? "PICK AN EFFECT ABOVE TO SEE ITS SETTINGS" : "A PLAIN CUT: NOTHING ADDED", boxR().withTrimmedTop (6), juce::Justification::centredTop);
    }

    // a still picture for the types with nothing to drag
    void drawSketch (juce::Graphics& g, const c8::Cell& c)
    {
        const auto gm = geo();
        const float rightEdge = boxR().toFloat().reduced (10.f, 8.f).getRight();
        g.setColour (kGreyDim);
        g.drawLine (gm.x0, gm.yc, rightEdge, gm.yc, 1.f);
        g.setColour (kRedDim);
        g.drawLine (gm.xb, gm.yTop - 6.f, gm.xb, gm.yBot + 6.f, 1.f);
        g.setColour (kGrey);
        g.setFont (mono (8.f));
        g.drawText ("CHANGE", (int) gm.xb - 24, (int) gm.yBot + 4, 48, 10, juce::Justification::centred);
        g.setColour (kRed);
        const float h = 22.f;
        if (sel == c8::TrGlitch)
        {
            const float quarter = gm.unit * 4.f;
            const float start = gm.xb - (float) c.tr[sel].len * gm.unit;
            g.setColour (kInk.withAlpha (0.55f));
            g.fillRect (gm.x0, gm.yc - h * 0.5f, start - gm.x0, h);
            g.setColour (kRed);
            const float r = (float) c8::trGlitchRate (c.tr[sel].a) * quarter;
            for (float x = start; x < gm.xb - 1.f; x += r) g.fillRect (x, gm.yc - h * 0.5f, juce::jmin (r * (float) c8::trGlitchGate (c.tr[sel].b), gm.xb - x), h);
            g.setColour (kInk.withAlpha (0.55f));
            g.fillRect (gm.xb, gm.yc - h * 0.5f, rightEdge - gm.xb, h);
        }
        else if (sel == c8::TrStrum)
        {
            g.setColour (kInk.withAlpha (0.55f));
            g.fillRect (gm.x0, gm.yc - 4.f, gm.xb - gm.x0, 8.f);
            const float gap = juce::jlimit (4.f, 14.f, (float) c8::trStrumMs (c.tr[sel].a) / 200.f * 36.f);
            const bool down = c8::trStrumDown (c.tr[sel].b);
            g.setColour (kRed);
            for (int k = 0; k < 4; ++k)
            {
                const float y = gm.yc + (down ? -1 : 1) * (1.5f - (float) k) * 14.f;
                const float x = gm.xb + (float) k * gap;
                g.fillRect (x, y - 4.f, rightEdge - x, 8.f);
            }
        }
        else
        {
            g.setColour (kInk.withAlpha (0.55f));
            g.fillRect (gm.x0, gm.yc - 4.f, gm.xb - gm.x0, 8.f);
            g.setColour (kRed);
            g.fillRect (gm.xb, gm.yc - 4.f - 12.f, rightEdge - gm.xb, 8.f);
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto c = get();
        g.setColour (kRed);
        g.fillRect (0, 6, 4, 18);
        g.setColour (kInk);
        g.setFont (latin (15.f).withExtraKerningFactor (0.12f));
        g.drawText ("TRANSITION", 12, 4, 120, 22, juce::Justification::centredLeft);
        g.setColour (kRed);
        g.setFont (jp (10.f));
        const int tw = juce::GlyphArrangement::getStringWidthInt (latin (15.f).withExtraKerningFactor (0.12f), "TRANSITION");
        g.drawText (juce::String::fromUTF8 ("遷移"), 12 + tw + 8, 4, 40, 22, juce::Justification::centredLeft);
        g.setColour (kGrey);
        g.setFont (mono (9.5f));
        g.drawText (title, 150, 4, 212, 22, juce::Justification::centredRight);

        for (int t = 0; t < c8::TrNumTypes; ++t)
        {
            // an effect that is on is filled; the one whose settings are shown below is the bright one. CUT is lit when nothing is on.
            auto r = typeRect (t).toFloat();
            const bool on = t == 0 ? ! c.hasAnyTr() : c.hasTr (t);
            const bool shown = sel == t;
            const bool hov = hoverType == t;
            g.setColour (on ? (shown ? kRed : kRed.withAlpha (0.55f)) : (hov ? kPanel2.brighter (0.25f) : kPanel2));
            g.fillRect (r);
            if (shown && on) { g.setColour (kInk); g.drawRect (r, 1.5f); }
            g.setColour (on ? kBg : kInk);
            g.setFont (latin (13.f).withExtraKerningFactor (0.08f));
            g.drawText (c8::trName (t), r.withTrimmedBottom (9.f), juce::Justification::centred);
            g.setColour (on ? kBg.withAlpha (0.75f) : kRed);
            g.setFont (jp (8.f, false));
            g.drawText (juce::String::fromUTF8 (kTrJp[t]), r.withTrimmedTop (17.f), juce::Justification::centred);
            if (t > 0 && on)
            {
                // the little x takes this effect off again
                const auto x = closeR (t).toFloat();
                const bool xh = hoverClose == t;
                g.setColour (xh ? kBg : kBg.withAlpha (0.45f));
                g.fillRect (x);
                g.setColour (xh ? kRedHot : kInk);
                g.setFont (latin (11.f));
                g.drawText (juce::String::fromUTF8 ("×"), x, juce::Justification::centred);
            }
        }

        // the picture
        g.setColour (kBg);
        g.fillRect (boxR());
        g.setColour (kRedDim);
        g.drawRect (boxR(), 1);
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (boxR().reduced (1));
            if (sel <= 0) drawEmpty (g, c); else if (hasCurveBox (sel)) drawCurve (g, c); else drawSketch (g, c);
        }

        const auto rs = rows();
        for (int i = 0; i < (int) rs.size(); ++i)
        {
            auto r = rowRect (i);
            g.setColour (kInk);
            g.setFont (latin (12.f).withExtraKerningFactor (0.1f));
            g.drawText (rs[(size_t) i].label, r.withWidth (130), juce::Justification::centredLeft);
            auto minus = r.withX (r.getRight() - 210).withWidth (30), plus = r.withX (r.getRight() - 30).withWidth (30);
            auto val = juce::Rectangle<int> (minus.getRight() + 4, r.getY(), plus.getX() - minus.getRight() - 8, r.getHeight());
            g.setColour (kBg); g.fillRect (val);
            g.setColour (kRedDim); g.drawRect (val, 1);
            g.setColour (kInk); g.setFont (mono (12.5f));
            g.drawText (rs[(size_t) i].value, val, juce::Justification::centred);
            for (int k = 0; k < 2; ++k)
            {
                auto b = (k == 0 ? minus : plus);
                const bool hov = hoverRow == i && hoverSide == (k == 0 ? -1 : 1);
                g.setColour (hov ? kRed : kPanel2); g.fillRect (b);
                g.setColour (hov ? kBg : kInk); g.setFont (latin (17.f));
                g.drawText (k == 0 ? "-" : "+", b, juce::Justification::centred);
            }
        }
        g.setColour (kGrey);
        g.setFont (mono (9.f));
        g.drawFittedText (sel <= 0 ? juce::String (c.hasAnyTr() ? "CLICK AN EFFECT TO EDIT IT  //  X TAKES IT OFF" : "CLICK ONE OR MORE EFFECTS  //  THEY STACK, EACH WITH ITS OWN SETTINGS")
                                    : juce::String (kTrHelp[juce::jlimit (0, (int) c8::TrNumTypes - 1, sel)]) + (c.numTr() > 1 ? "  //  " + juce::String (c.numTr()) + " EFFECTS ON" : juce::String()),
                          10, getHeight() - 22, 352, 16, juce::Justification::centredLeft, 1, 0.8f);
    }

    void hit (juce::Point<int> p, int& type, int& row, int& side) const
    {
        type = row = -1; side = 0;
        for (int t = 0; t < c8::TrNumTypes; ++t) if (typeRect (t).contains (p)) type = t;
        const int n = (int) rows().size();
        for (int i = 0; i < n; ++i)
        {
            auto r = rowRect (i);
            if (r.withX (r.getRight() - 210).withWidth (30).contains (p)) { row = i; side = -1; }
            if (r.withX (r.getRight() - 30).withWidth (30).contains (p))  { row = i; side = 1; }
        }
    }

    // which dot is under the pointer: 1 = start (length), 2 = end (amount or depth)
    int dotAt (juce::Point<int> p, const c8::Cell& c) const
    {
        if (! hasCurveBox (sel)) return 0;
        const auto pf = p.toFloat();
        if (endDot (c).getDistanceFrom (pf) <= 10.f && sel != c8::TrTapeStop) return 2;
        if (startDot (c).getDistanceFrom (pf) <= 10.f) return 1;
        return 0;
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        hit (e.getPosition(), hoverType, hoverRow, hoverSide);
        hoverClose = -1;
        { const auto c = get(); for (int t = 1; t < c8::TrNumTypes; ++t) if (c.hasTr (t) && closeR (t).contains (e.getPosition())) hoverClose = t; }
        hoverDot = dotAt (e.getPosition(), get());
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override { hoverType = hoverRow = hoverClose = -1; hoverSide = 0; hoverDot = 0; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto c = get();
        if (sel == c8::TrSlide && autoR().contains (e.getPosition()))
        {
            const auto si = slideInfo (c);
            set ([si] (c8::Cell& x) { x.tr[c8::TrSlide].d = si.autoMode ? si.semis : c8::kSlideAuto; });   // manual starts where AUTO was
            return;
        }
        dragging = dotAt (e.getPosition(), c);
        if (dragging != 0) { mouseDrag (e); return; }
        int t, r, sd; hit (e.getPosition(), t, r, sd);
        if (t >= 0)
        {
            const auto cc = get();
            if (t == 0) { set ([] (c8::Cell& x) { x.clearTr(); }); sel = 0; }                                   // CUT: take everything off
            else if (cc.hasTr (t) && closeR (t).contains (e.getPosition()))
            {
                set ([t] (c8::Cell& x) { x.removeTr (t); });                                                     // the x: take just this one off
                if (sel == t) { sel = 0; const auto n = get(); for (int k = 1; k < c8::TrNumTypes; ++k) if (n.hasTr (k)) { sel = k; break; } }
            }
            else
            {
                if (! cc.hasTr (t)) set ([t] (c8::Cell& x) { x.addTr (t); });                                    // a new effect stacks onto the others
                sel = t;
                repaint();
            }
        }
        else if (r >= 0) { auto rs = rows(); if (r < (int) rs.size()) rs[(size_t) r].step (sd); }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging == 0) return;
        const auto c = get();
        const auto g = geo();
        if (dragging == 1)
        {
            const int len = snapLength ((int) std::lround ((g.xb - (float) e.x) / g.unit));
            if (len != c.tr[sel].len) set ([len, t = sel] (c8::Cell& x) { x.tr[t].len = len; });
        }
        else if (sel == c8::TrSlide)
        {
            const auto si = slideInfo (c);
            const int semis = juce::jlimit (-si.range, si.range, (int) std::lround ((g.yc - (float) e.y) / g.halfH * (float) si.range));
            if (c.tr[sel].d != semis) set ([semis] (c8::Cell& x) { x.tr[c8::TrSlide].d = semis; });
        }
        else if (sel == c8::TrFade)
        {
            const float f = juce::jlimit (0.f, 1.f, ((float) e.y - g.yTop) / (g.yBot - g.yTop));
            const int depth = juce::jlimit (10, 100, 10 * (int) std::lround (f * 10.f));
            if (c8::trFadeDepth (c.tr[sel].a) != depth) set ([depth] (c8::Cell& x) { x.tr[c8::TrFade].a = depth; });
        }
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = 0; repaint(); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss(); return true; }
        return false;
    }
    void parentHierarchyChanged() override { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<TransitionPanel> (this)] { if (sp) sp->grabKeyboardFocus(); }); }

    Crimson8Editor& editor;
    int cell;
    juce::String title;
    int hoverType = -1, hoverRow = -1, hoverSide = 0, hoverDot = 0, hoverClose = -1, dragging = 0;
    int sel = 0;   // the effect whose settings and picture are shown (0 = none)
};
} // namespace

// the "?" next to DROP MIDI: what it does, and how to record with Logic instead
struct DropInfoPanel : juce::Component
{
    DropInfoPanel() { setSize (440, 396); setWantsKeyboardFocus (true); }
    void paint (juce::Graphics& g) override
    {
        int y = 4;
        auto heading = [&] (const char* en, const char* ja)
        {
            g.setColour (kRed); g.fillRect (0, y + 2, 4, 18);
            g.setColour (kInk); g.setFont (latin (15.f).withExtraKerningFactor (0.12f));
            g.drawText (en, 12, y, 300, 22, juce::Justification::centredLeft);
            const int w = juce::GlyphArrangement::getStringWidthInt (latin (15.f).withExtraKerningFactor (0.12f), en);
            g.setColour (kRed); g.setFont (jp (10.f));
            g.drawText (juce::String::fromUTF8 (ja), 22 + w, y, 120, 22, juce::Justification::centredLeft);
            y += 28;
        };
        auto line = [&] (const juce::String& txt, int h)
        {
            g.setColour (kRed); g.fillRect (12, y + 6, 4, 4);
            g.setColour (kInk); g.setFont (mono (10.5f));
            g.drawFittedText (txt, 24, y, getWidth() - 28, h, juce::Justification::topLeft, 4, 1.f);
            y += h + 4;
        };
        heading ("1  BUILD IT", "作る");
        line ("Pick chords in NEO // REDLINE. It plays them through this track's instrument whenever Logic plays. Space starts and stops its own preview.", 28);
        y += 4;
        heading ("2  DROP IT", "書き出し");
        line ("Click DROP MIDI. The sequence lands as a normal MIDI region on the SELECTED track at the PLAYHEAD, or straight after a region that's already there.", 28);
        line ("Includes chords, keyboard edits, per-slot settings, transitions and sidechain shapes. You can also drag the handle onto any track.", 28);
        line ("Uses NEO REDLINE Helper: allow it once in System Settings > Privacy & Security > Accessibility, and leave the mouse and keyboard alone for the few seconds it takes.", 40);
        y += 4;
        heading ("3  RECORD IT LIVE", "録音");
        line ("Click REC TAKE, then start and stop Logic's transport. NEO captures the notes and changes it actually plays. Space only previews.", 28);
        line ("Click TAKE READY to place or save the recorded MIDI.", 14);
        y += 4;
        heading ("AFTERWARDS", "その後");
        line ("After placing a live take, choose Standby for timeline playback in the take menu so NEO doesn't double the region. Click ON TIMELINE to wake NEO again.", 40);
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss(); return true; }
        return false;
    }
    void parentHierarchyChanged() override { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<DropInfoPanel> (this)] { if (sp) sp->grabKeyboardFocus(); }); }
};

void Crimson8Editor::showDropInfo()
{
    auto& box = juce::CallOutBox::launchAsynchronously (std::make_unique<DropInfoPanel>(), infoR, this);
    box.setLookAndFeel (menuLook.get());
}

std::vector<Crimson8Editor::TrIcon> Crimson8Editor::transitionIcons (const c8::Pattern& pat) const
{
    std::vector<TrIcon> v;
    const int len = proc.getLength();
    for (int m = 0; m < len; ++m)
    {
        const auto mr = measureRects[m].toFloat();
        const int div = pat.division[m];
        const float sw = mr.getWidth() / div;
        for (int s = 0; s < div; ++s)
        {
            const float x = s == 0 ? mr.getX() - 3.f : mr.getX() + s * sw - 1.5f;
            v.push_back ({ m * 4 + s * (4 / div), { x + (m == 0 && s == 0 ? 8.f : 0.f), mr.getBottom() - 30.f }, m == 0 && s == 0 });
        }
    }
    return v;
}

void Crimson8Editor::drawTransitionIcons (juce::Graphics& g, const c8::Pattern& pat)
{
    for (const auto& ic : transitionIcons (pat))
    {
        const auto& c = pat.cells[ic.cell];
        const bool set = c.hasAnyTr();
        const bool hov = hover.kind == HitKind::Transition && hover.a == ic.cell;
        const bool open = popupCell == ic.cell;
        const float r = set || hov || open ? 8.f : 6.f;
        juce::Path d;
        d.addQuadrilateral (ic.centre.x, ic.centre.y - r, ic.centre.x + r, ic.centre.y, ic.centre.x, ic.centre.y + r, ic.centre.x - r, ic.centre.y);
        g.setColour (kBg);
        g.fillPath (d);
        if (set || open) { g.setColour (open ? kRedHot : kRed); g.fillPath (d); }
        g.setColour (hov || open ? kRedHot : (set ? kInk : kGrey));
        g.strokePath (d, juce::PathStrokeType (1.2f));
        if (set)
        {
            g.setColour (kBg);
            g.setFont (latin (9.f));
            // one effect: its first letter; several: how many
            int only = 0; for (int t = 1; t < c8::TrNumTypes; ++t) if (c.hasTr (t)) only = t;
            g.drawText (c.numTr() > 1 ? juce::String (c.numTr()) : juce::String::charToString (c8::trName (only)[0]), juce::Rectangle<float> (ic.centre.x - 6.f, ic.centre.y - 6.f, 12.f, 12.f), juce::Justification::centred);
        }
    }
}

// ---------------- update from inside the app (the standalone app) ----------------
bool Crimson8Editor::hasUpdater() const
{
   #if NR_SYNTH
    return proc.updater != nullptr;
   #else
    return false;
   #endif
}

juce::String Crimson8Editor::updateLabel() const
{
   #if NR_SYNTH
    if (proc.updater == nullptr) return {};
    const auto& u = *proc.updater;
    switch (u.state())
    {
        case c8::Updater::Checking:    return "CHECKING FOR UPDATES...";
        case c8::Updater::Available:   return "UPDATE AVAILABLE: V" + u.info().version.toUpperCase() + "   -   CLICK TO UPDATE";
        case c8::Updater::Downloading: return "DOWNLOADING THE UPDATE  " + juce::String (juce::roundToInt (u.progress() * 100.f)) + " %";
        case c8::Updater::Ready:       return "OPENING THE INSTALLER...";
        default:                       return u.versionIsKnown() ? "V" + u.currentVersion().toUpperCase() + "   -   CHECK FOR UPDATES" : juce::String ("DEVELOPMENT BUILD");
    }
   #else
    return {};
   #endif
}

void Crimson8Editor::clickUpdate()
{
   #if NR_SYNTH
    if (proc.updater == nullptr) return;
    auto& u = *proc.updater;
    switch (u.state())
    {
        case c8::Updater::Available: showUpdateMenu(); break;
        case c8::Updater::Checking:
        case c8::Updater::Downloading: break;
        case c8::Updater::Ready: finishUpdate(); break;
        default:
            if (! u.versionIsKnown()) { say ("THIS IS A DEVELOPMENT BUILD  //  IT DOES NOT CHECK FOR UPDATES"); break; }
            updateManual = true;
            u.check();
            say ("CHECKING FOR UPDATES...");
            break;
    }
   #endif
}

void Crimson8Editor::showUpdateMenu()
{
   #if NR_SYNTH
    if (proc.updater == nullptr) return;
    const auto i = proc.updater->info();
    juce::PopupMenu m;
    m.setLookAndFeel (menuLook.get());
    m.addSectionHeader ("VERSION " + i.version.toUpperCase() + " IS OUT  (THIS IS " + proc.updater->currentVersion().toUpperCase() + ")");
    if (i.assetUrl.isNotEmpty())
        m.addItem (1, "UPDATE NOW   -   downloads the app installer, opens it, and closes this app so it can be replaced");
    else
        m.addItem (1, "OPEN THE DOWNLOAD PAGE   -   this release has no Mac app installer");
    m.addItem (2, "WHAT'S NEW   -   open the release notes in your browser");
    m.addItem (3, "NOT NOW");
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    m.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetComponent (this)
                                               .withTargetScreenArea (localAreaToGlobal (updateR))
                                               .withMinimumWidth (updateR.getWidth())),
                     [safe, i] (int result)
                     {
                         if (safe == nullptr || result <= 0 || safe->proc.updater == nullptr) return;
                         if (result == 1 && i.assetUrl.isNotEmpty()) { safe->updateManual = true; safe->proc.updater->download(); safe->say ("DOWNLOADING THE UPDATE..."); }
                         else if (result == 1 || result == 2) juce::URL (i.pageUrl).launchInDefaultBrowser();
                     });
   #endif
}

void Crimson8Editor::pollUpdater()
{
   #if NR_SYNTH
    if (proc.updater == nullptr) return;
    const int st = (int) proc.updater->state();
    if (st == lastUpdateState) return;
    const int before = lastUpdateState;
    lastUpdateState = st;
    switch (st)
    {
        case c8::Updater::UpToDate:
            if (updateManual) say ("UP TO DATE  //  V" + proc.updater->currentVersion().toUpperCase() + " IS THE LATEST");
            updateManual = false;
            break;
        case c8::Updater::Available:
            if (updateManual) showUpdateMenu();
            updateManual = false;
            break;
        case c8::Updater::Failed:
            if (updateManual || before == (int) c8::Updater::Downloading) say (proc.updater->message());
            updateManual = false;
            break;
        case c8::Updater::Ready: finishUpdate(); break;
        default: break;
    }
   #endif
}

void Crimson8Editor::finishUpdate()
{
   #if NR_SYNTH
    if (proc.updater == nullptr || installerLaunched) return;
    installerLaunched = true;
    say ("OPENING THE INSTALLER  //  THIS APP CLOSES SO IT CAN BE REPLACED. OPEN IT AGAIN WHEN THE INSTALLER IS DONE");
    const auto pkg = proc.updater->downloaded();
    juce::Timer::callAfterDelay (1200, [pkg]
    {
        c8::Updater::openInstaller (pkg);
        juce::Timer::callAfterDelay (1500, [] { juce::JUCEApplicationBase::quit(); });
    });
   #endif
}

void Crimson8Editor::nudgeBpm (double delta)
{
    proc.setPreviewBpm (proc.getPreviewBpm() + delta);
    repaint();
}

void Crimson8Editor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (fileMode && bpmNumR.expanded (30, 0).contains (e.getPosition()) && w.deltaY != 0.f)
        nudgeBpm ((w.deltaY > 0.f ? 1.0 : -1.0) * (e.mods.isShiftDown() ? 10.0 : 1.0));
    else
        juce::Component::mouseWheelMove (e, w);
}

// double-click on the tempo: type a value
struct BpmEntryPanel : juce::Component, juce::TextEditor::Listener
{
    BpmEntryPanel (Crimson8Processor& p, juce::Component::SafePointer<Crimson8Editor> ed) : proc (p), editor (ed)
    {
        setSize (150, 66);
        edit.setFont (mono (20.f));
        edit.setColour (juce::TextEditor::backgroundColourId, kBg);
        edit.setColour (juce::TextEditor::textColourId, kInk);
        edit.setColour (juce::TextEditor::highlightColourId, kRed);
        edit.setColour (juce::TextEditor::highlightedTextColourId, kBg);
        edit.setColour (juce::TextEditor::outlineColourId, kRedDim);
        edit.setColour (juce::TextEditor::focusedOutlineColourId, kRed);
        edit.setJustification (juce::Justification::centred);
        edit.setInputRestrictions (6, "0123456789.");
        edit.setText (juce::String (proc.getPreviewBpm(), 1), false);
        edit.addListener (this);
        addAndMakeVisible (edit);
        edit.setBounds (12, 28, getWidth() - 24, 30);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (kRed); g.fillRect (12, 8, 4, 14);
        g.setColour (kInk); g.setFont (latin (13.f).withExtraKerningFactor (0.12f));
        g.drawText ("TEMPO (BPM)", 22, 6, 120, 18, juce::Justification::centredLeft);
    }
    void textEditorReturnKeyPressed (juce::TextEditor& t) override
    {
        const double v = t.getText().getDoubleValue();
        if (v >= 20.0) proc.setPreviewBpm (v);
        if (editor != nullptr) editor->repaint();
        if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
    }
    void textEditorEscapeKeyPressed (juce::TextEditor&) override { if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss(); }
    void parentHierarchyChanged() override
    {
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<BpmEntryPanel> (this)] { if (sp) { sp->edit.grabKeyboardFocus(); sp->edit.selectAll(); } });
    }
    Crimson8Processor& proc;
    juce::Component::SafePointer<Crimson8Editor> editor;
    juce::TextEditor edit;
};

void Crimson8Editor::showBpmEntry()
{
    auto& box = juce::CallOutBox::launchAsynchronously (std::make_unique<BpmEntryPanel> (proc, juce::Component::SafePointer<Crimson8Editor> (this)), bpmNumR, this);
    box.setLookAndFeel (menuLook.get());
}

void Crimson8Editor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto h = hitTest (e.getPosition());
    if (h.kind == HitKind::Bpm && h.a == 0) { showBpmEntry(); return; }
    if (h.kind != HitKind::Transition) return;
    for (const auto& ic : transitionIcons (proc.getPattern()))
        if (ic.cell == h.a) { showTransitionPopup (ic.cell, ic.centre); break; }
}

void Crimson8Editor::showTransitionPopup (int cell, juce::Point<float> at)
{
    // "C -> G" (or the loop wrap) so it's clear which change this is
    const auto pat = proc.getPattern();
    int prev = -1;
    {
        // the slot that plays just before this one in the loop
        std::vector<int> order;
        for (int m = 0; m < proc.getLength(); ++m)
            for (int s = 0; s < pat.division[m]; ++s) order.push_back (m * 4 + s * (4 / pat.division[m]));
        for (size_t i = 0; i < order.size(); ++i)
            if (order[i] == cell) prev = order[(i + order.size() - 1) % order.size()];
    }
    auto name = [&pat] (int ci) { const auto& c = pat.cells[ci]; return c.isRest() ? juce::String ("REST") : juce::String (c8::noteName (c.root)); };
    juce::String title = (prev >= 0 ? name (prev) : juce::String ("?")) + "  ->  " + name (cell);
    if (prev > cell) title << "  (LOOP)";

    popupCell = cell;
    auto content = std::make_unique<TransitionPanel> (*this, cell, title);
    auto& box = juce::CallOutBox::launchAsynchronously (std::move (content),
                                                       juce::Rectangle<int> ((int) at.x - 8, (int) at.y - 8, 16, 16), this);
    box.setLookAndFeel (menuLook.get());
    box.setArrowSize (10.f);
    juce::Component::SafePointer<Crimson8Editor> safe (this);
    struct Watch : juce::ComponentListener
    {
        juce::Component::SafePointer<Crimson8Editor> ed;
        void componentBeingDeleted (juce::Component& c) override { if (ed) { ed->popupCell = -1; ed->repaint(); } c.removeComponentListener (this); delete this; }
    };
    auto* w = new Watch(); w->ed = safe;
    box.addComponentListener (w);
}


// ---------------- OUTPUT column ----------------
void Crimson8Editor::setFaderFromY (int which, int y)
{
    const auto r = faderR[which];
    const float x = juce::jlimit (0.f, 1.f, (float) (r.getBottom() - y) / (float) r.getHeight());
    auto* prm = proc.params.getParameter (which == 0 ? "mix" : "level");
    prm->setValueNotifyingHost (x);   // both run 0..100, so the fader position is the normalised value
    repaint();
}

void Crimson8Editor::drawOutput (juce::Graphics& g)
{
    // section header, narrow: just the title bar and the red rail
    auto hr = outputR.withHeight (26).toFloat();
    g.setColour (kRed); g.fillRect (hr.withWidth (5.f));
    g.setColour (kInk); g.setFont (latin (15.f).withExtraKerningFactor (0.1f));
    g.drawText ("OUTPUT", hr.withTrimmedLeft (10.f), juce::Justification::centredLeft);
    g.setColour (kGreyDim); g.drawLine (hr.getX(), hr.getBottom(), hr.getRight(), hr.getBottom(), 1.f);
    g.setColour (kRed); g.setFont (jp (9.f));
    g.drawText (juce::String::fromUTF8 ("出力"), outputR.withY (outputR.getY() + 28).withHeight (14), juce::Justification::centred);

    const int mix = (int) proc.params.getRawParameterValue ("mix")->load();
    const int level = (int) proc.params.getRawParameterValue ("level")->load();
    for (int i = 0; i < 2; ++i)
    {
        const auto r = faderR[i].toFloat();
        const bool hov = (hover.kind == HitKind::Fader && hover.a == i) || draggingFader == i;
        const float v = (i == 0 ? mix : level) / 100.f;

        // label + value above the fader
        g.setColour (kInk); g.setFont (latin (12.f).withExtraKerningFactor (0.12f));
        g.drawText (i == 0 ? "MIX" : "LEVEL", juce::Rectangle<float> ((float) outputR.getX(), r.getY() - 30.f, (float) outputR.getWidth(), 14.f), juce::Justification::centred);
        juce::String val = i == 0 ? (mix == 50 ? juce::String ("BOTH") : (mix > 50 ? "WET " + juce::String (100 - (100 - mix) * 2) : "DRY " + juce::String (100 - mix * 2)))
                                  : juce::String (level) + "%";
        if (i == 0 && mix > 50) val = "WET " + juce::String ((mix - 50) * 2) + "%";
        if (i == 0 && mix < 50) val = "DRY " + juce::String ((50 - mix) * 2) + "%";
        g.setColour (hov ? kRedHot : kRed); g.setFont (mono (9.5f));
        g.drawText (val, juce::Rectangle<float> ((float) outputR.getX(), r.getY() - 16.f, (float) outputR.getWidth(), 12.f), juce::Justification::centred);

        // track
        g.setColour (kBg); g.fillRect (r);
        g.setColour (hov ? kRed : kRedDim); g.drawRect (r, 1.f);
        // tick marks
        g.setColour (kGreyDim);
        for (int k = 1; k < 10; ++k) { const float ty = r.getBottom() - r.getHeight() * k / 10.f; g.drawLine (r.getX() + 3.f, ty, r.getX() + 7.f, ty, 1.f); }
        const float yv = r.getBottom() - r.getHeight() * v;
        if (i == 0)
        {
            // MIX is bipolar: fill from the centre towards the side that's winning
            const float yc = r.getCentreY();
            g.setColour (kRed.withAlpha (0.85f));
            g.fillRect (juce::Rectangle<float> (r.getX() + 1.f, std::min (yc, yv), r.getWidth() - 2.f, std::abs (yc - yv)));
            g.setColour (kGrey); g.drawLine (r.getX(), yc, r.getRight(), yc, 1.f);
            g.setFont (mono (8.f)); g.setColour (kGrey);
            g.drawText ("WET", r.withY (r.getY() - 0.f).withHeight (11.f).translated (0.f, 2.f), juce::Justification::centred);
            g.drawText ("DRY", r.withY (r.getBottom() - 13.f).withHeight (11.f), juce::Justification::centred);
        }
        else
        {
            hazard (g, juce::Rectangle<float> (r.getX() + 1.f, yv, r.getWidth() - 2.f, r.getBottom() - yv - 1.f), kRed, kRedDim, 6.f);
        }
        if (i == 1)
        {
            // what LEVEL drives: click to cycle
            const int lm = (int) proc.params.getRawParameterValue ("levelMode")->load();
            const bool mh = hover.kind == HitKind::LevelMode;
            auto mr = levelModeR.toFloat();
            g.setColour (mh ? kRed : kPanel2); g.fillRect (mr);
            g.setColour (kRedDim); g.drawRect (mr, 1.f);
            g.setColour (mh ? kBg : kInk); g.setFont (mono (9.f));
            g.drawText (lm == 0 ? "VIA VEL" : lm == 1 ? "VIA CC7" : "VIA CC11", mr, juce::Justification::centred);
        }
        // thumb
        g.setColour (kInk);
        g.fillRect (juce::Rectangle<float> (r.getX() - 6.f, yv - 3.f, r.getWidth() + 12.f, 6.f));
        g.setColour (kBg);
        g.drawLine (r.getX() - 4.f, yv, r.getRight() + 4.f, yv, 1.f);
    }
}


#if NR_SYNTH
void Crimson8Editor::startTestNote (int note)
{
    stopTestNote();
    proc.testKey (note, true);
    heldTestNote = note;
    repaint();
}

void Crimson8Editor::stopTestNote()
{
    if (heldTestNote < 0) return;
    proc.testKey (heldTestNote, false);
    heldTestNote = -1;
}

void Crimson8Editor::showSynthPage (bool on)
{
    stopTestNote();
    keysPlay = on;   // the SYNTH page's keyboard tries the sound; the sequencer page's picks chord notes
    page = on ? 1 : 0;
    synthPanel->setVisible (on);
    repaint();
}
#endif

void Crimson8Editor::wake()
{
    if (! proc.isPrinted()) return;
    proc.setPrinted (false);
    say ("CHORDS ON  //  NEO IS PLAYING YOUR EDIT - DELETE THE OLD REGION, THEN DROP OR RECORD AGAIN");
    repaint();
}
