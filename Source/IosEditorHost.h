#pragma once
#include "PluginEditor.h"

// iPad (AUv3): the host decides how big the plug-in view is. The editor is drawn at a fixed 1280 x 900,
// so this host component scales it to fit the space it is given, keeping the proportions.
class IosEditorHost : public juce::AudioProcessorEditor
{
public:
    explicit IosEditorHost (Crimson8Processor& p) : juce::AudioProcessorEditor (p), inner (p)
    {
        addAndMakeVisible (inner);
        setResizable (true, false);
        setResizeLimits (480, 338, 2560, 1800);
        setSize (1024, 720);
    }

    void resized() override
    {
        const float s = juce::jmin ((float) getWidth() / 1280.0f, (float) getHeight() / 900.0f);
        const float w = 1280.0f * s, h = 900.0f * s;
        inner.setBounds (0, 0, 1280, 900);
        inner.setTransform (juce::AffineTransform::scale (s).translated ((getWidth() - w) * 0.5f, (getHeight() - h) * 0.5f));
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff09090b)); }

private:
    Crimson8Editor inner;
};
