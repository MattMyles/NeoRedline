#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SeqEngine.h"
#include "LiveTake.h"
#include "FactoryPresets.h"

// NR_SYNTH=1 builds REDLINE SYNTH: the same sequencer with a built-in synthesizer, as an instrument.
// NR_SYNTH=0 builds NEO // REDLINE, the MIDI FX plugin.
#ifndef NR_SYNTH
 #define NR_SYNTH 0
#endif
#if NR_SYNTH
 #include "SynthEngine.h"
#endif

class Crimson8Processor : public juce::AudioProcessor
{
public:
    Crimson8Processor();
    ~Crimson8Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
       #if NR_SYNTH
        return layouts.getMainInputChannelSet().isDisabled() && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
       #else
        juce::ignoreUnused (layouts);
        return true;
       #endif
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

   #if NR_SYNTH
    const juce::String getName() const override { return "REDLINE SYNTH"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
   #else
    const juce::String getName() const override { return "NEO // REDLINE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }
   #endif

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

    void previewSlot (int slot) { queueAudition (slot); }
    void previewKey (int midiNote) { queueAudition (c8::kCells + midiNote); }
    // Space toggles the standalone sequence preview; Ctrl/Shift+Space restarts it.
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
    // Reads the notes of a MIDI file as a chord sequence (replaces the current one). `message` says what happened.
    bool importMidi (const juce::File&, juce::String& message);
    juce::MidiFile renderMidi (int loops = 1) const;
    bool exportMidi (const juce::File&, int loops = 1) const;
    bool armTake();
    void cancelTake() { take.cancelArm(); }
    c8::LiveTake::State takeState() const { return take.state(); }
    int takeBars() const { return take.lengthBars(); }
    juce::MidiFile renderTake() const;

   #if NR_SYNTH
    // REDLINE SYNTH: sound presets (c8::syn::presets) are plain parameter sets
    bool applySynthPreset (int index);
    int currentSynthPreset() const { return synthPresetIndex; }
    bool synthEdited() const;   // a sound parameter differs from the loaded preset

    // Test keyboard: the editor's keys play the synth directly, for as long as the key is held.
    // (Message thread writes, audio thread reads; a key press never touches the chords.)
    void testKey (int midiNote, bool down)
    {
        int s1, n1, s2, n2;
        testFifo.prepareToWrite (1, s1, n1, s2, n2);
        if (n1 > 0) { testSlots[(size_t) s1] = midiNote | (down ? 0x100 : 0); testFifo.finishedWrite (1); }
    }
   #endif

    // diagnostics (shown on screen in NR_DIAG builds)
    std::atomic<juce::uint64> diagBlocks { 0 }, diagEventsOut { 0 }, diagNoteOns { 0 };
    std::atomic<int> diagSamples { 0 }, diagChannels { -1 }, diagHasPlayhead { 0 };

    std::atomic<int> uiPlayingCell { -1 };
    std::atomic<int> selectedCell { 0 };   // the editor's selected slot (used by Trigger while stopped)
    std::atomic<double> uiPpq { 0.0 }, uiBpm { 120.0 };
    std::atomic<bool> uiPlaying { false };
    std::atomic<bool> uiInternal { false };
    std::atomic<bool> uiHostPlaying { false };
    std::atomic<bool> uiRecording { false };   // Logic is recording (needs the JUCE AU patch in cmake/patch_juce.cmake)
    std::atomic<int> uiTsNum { 4 }, uiTsDen { 4 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties makeBuses();
    juce::ValueTree buildState();
    void applyState (juce::ValueTree);

    c8::Engine engine;
    c8::LiveTake take;
   #if NR_SYNTH
    c8::syn::Synth synth;
    std::array<std::atomic<float>*, c8::syn::NumParams> synthRaw {};
    int synthPresetIndex = -1;
    juce::AbstractFifo testFifo { 64 };
    std::array<int, 64> testSlots {};
    void renderSynth (juce::AudioBuffer<float>&, juce::MidiBuffer&);
   #endif
    std::vector<c8::NoteEvent> events;
    std::vector<c8::TriggerEvent> triggers;
    double sr = 44100.0;

    // -1: none; [0, kCells): slot; kCells + MIDI note: keyboard key.
    std::atomic<int> auditionRequest { -1 };
    void queueAudition (int request)
    {
        if (! uiHostPlaying.load() && ! isSequencePreviewing()) auditionRequest.store (request);
    }
    std::atomic<bool> internalPlay { false };
    std::atomic<bool> internalRestart { false };
    int currentProgram = 0;
    int lastLevelSent = -1, lastLevelCC = -1;   // CC7 we last sent for LEVEL (-1 = never)
    bool internalRunning = false;
    double internalPpq = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Crimson8Processor)
};
