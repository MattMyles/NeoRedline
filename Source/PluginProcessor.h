#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SeqEngine.h"
#include "FactoryPresets.h"

class Crimson8Processor : public juce::AudioProcessor
{
public:
    Crimson8Processor();
    ~Crimson8Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override { return true; }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NEO // REDLINE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    // program 0 is "Current" (does nothing); 1.. are the factory presets
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    bool loadFactoryPreset (int index);   // index into c8::factoryPresets
    juce::String presetName { "INIT" };   // shown in the preset bar; saved with the project
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- shared with the editor
    juce::AudioProcessorValueTreeState params;
    c8::SharedPattern shared;

    c8::Pattern getPattern() const { auto p = shared.read(); p.numMeasures = getLength(); return p; }
    void setPattern (const c8::Pattern& p) { shared.write (p); }
    int getLength() const { return (int) params.getRawParameterValue ("length")->load(); }
    c8::Settings currentSettings() const;

    void previewChord (const c8::Cell& c)
    {
        previewRoot.store (c.root); previewMask.store (c.mask);
        previewAdd.store (c.addMask); previewRem.store (c.remMask); previewOct.store (c.octShift);
        previewCounter.fetch_add (1);
    }

    // space bar: hold to hear the current chord
    void holdChord (const c8::Cell& c) { previewSeconds.store (30.0); previewChord (c); }
    void releaseChord() { releaseCounter.fetch_add (1); }
    // shift/cmd + space: play the whole sequence without starting Logic's transport
    void toggleSequencePreview() { if (internalPlay.load()) stopSequencePreview(); else restartSequencePreview(); }
    void restartSequencePreview() { internalRestart.store (true); internalPlay.store (true); }
    void stopSequencePreview() { internalPlay.store (false); }
    bool isSequencePreviewing() const { return internalPlay.load(); }

    // PRINTED / standby
    bool isPrinted() const { return params.getRawParameterValue ("printed")->load() > 0.5f; }
    void setPrinted (bool b)
    {
        if (auto* prm = params.getParameter ("printed"))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (b ? 1.f : 0.f);
            prm->endChangeGesture();
        }
    }

    // sequence files (.nrseq) and MIDI export
    bool saveSequence (const juce::File&);
    bool loadSequence (const juce::File&);
    juce::MidiFile renderMidi (int loops = 1) const;
    bool exportMidi (const juce::File&, int loops = 1) const;

    // diagnostics (shown on screen in NR_DIAG builds)
    std::atomic<juce::uint64> diagBlocks { 0 }, diagEventsOut { 0 }, diagNoteOns { 0 };
    std::atomic<int> diagSamples { 0 }, diagChannels { -1 }, diagHasPlayhead { 0 };

    std::atomic<int> uiPlayingCell { -1 };
    std::atomic<int> selectedCell { 0 };   // the editor's selected slot (used by Trigger while stopped)
    std::atomic<double> uiPpq { 0.0 }, uiBpm { 120.0 };
    std::atomic<bool> uiPlaying { false };
    std::atomic<bool> uiInternal { false };
    std::atomic<bool> uiRecording { false };   // Logic is recording (needs the JUCE AU patch in cmake/patch_juce.cmake)
    std::atomic<int> uiTsNum { 4 }, uiTsDen { 4 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::ValueTree buildState();
    void applyState (juce::ValueTree);

    c8::Engine engine;
    std::vector<c8::NoteEvent> events;
    std::vector<c8::TriggerEvent> triggers;
    double sr = 44100.0;

    std::atomic<int> previewRoot { -1 };
    std::atomic<uint64_t> previewMask { 0 }, previewAdd { 0 }, previewRem { 0 };
    std::atomic<int> previewCounter { 0 };
    std::atomic<int> previewOct { 0 };
    std::atomic<double> previewSeconds { 0.7 };
    std::atomic<int> releaseCounter { 0 };
    int releaseSeen = 0;
    std::atomic<bool> internalPlay { false };
    std::atomic<bool> internalRestart { false };
    int currentProgram = 0;
    // after a live recording (Record MIDI to Track Here), go quiet so the new region doesn't double
    bool wasRecording = false;
    int notesWhileRecording = 0;
    std::atomic<bool> quietRequest { false };
    struct QuietTimer : juce::Timer
    {
        Crimson8Processor& p;
        explicit QuietTimer (Crimson8Processor& o) : p (o) { startTimerHz (5); }
        void timerCallback() override { if (p.quietRequest.exchange (false)) p.setPrinted (true); }
    };
    std::unique_ptr<QuietTimer> quietTimer;
    int lastLevelSent = -1, lastLevelCC = -1;   // CC7 we last sent for LEVEL (-1 = never)
    bool internalRunning = false;
    double internalPpq = 0.0;
    int previewSeen = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Crimson8Processor)
};
