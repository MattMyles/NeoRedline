#include "SynthPanel.h"

#if NR_SYNTH
#include "SynthPresets.h"

using namespace c8ui;
namespace syn = c8::syn;

// ---------------------------------------------------------------------
struct SynthPanel::Look : juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) override
    {
        const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
        const auto c = b.getCentre();
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const bool bipolar = s.getMinimum() < 0.0;
        const bool hot = s.isMouseOverOrDragging();

        g.setColour (kPanel2);
        g.fillEllipse (c.x - r + 5.f, c.y - r + 5.f, (r - 5.f) * 2.f, (r - 5.f) * 2.f);
        g.setColour (hot ? kRed : kGreyDim);
        g.drawEllipse (c.x - r + 5.f, c.y - r + 5.f, (r - 5.f) * 2.f, (r - 5.f) * 2.f, 1.f);

        juce::Path track, value;
        track.addCentredArc (c.x, c.y, r - 1.5f, r - 1.5f, 0.f, start, end, true);
        g.setColour (kGreyDim);
        g.strokePath (track, juce::PathStrokeType (3.f));

        const float angle = start + pos * (end - start);
        const float mid = start + 0.5f * (end - start);
        value.addCentredArc (c.x, c.y, r - 1.5f, r - 1.5f, 0.f, bipolar ? juce::jmin (mid, angle) : start, bipolar ? juce::jmax (mid, angle) : angle, true);
        g.setColour (hot ? kRedHot : kRed);
        g.strokePath (value, juce::PathStrokeType (3.f));

        juce::Path tick;
        tick.addRectangle (-1.25f, -(r - 8.f), 2.5f, r * 0.45f);
        g.setColour (kInk);
        g.fillPath (tick, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return latin (13.f).withExtraKerningFactor (0.08f); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        g.setColour (on ? kRed : (hover || down ? kPanel2.brighter (0.25f) : kPanel2));
        g.fillRect (r);
        g.setColour (on ? kRedHot : kGreyDim);
        g.drawRect (r, 1.f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (b.getToggleState() ? kBg : kInk);
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }
};

struct SynthPanel::Knob
{
    int param = 0;
    juce::String label;
    int cellWidth = 66;
    juce::Rectangle<int> cell;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

struct SynthPanel::Toggle
{
    int param = 0;
    juce::TextButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

struct SynthPanel::Segmented : juce::Component
{
    int param = 0;
    juce::StringArray labels;
    int index = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    explicit Segmented (int p)
        : param (p), labels (juce::StringArray::fromTokens (syn::paramTable()[p].choices, "|", ""))
    {
        setWantsKeyboardFocus (false);
    }

    void bind (juce::RangedAudioParameter& prm)
    {
        attachment = std::make_unique<juce::ParameterAttachment> (prm, [this] (float v) { index = (int) std::lround (v); repaint(); });
        attachment->sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        const int n = juce::jmax (1, labels.size());
        const float cw = (float) getWidth() / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const auto cell = juce::Rectangle<float> (cw * (float) i, 0.f, cw, (float) getHeight()).reduced (0.5f);
            const bool on = i == index;
            g.setColour (on ? kRed : kPanel2);
            g.fillRect (cell);
            g.setColour (on ? kRedHot : kGreyDim);
            g.drawRect (cell, 1.f);
            g.setColour (on ? kBg : kInk);
            g.setFont (latin (13.f).withExtraKerningFactor (0.08f));
            g.drawText (labels[i], cell, juce::Justification::centred);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int n = juce::jmax (1, labels.size());
        if (attachment != nullptr) attachment->setValueAsCompleteGesture ((float) juce::jlimit (0, n - 1, e.x * n / juce::jmax (1, getWidth())));
    }
};

// ---------------------------------------------------------------------
SynthPanel::SynthPanel (Crimson8Processor& p) : proc (p), look (std::make_unique<Look>()), menuLook (std::make_unique<RedlineMenuLook>())
{
    setOpaque (true);
    setWantsKeyboardFocus (false);

    addSegmented (syn::Range);
    addToggle (syn::Saw, "SAW"); addToggle (syn::Pulse, "PULSE"); addToggle (syn::Tri, "TRI");
    addSegmented (syn::PwmMode);
    addKnob (syn::Sub, "SUB", 92);  addKnob (syn::Noise, "NOISE", 92); addKnob (syn::Pw, "WIDTH", 92);
    addKnob (syn::PwmDepth, "PWM", 92); addKnob (syn::Spread, "SPREAD", 92); addKnob (syn::Tune, "TUNE", 92);

    addKnob (syn::Hpf, "HIGH-PASS", 100); addKnob (syn::Cutoff, "CUTOFF", 100); addKnob (syn::Res, "RESONANCE", 100);
    addKnob (syn::EnvAmt, "ENV AMOUNT", 100); addKnob (syn::LfoFilt, "LFO", 100); addKnob (syn::KeyFol, "KEY FOLLOW", 100);

    addKnob (syn::AmpA, "ATTACK", 64); addKnob (syn::AmpD, "DECAY", 64); addKnob (syn::AmpS, "SUSTAIN", 64); addKnob (syn::AmpR, "RELEASE", 64);
    addKnob (syn::FltA, "ATTACK", 64); addKnob (syn::FltD, "DECAY", 64); addKnob (syn::FltS, "SUSTAIN", 64); addKnob (syn::FltR, "RELEASE", 64);
    addKnob (syn::LfoRate, "RATE", 64); addKnob (syn::LfoDelay, "DELAY", 64); addKnob (syn::LfoPitch, "PITCH", 64);
    addToggle (syn::Chorus1, "I"); addToggle (syn::Chorus2, "II");
    addKnob (syn::Vel, "VELOCITY", 76); addKnob (syn::Bend, "BEND", 76); addKnob (syn::Volume, "VOLUME", 76);

    bindToLayer (proc.activeLayer.load());
    startTimerHz (12);
}

void SynthPanel::bindToLayer (int layer)
{
    layer = juce::jlimit (0, c8::kLayers - 1, layer);
    boundLayer = layer;
    for (auto& k : knobs)
    {
        k->attachment.reset();
        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, Crimson8Processor::synthParamId (k->param, layer), k->slider);
    }
    for (auto& t : toggles)
    {
        t->attachment.reset();
        t->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.params, Crimson8Processor::synthParamId (t->param, layer), t->button);
    }
    for (auto& s : segments)
        if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.params.getParameter (Crimson8Processor::synthParamId (s->param, layer)))) s->bind (*prm);
    repaint();
}

void SynthPanel::timerCallback()
{
    if (proc.activeLayer.load() != boundLayer) bindToLayer (proc.activeLayer.load());   // another layer was chosen: show its sound
    repaint();
}

SynthPanel::~SynthPanel() = default;

void SynthPanel::addKnob (int param, const char* label, int cellWidth)
{
    auto k = std::make_unique<Knob>();
    k->param = param; k->label = label; k->cellWidth = cellWidth;
    auto& s = k->slider;
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    s.setMouseDragSensitivity (200);
    s.setWantsKeyboardFocus (false);
    s.setLookAndFeel (look.get());
    s.setDoubleClickReturnValue (true, syn::paramTable()[param].def);   // double-click resets
    addAndMakeVisible (s);
    knobs.push_back (std::move (k));
}

void SynthPanel::addToggle (int param, const char* label)
{
    auto t = std::make_unique<Toggle>();
    t->param = param;
    t->button.setButtonText (label);
    t->button.setClickingTogglesState (true);
    t->button.setWantsKeyboardFocus (false);
    t->button.setLookAndFeel (look.get());
    addAndMakeVisible (t->button);
    toggles.push_back (std::move (t));
}

void SynthPanel::addSegmented (int param)
{
    auto s = std::make_unique<Segmented> (param);
    addAndMakeVisible (*s);
    segments.push_back (std::move (s));
}

// ---------------------------------------------------------------------
void SynthPanel::resized()
{
    const int W = getWidth();
    sections.clear(); captions.clear();

    prevR = { 24, 6, 34, 40 };
    nextR = { W - 24 - 34, 6, 34, 40 };
    nameR = { prevR.getRight() + 6, 6, nextR.getX() - 6 - (prevR.getRight() + 6), 40 };

    auto knob = [&] (int param, int x, int y)
    {
        for (auto& k : knobs)
            if (k->param == param)
            {
                k->cell = { x, y, k->cellWidth, 96 };
                k->slider.setBounds (x + (k->cellWidth - 52) / 2, y, 52, 52);
            }
    };
    auto toggle = [&] (int param, juce::Rectangle<int> r) { for (auto& t : toggles) if (t->param == param) t->button.setBounds (r); };
    auto segment = [&] (int param, juce::Rectangle<int> r) { for (auto& s : segments) if (s->param == param) s->setBounds (r); };

    // row A: oscillator and filter
    const int ay = 56, ah = 184;
    const juce::Rectangle<int> dco { 24, ay, 592, ah }, vcf { 628, ay, W - 24 - 628, ah };
    sections.push_back ({ dco, "DCO", juce::String::fromUTF8 ("発振"), "01" });
    sections.push_back ({ vcf, "FILTER", juce::String::fromUTF8 ("フィルター"), "02" });

    const int cy = dco.getY() + 54;
    segment (syn::Range, { dco.getX() + 14, cy, 126, 26 });
    captions.push_back ({ { dco.getX() + 14, cy - 14, 126, 12 }, "RANGE" });
    toggle (syn::Saw,   { dco.getX() + 156, cy, 76, 26 });
    toggle (syn::Pulse, { dco.getX() + 238, cy, 76, 26 });
    toggle (syn::Tri,   { dco.getX() + 320, cy, 76, 26 });
    captions.push_back ({ { dco.getX() + 156, cy - 14, 240, 12 }, "WAVEFORM" });
    segment (syn::PwmMode, { dco.getX() + 412, cy, 126, 26 });
    captions.push_back ({ { dco.getX() + 412, cy - 14, 126, 12 }, "PWM SOURCE" });
    int kx = dco.getX() + 20;
    for (int p : { (int) syn::Sub, (int) syn::Noise, (int) syn::Pw, (int) syn::PwmDepth, (int) syn::Spread, (int) syn::Tune }) { knob (p, kx, dco.getY() + 90); kx += 92; }

    const int vy = vcf.getY() + 26 + (ah - 26 - 96) / 2;
    kx = vcf.getX() + 14;
    for (int p : { (int) syn::Hpf, (int) syn::Cutoff, (int) syn::Res, (int) syn::EnvAmt, (int) syn::LfoFilt, (int) syn::KeyFol }) { knob (p, kx, vy); kx += 100; }

    // row B: envelopes, LFO, chorus, master
    const int by = 252, bh = 176;
    const int ky = by + 26 + (bh - 26 - 96) / 2;
    const juce::Rectangle<int> ampEnv { 24, by, 284, bh }, fltEnv { 320, by, 284, bh }, lfo { 616, by, 220, bh },
                               chorus { 848, by, 130, bh }, master { 990, by, W - 24 - 990, bh };
    sections.push_back ({ ampEnv, "AMP ENV", juce::String::fromUTF8 ("振幅"), "03" });
    sections.push_back ({ fltEnv, "FILTER ENV", juce::String::fromUTF8 ("変化"), "04" });
    sections.push_back ({ lfo, "LFO", juce::String::fromUTF8 ("変調"), "05" });
    sections.push_back ({ chorus, "CHORUS", juce::String::fromUTF8 ("コーラス"), "06" });
    sections.push_back ({ master, "MASTER", juce::String::fromUTF8 ("音量"), "07" });
    kx = ampEnv.getX() + 14;  for (int p : { (int) syn::AmpA, (int) syn::AmpD, (int) syn::AmpS, (int) syn::AmpR }) { knob (p, kx, ky); kx += 64; }
    kx = fltEnv.getX() + 14;  for (int p : { (int) syn::FltA, (int) syn::FltD, (int) syn::FltS, (int) syn::FltR }) { knob (p, kx, ky); kx += 64; }
    kx = lfo.getX() + 14;     for (int p : { (int) syn::LfoRate, (int) syn::LfoDelay, (int) syn::LfoPitch }) { knob (p, kx, ky); kx += 64; }
    toggle (syn::Chorus1, { chorus.getX() + 14, by + 60, 102, 30 });
    toggle (syn::Chorus2, { chorus.getX() + 14, by + 100, 102, 30 });
    kx = master.getX() + 14;  for (int p : { (int) syn::Vel, (int) syn::Bend, (int) syn::Volume }) { knob (p, kx, ky); kx += 76; }
}

// ---------------------------------------------------------------------
void SynthPanel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kRed.withAlpha (0.045f));
    g.setFont (jp (260.f));
    g.drawText (juce::String::fromUTF8 ("音色"), getLocalBounds().withTrimmedLeft (600), juce::Justification::bottomRight);
    g.setColour (kInk.withAlpha (0.025f));
    for (int x = 0; x < getWidth(); x += 40) g.fillRect (x, 0, 1, getHeight());
    for (int y = 0; y < getHeight(); y += 40) g.fillRect (0, y, getWidth(), 1);

    // sound preset strip
    const auto& list = syn::presets();
    const int cur = proc.currentSynthPreset();
    const bool have = cur >= 0 && cur < (int) list.size();
    g.setColour (kPanel);
    g.fillRect (nameR);
    g.setColour (kGreyDim);
    g.drawRect (nameR, 1);
    g.setColour (kRed);
    g.fillRect (nameR.getX(), nameR.getY(), 4, nameR.getHeight());
    auto text = nameR.withTrimmedLeft (16);
    if (have)
    {
        const auto& p = list[(size_t) cur];
        g.setColour (kInk);
        g.setFont (latin (22.f).withExtraKerningFactor (0.06f));
        g.drawText (p.name, text.withWidth (330), juce::Justification::centredLeft);
        g.setColour (kRed);
        g.setFont (jp (14.f));
        g.drawText (juce::String::fromUTF8 (p.jp), text.withTrimmedLeft (330).withWidth (260), juce::Justification::centredLeft);
        g.setColour (kGrey);
        g.setFont (mono (11.f));
        g.drawText (juce::String (syn::styleInfo (p.style).name) + "  //  " + syn::roleName (p.role),
                    text.withTrimmedLeft (600), juce::Justification::centredLeft);
        if (proc.synthEdited())
        {
            auto tag = juce::Rectangle<int> (nameR.getRight() - 78, nameR.getCentreY() - 10, 66, 20);
            g.setColour (kRedHot);
            g.fillRect (tag);
            g.setColour (kBg);
            g.setFont (latin (11.f).withExtraKerningFactor (0.1f));
            g.drawText ("EDITED", tag, juce::Justification::centred);
        }
    }
    else
    {
        g.setColour (kGrey);
        g.setFont (latin (20.f).withExtraKerningFactor (0.06f));
        g.drawText ("CUSTOM SOUND  //  CLICK TO CHOOSE A PRESET", text, juce::Justification::centredLeft);
    }
    {
        // every layer has its own sound: say which one these controls are editing
        auto tag = juce::Rectangle<int> (nameR.getRight() - 78 - 104, nameR.getCentreY() - 10, 98, 20);
        g.setColour (kRedDim);
        g.fillRect (tag);
        g.setColour (kInk);
        g.setFont (latin (11.f).withExtraKerningFactor (0.1f));
        g.drawText ("LAYER " + juce::String (proc.activeLayer.load() + 1) + " SOUND", tag, juce::Justification::centred);
    }
    for (int i = 0; i < 2; ++i)
    {
        const auto r = (i == 0 ? prevR : nextR).toFloat();
        g.setColour (kPanel2);
        g.fillRect (r);
        g.setColour (kGreyDim);
        g.drawRect (r, 1.f);
        juce::Path tri;
        const float cx = r.getCentreX(), cyy = r.getCentreY();
        if (i == 0) tri.addTriangle (cx + 5.f, cyy - 8.f, cx + 5.f, cyy + 8.f, cx - 6.f, cyy);
        else        tri.addTriangle (cx - 5.f, cyy - 8.f, cx - 5.f, cyy + 8.f, cx + 6.f, cyy);
        g.setColour (kRed);
        g.fillPath (tri);
    }

    for (const auto& s : sections)
    {
        g.setColour (kPanel.withAlpha (0.7f));
        g.fillRect (s.r);
        sectionHeader (g, s.r.withHeight (26), s.en, s.jp, s.code);
    }
    g.setFont (mono (9.f));
    g.setColour (kGrey);
    for (const auto& c : captions) g.drawText (c.text, c.r, juce::Justification::centredLeft);

    for (const auto& k : knobs)
    {
        const auto& info = syn::paramTable()[k->param];
        g.setColour (kInk);
        g.setFont (latin (11.f).withExtraKerningFactor (0.08f));
        g.drawText (k->label, k->cell.getX(), k->cell.getY() + 54, k->cell.getWidth(), 14, juce::Justification::centred);
        g.setColour (k->slider.isMouseOverOrDragging() ? kRedHot : kGrey);
        g.setFont (mono (9.5f));
        g.drawText (juce::String (syn::formatValue (info, (float) k->slider.getValue())), k->cell.getX(), k->cell.getY() + 69, k->cell.getWidth(), 13, juce::Justification::centred);
    }

    g.setColour (juce::Colours::black.withAlpha (0.16f));
    for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
}

void SynthPanel::mouseDown (const juce::MouseEvent& e)
{
    if (prevR.contains (e.getPosition())) stepPreset (-1);
    else if (nextR.contains (e.getPosition())) stepPreset (1);
    else if (nameR.contains (e.getPosition())) showPresetMenu();
}

void SynthPanel::stepPreset (int delta)
{
    const auto& order = syn::presetOrder();
    const int n = (int) order.size();
    const int cur = proc.currentSynthPreset();
    int pos = -1;
    for (int i = 0; i < n; ++i) if (order[(size_t) i] == cur) pos = i;
    proc.applySynthPreset (order[(size_t) (pos < 0 ? (delta > 0 ? 0 : n - 1) : (pos + delta + n) % n)]);
    repaint();
}

void SynthPanel::showPresetMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (menuLook.get());
    const auto& list = syn::presets();
    for (int style = 0; style < syn::NumStyles; ++style)
    {
        if (style > 0) m.addSeparator();
        m.addSectionHeader (juce::String (syn::styleInfo (style).name) + "   " + juce::String::fromUTF8 (syn::styleInfo (style).jp));
        for (const int i : syn::presetOrder())
            if (list[(size_t) i].style == style)
                m.addItem (juce::PopupMenu::Item (juce::String (syn::roleName (list[(size_t) i].role)) + "   //   " + list[(size_t) i].name)
                               .setID (i + 1).setTicked (i == proc.currentSynthPreset()));
    }
    m.showMenuAsync (menuOptionsFor (*this, juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (nameR))),
                     [safe = juce::Component::SafePointer<SynthPanel> (this)] (int id)
                     {
                         if (safe != nullptr && id > 0) { safe->proc.applySynthPreset (id - 1); safe->repaint(); }
                     });
}
#endif
