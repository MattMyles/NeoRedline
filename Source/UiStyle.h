#pragma once
// Look shared by the editor and the synth panel: palette, fonts and a few drawing helpers.
#include <juce_audio_utils/juce_audio_utils.h>

namespace c8ui
{
const juce::Colour kBg      { 0xff09090b };
const juce::Colour kPanel   { 0xff121215 };
const juce::Colour kPanel2  { 0xff1a1a1e };
const juce::Colour kRed     { 0xffd9506a };  // light crimson
const juce::Colour kRedHot  { 0xffe87a8e };
const juce::Colour kRedDim  { 0xff4a1a24 };
const juce::Colour kInk     { 0xfff2ede3 };
const juce::Colour kGrey    { 0xff77736d };
const juce::Colour kGreyDim { 0xff33312f };

inline juce::String pickFont (std::initializer_list<const char*> names)
{
    static juce::StringArray all = juce::Font::findAllTypefaceNames();
    for (auto* n : names) if (all.contains (n)) return n;
    return juce::Font::getDefaultSansSerifFontName();
}

// condensed latin display face, and a Japanese face
inline juce::Font latin (float h, bool bold = true)
{
    static juce::String name = pickFont ({ "Avenir Next Condensed", "Helvetica Neue", "DejaVu Sans Condensed", "DejaVu Sans" });
    return juce::Font (juce::FontOptions (name, h, bold ? juce::Font::bold : juce::Font::plain));
}
inline juce::Font mono (float h)
{
    static juce::String name = pickFont ({ "Menlo", "SF Mono", "DejaVu Sans Mono" });
    return juce::Font (juce::FontOptions (name, h, juce::Font::plain));
}
inline juce::Font jp (float h, bool bold = true)
{
    static juce::String name = pickFont ({ "Hiragino Sans", "Hiragino Kaku Gothic ProN", "Noto Sans CJK JP", "Noto Sans JP" });
    return juce::Font (juce::FontOptions (name, h, bold ? juce::Font::bold : juce::Font::plain));
}

inline void brackets (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float len = 10.f, float th = 2.f)
{
    g.setColour (c);
    const float x0 = r.getX(), y0 = r.getY(), x1 = r.getRight(), y1 = r.getBottom();
    g.fillRect (x0, y0, len, th); g.fillRect (x0, y0, th, len);
    g.fillRect (x1 - len, y0, len, th); g.fillRect (x1 - th, y0, th, len);
    g.fillRect (x0, y1 - th, len, th); g.fillRect (x0, y1 - len, th, len);
    g.fillRect (x1 - len, y1 - th, len, th); g.fillRect (x1 - th, y1 - len, th, len);
}

inline void hazard (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour a, juce::Colour b, float w = 12.f)
{
    g.saveState();
    g.reduceClipRegion (r.toNearestInt());
    g.setColour (b); g.fillRect (r);
    g.setColour (a);
    for (float x = r.getX() - r.getHeight(); x < r.getRight() + r.getHeight(); x += w * 2)
    {
        juce::Path p;
        p.startNewSubPath (x, r.getBottom());
        p.lineTo (x + r.getHeight(), r.getY());
        p.lineTo (x + r.getHeight() + w, r.getY());
        p.lineTo (x + w, r.getBottom());
        p.closeSubPath();
        g.fillPath (p);
    }
    g.restoreState();
}

// On iPad the plug-in runs as an app extension, which can't open extra top-level windows, so a PopupMenu has to be drawn
// inside the editor itself (parent component). On desktop the menu stays a separate window, as before.
inline juce::PopupMenu::Options menuOptionsFor (juce::Component& owner, juce::PopupMenu::Options o)
{
   #if JUCE_IOS
    if (auto* ed = owner.findParentComponentOfClass<juce::AudioProcessorEditor>()) return o.withParentComponent (ed);
    return o.withParentComponent (&owner);
   #else
    juce::ignoreUnused (owner);
    return o;
   #endif
}

inline void sectionHeader (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& en, const juce::String& ja, const juce::String& code)
{
    auto rf = r.toFloat();
    g.setColour (kRed);
    g.fillRect (rf.withWidth (5.f));
    g.setFont (latin (17.f).withExtraKerningFactor (0.12f));
    g.setColour (kInk);
    auto textR = r.withTrimmedLeft (12);
    g.drawText (en, textR, juce::Justification::centredLeft);
    const int enW = juce::GlyphArrangement::getStringWidthInt (latin (17.f).withExtraKerningFactor (0.12f), en);
    g.setFont (jp (12.f));
    g.setColour (kRed);
    g.drawText (ja, textR.withTrimmedLeft (enW + 10), juce::Justification::centredLeft);
    g.setFont (mono (10.f));
    g.setColour (kGrey);
    g.drawText (code, r, juce::Justification::centredRight);
    g.setColour (kGreyDim);
    g.fillRect (rf.getX(), rf.getBottom() - 1.f, rf.getWidth(), 1.f);
}

// dark crimson popup menu for the sidechain dropdown
struct RedlineMenuLook : juce::LookAndFeel_V4
{
    RedlineMenuLook()
    {
        setColour (juce::PopupMenu::backgroundColourId, kPanel);
        setColour (juce::PopupMenu::textColourId, kInk);
        setColour (juce::PopupMenu::headerTextColourId, kRed);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kRed);
        setColour (juce::PopupMenu::highlightedTextColourId, kBg);
    }
    juce::Font getPopupMenuFont() override { return latin (16.f).withExtraKerningFactor (0.08f); }
    void drawCallOutBoxBackground (juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path, juce::Image&) override
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillPath (path, juce::AffineTransform::translation (0.f, 3.f));
        g.setColour (kPanel);
        g.fillPath (path);
        g.setColour (kRed);
        g.strokePath (path, juce::PathStrokeType (1.5f));
        juce::ignoreUnused (box);
    }
    int getCallOutBoxBorderSize (const juce::CallOutBox&) override { return 14; }
    float getCallOutBoxCornerSize (const juce::CallOutBox&) override { return 2.f; }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (kPanel);
        g.setColour (kRed);
        g.drawRect (0, 0, w, h, 1);
        g.fillRect (0, 0, 4, h);
    }
};
} // namespace c8ui
