#pragma once
#include "PluginProcessor.h"

#if NR_SYNTH
#include "UiStyle.h"

// The SYNTH page of REDLINE SYNTH: sound presets and the synthesizer controls.
class SynthPanel : public juce::Component, private juce::Timer
{
public:
    explicit SynthPanel (Crimson8Processor&);
    ~SynthPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    void stepPreset (int delta);
    void showPresetMenu();
    void bindToLayer (int layer);   // the controls edit that layer's own sound (done by itself when another layer is chosen)
    int layerBound() const { return boundLayer; }

private:
    struct Knob;
    struct Toggle;
    struct Segmented;
    struct Look;

    void timerCallback() override;
    void addKnob (int param, const char* label, int cellWidth);
    void addToggle (int param, const char* label);
    void addSegmented (int param);

    Crimson8Processor& proc;
    int boundLayer = -1;
    std::unique_ptr<Look> look;
    std::unique_ptr<c8ui::RedlineMenuLook> menuLook;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::vector<std::unique_ptr<Segmented>> segments;

    juce::Rectangle<int> prevR, nextR, nameR;
    struct Section { juce::Rectangle<int> r; juce::String en, jp, code; };
    std::vector<Section> sections;
    struct Caption { juce::Rectangle<int> r; juce::String text; };
    std::vector<Caption> captions;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthPanel)
};
#endif
