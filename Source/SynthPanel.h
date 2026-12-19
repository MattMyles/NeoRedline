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

private:
    struct Knob;
    struct Toggle;
    struct Segmented;
    struct Look;

    void timerCallback() override { repaint(); }
    void addKnob (int param, const char* label, int cellWidth);
    void addToggle (int param, const char* label);
    void addSegmented (int param);

    Crimson8Processor& proc;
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
