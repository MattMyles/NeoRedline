#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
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
 #include "AudioExport.h"
 #include "Updater.h"
#endif

class Crimson8Processor : public juce::AudioProcessor, private juce::AudioProcessorParameter::Listener
{
public:
    Crimson8Processor();
    ~Crimson8Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
       #if NR_SYNTH
        return layouts.getMainInputChannelSet().isDisabled() && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
       #else
        if (asVst3Instrument)
            return layouts.getMainInputChannelSet().isDisabled() && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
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
    bool isMidiEffect() const override { return ! asVst3Instrument; }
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
    c8::SharedPattern layerData[c8::kLayers];   // the chords of each layer (the lock-free copy the audio thread reads)
    std::atomic<int> activeLayer { 0 };         // the layer the editor shows and edits

    // getPattern() and setPattern() work on the active layer; the length (bars) is shared by all layers
    c8::Pattern getPattern (int layer) const { auto p = layerData[juce::jlimit (0, c8::kLayers - 1, layer)].read(); p.numMeasures = getLength(); return p; }
    void setPattern (int layer, const c8::Pattern& p)
    {
       #if NR_SYNTH
        if (! p.isBlank()) { if (isChordsLinked()) for (int l = 1; l < c8::kLayers; ++l) seedLayerSound (l); else seedLayerSound (layer); }
       #endif
        if (isChordsLinked()) { for (auto& d : layerData) d.write (p); return; }
        layerData[juce::jlimit (0, c8::kLayers - 1, layer)].write (p);
    }
    c8::Pattern getPattern() const { return getPattern (activeLayer.load()); }
    void setPattern (const c8::Pattern& p) { setPattern (activeLayer.load(), p); }

    // layers: each one plays together with the others while it is on
    bool isLayerOn (int layer) const { return layerRaw[juce::jlimit (0, c8::kLayers - 1, layer)]->load() > 0.5f; }
    void setLayerOn (int layer, bool on)
    {
        if (auto* prm = params.getParameter ("layer" + juce::String (layer + 1)))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (on ? 1.f : 0.f);
            prm->endChangeGesture();
        }
    }
    bool layerHasChords (int layer) const { return ! getPattern (layer).isBlank(); }
    void clearLayer (int layer);   // empties every slot (chords, edits and transitions); the bar splits stay (with chords linked: on every layer)
    int getLength() const { return (int) params.getRawParameterValue ("length")->load(); }
    c8::Settings currentSettings() const { return currentSettings (activeLayer.load()); }   // the layer being edited
    c8::Settings currentSettings (int layer) const;
    c8::Settings baseSettings() const;   // layer 1's settings, plus everything shared
    static const char* const* layerSettingIds();   // the kLayerSettings parameter names of layer 1
    // `base` (the first layer's settings) with this layer's own octave, velocity, voicing and inversion, unless the settings are linked
    c8::Settings layerSettings (const c8::Settings& base, int layer) const;
    static juce::String layerParamId (const juce::String& base, int layer) { return layer <= 0 ? base : base + juce::String (layer + 1); }
    bool isSettingsLinked() const { return settingsLinkRaw->load() > 0.5f; }
    void setSettingsLinked (bool);   // unlinking gives layers 2 to 4 a copy of layer 1's settings, so nothing jumps
    // COMBINE NOTES: a note two layers play at once is sounded once with their velocities added (on), or sent twice, once per layer (off)
    bool isCombiningNotes() const { return combineRaw->load() > 0.5f; }
    bool isChordsLinked() const { return chordLinkRaw->load() > 0.5f; }
    void setChordsLinked (bool);     // linking copies layer 1's chords onto layers 2 to 4; from then on every edit goes to all layers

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

    // UNDO / REDO of the last kUndoSteps things the user changed: chords, settings and sounds. Message thread only.
    // A step is whatever changed between two calls of commitUndo(): the chords of any layer, and every parameter the
    // user moved (a "gesture"). Host automation makes no gesture, so it is never recorded or undone.
    static constexpr int kUndoSteps = 10;
    void commitUndo();              // close the current action: what it changed becomes one step
    void commitUndoWhenSettled();   // the same, but not while a knob is still being turned or scrolled
    void captureForUndo();          // before a change that moves parameters without a gesture (loading a sequence or a MIDI file)
    int undo() { return stepHistory (true); }    // the layers whose chords changed, as bits; -1 = there was nothing to undo
    int redo() { return stepHistory (false); }
    int undoCount() const { return (int) undoSteps.size(); }
    int redoCount() const { return (int) redoSteps.size(); }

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
    // Every layer has its own sound: layer 1 uses the plain "s_" parameters, layers 2 to 4 "s_cutoff2" and so on.
    // The functions without a layer work on the layer being edited.
    static juce::String synthParamId (int index, int layer) { return juce::String (c8::syn::paramTable()[index].id) + (layer > 0 ? juce::String (layer + 1) : juce::String()); }
    bool applySynthPreset (int index) { return applySynthPreset (activeLayer.load(), index); }
    bool applySynthPreset (int layer, int index);
    int currentSynthPreset() const { return currentSynthPreset (activeLayer.load()); }
    int currentSynthPreset (int layer) const { return synthPresetIndex[juce::jlimit (0, c8::kLayers - 1, layer)]; }
    bool synthEdited() const { return synthEdited (activeLayer.load()); }
    bool synthEdited (int layer) const;   // a sound parameter differs from the loaded preset
    // A layer nobody has given a sound yet (no preset, every knob at its default) takes layer 1's sound the first time it is
    // used (chosen in the editor, or given chords), so a new layer sounds like what you were just playing, not like a bare default.
    void seedLayerSound (int layer);

    // EXPORT .MP3: renders the whole sequence (every layer that is on) through the current sound, offline.
    // `loops` passes through the loop; the sound is let ring out at the end. `message` says what happened.
    bool exportMp3 (const juce::File&, int loops, juce::String& message) const;
    c8::RenderedAudio renderAudio (int loops, int sampleRate) const;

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
    static juce::String appVersion();   // "1.3.0", or "dev" for a build that doesn't know its version
    // The tempo the standalone app runs at. A host's tempo always wins; this only applies when there is no host (the standalone app).
    std::atomic<double> previewBpm { 120.0 };
    double getPreviewBpm() const { return previewBpm.load(); }
    // EXPORT .MP3: false = the file ends exactly with the last bar (a very short fade); true = the sound rings out until it is nearly silent
    std::atomic<bool> mp3RingOut { false };
    double exportBpm() const { return wrapperType == wrapperType_Standalone ? previewBpm.load() : uiBpm.load(); }   // the standalone app's own tempo, or the host's
    void setPreviewBpm (double bpm) { previewBpm.store (juce::jlimit (20.0, 300.0, std::round (bpm * 10.0) / 10.0)); }
    std::atomic<bool> uiPlaying { false };
    std::atomic<bool> uiInternal { false };
    std::atomic<bool> uiHostPlaying { false };
    std::atomic<bool> uiRecording { false };   // Logic is recording (needs the JUCE AU patch in cmake/patch_juce.cmake)
    std::atomic<int> uiTsNum { 4 }, uiTsDen { 4 };

public:
   #if NR_SYNTH
    // "update from inside the app": only the standalone app has one (the plugins are updated by installing a new version)
    std::unique_ptr<c8::Updater> updater;
    void startUpdateCheckOnce() { if (updater != nullptr && updater->state() == c8::Updater::Idle) updater->check(); }
   #endif
private:
    // NEO // REDLINE as a VST3 is an instrument with a silent output (see makeBuses); every other format stays a MIDI effect
    const bool asVst3Instrument = juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_VST3;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties makeBuses();

    struct UndoStep
    {
        struct Param { int index; float before, after; };
        struct Layer { int layer; juce::ValueTree before, after; };
        std::vector<Param> params;
        std::vector<Layer> layers;
        juce::String nameBefore, nameAfter;
        std::array<int, c8::kLayers> soundBefore {}, soundAfter {};
    };
    std::vector<UndoStep> undoSteps, redoSteps;
    std::map<int, float> touched;                  // parameters moved in the current action: index -> the value before
    juce::ValueTree baseLayers[c8::kLayers];       // the chords as the last step left them
    juce::String baseName;
    std::array<int, c8::kLayers> baseSound {};
    juce::uint32 lastGestureMs = 0;
    bool restoringStep = false;
    std::atomic<bool> stateReplaced { false };     // the host loaded a project or preset: the old steps no longer apply
    void parameterValueChanged (int, float) override {}
    void parameterGestureChanged (int index, bool starting) override;
    bool isUndoable (int index) const;
    std::array<int, c8::kLayers> soundIndices() const;
    void takeUndoBaseline();
    void resetUndo();
    int stepHistory (bool backwards);

    juce::ValueTree buildState();
    void applyState (juce::ValueTree);

    c8::LayeredEngine engine;
    std::atomic<float>* layerRaw[c8::kLayers] {};
    std::atomic<float>* settingsLinkRaw = nullptr;
    std::atomic<float>* chordLinkRaw = nullptr;
    std::atomic<float>* combineRaw = nullptr;
    // each layer's own settings: octave, velocity, voicing, inversion, then the sidechain / arp (mode, rate, gate, depth, release, arp octaves).
    // Layer 1's are the plain parameters.
    static constexpr int kLayerSettings = 12;
    std::atomic<float>* layerSetRaw[c8::kLayers][kLayerSettings] {};   // the "layer1".."layer4" on/off parameters, looked up once
    c8::LiveTake take;
   #if NR_SYNTH
    c8::syn::Synth synth;
    std::array<std::atomic<float>*, c8::syn::NumParams> synthRaw[c8::kLayers] {};   // each layer's sound
    int synthPresetIndex[c8::kLayers] = { -1, -1, -1, -1 };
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
