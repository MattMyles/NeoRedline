#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "IosEditorHost.h"
#include "MidiImport.h"
#include <limits>
#if NR_SYNTH
 #include "SynthPresets.h"
 #include "Mp3Encoder.h"
#endif

juce::AudioProcessor::BusesProperties Crimson8Processor::makeBuses()
{
   #if NR_SYNTH
    return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
   #else
    // MIDI effect: no audio buses. The VST3 has no MIDI-effect type, and hosts such as Ableton Live and Cubase refuse an
    // effect without audio and can only take MIDI from an instrument, so the VST3 is an instrument with a silent stereo output.
    if (juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_VST3)
        return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    return BusesProperties();
   #endif
}

Crimson8Processor::Crimson8Processor()
    : AudioProcessor (makeBuses()),
      params (*this, nullptr, "C8", createLayout())
{
   #if NR_SYNTH
    for (int l = 0; l < c8::kLayers; ++l)
        for (int i = 0; i < c8::syn::NumParams; ++i)
            synthRaw[l][(size_t) i] = params.getRawParameterValue (synthParamId (i, l));
   #endif
    for (int l = 0; l < c8::kLayers; ++l)
    {
        layerRaw[l] = params.getRawParameterValue ("layer" + juce::String (l + 1));
        for (int k = 0; k < kLayerSettings; ++k) layerSetRaw[l][k] = params.getRawParameterValue (layerParamId (layerSettingIds()[k], l));
    }
   #if NR_SYNTH
    if (wrapperType == wrapperType_Standalone) updater = std::make_unique<c8::Updater> (appVersion());
   #endif
    settingsLinkRaw = params.getRawParameterValue ("settingsLink");
    chordLinkRaw = params.getRawParameterValue ("chordLink");
    combineRaw = params.getRawParameterValue ("combineNotes");
    // a friendly starting pattern: i - VI - III - VII in A minor
    c8::Pattern p;
    const auto bit = [] (const char* n) {
        const auto& t = c8::chordTypes();
        for (int i = 0; i < (int) t.size(); ++i) if (juce::String (t[(size_t) i].name) == n) return uint64_t (1) << i;
        return uint64_t (0);
    };
    p.cells[0]  = { 9, bit ("min") };
    p.cells[4]  = { 5, bit ("maj") };
    p.cells[8]  = { 0, bit ("maj") };
    p.cells[12] = { 7, bit ("maj") };
    layerData[0].write (p);

    for (auto* prm : getParameters()) prm->addListener (this);
    takeUndoBaseline();
}

Crimson8Processor::~Crimson8Processor()
{
    for (auto* prm : getParameters()) prm->removeListener (this);
}

juce::AudioProcessorValueTreeState::ParameterLayout Crimson8Processor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "length", 1 }, "Length (bars)", 1, 8, 4));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Octave", -1, 7, 3));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "velocity", 1 }, "Velocity", 1, 127, 100));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voicing", 1 }, "Voicing", StringArray { "Close", "Spread", "Bass+" }, 0));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "inversion", 1 }, "Inversion", 0, 3, 0));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "channel", 1 }, "MIDI Channel", 1, 16, 1));

    // sidechain
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scMode", 2 }, "Sidechain",
                                                   StringArray { "Off", "Gate", "Pump (CC11)", "Pump (CC7)", "Trigger", "Arp Up", "Arp Down", "Arp Up/Down", "Arp Random (before 1.3)", "Arp Random", "Arp Roll Up", "Arp Roll Down" }, 0));
    StringArray rates;
    for (const auto& r : c8::scRates()) rates.add (r.first);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scRate", 2 }, "Sidechain Rate", rates, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "scGate", 2 }, "Gate Length %", 5, 100, 50));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "scDepth", 2 }, "Pump Depth %", 0, 100, 80));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "scRelease", 2 }, "Pump Release %", 5, 100, 60));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpOct", 5 }, "Arp Octaves", 1, 3, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpVar", 10 }, "Arp Variation", 1, 99, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpRoll", 11 }, "Arp Roll %", 5, 100, 50));

    // output: MIX = wet (NEO's chords) / dry (incoming notes), LEVEL = MIDI volume (CC7)
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "mix", 3 }, "Mix (dry/wet)", 0, 100, 50));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "level", 3 }, "Level", 0, 100, 100));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "levelMode", 3 }, "Level via",
                                                   juce::StringArray { "Velocity", "CC7 (volume)", "CC11 (expression)" }, 0));

    // "printed": the sequence has been dropped onto the timeline, so stop generating while the host plays
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "printed", 2 }, "Printed (standby)", false));

    // layers: each one is a complete chord sequence; the ones that are on play together
    for (int i = 1; i <= c8::kLayers; ++i)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "layer" + String (i), 6 }, "Layer " + String (i) + " on", true));

    // LINK SETTINGS (on: all layers share layer 1's octave, velocity, voicing and inversion) and LINK CHORDS
    // (on: every layer holds the same chords, so edits go to all of them)
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "settingsLink", 7 }, "Link layer settings", true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "chordLink", 7 }, "Link layer chords", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "combineNotes", 8 }, "Combine shared notes", true));
    for (int i = 2; i <= c8::kLayers; ++i)
    {
        const String n = " (layer " + String (i) + ")";
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "octave" + String (i), 7 }, "Octave" + n, -1, 7, 3));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "velocity" + String (i), 7 }, "Velocity" + n, 1, 127, 100));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voicing" + String (i), 7 }, "Voicing" + n, StringArray { "Close", "Spread", "Bass+" }, 0));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "inversion" + String (i), 7 }, "Inversion" + n, 0, 3, 0));

        // sidechain / arp of this layer (used when the settings aren't linked)
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scMode" + String (i), 9 }, "Sidechain" + n,
                                                       StringArray { "Off", "Gate", "Pump (CC11)", "Pump (CC7)", "Trigger", "Arp Up", "Arp Down", "Arp Up/Down", "Arp Random (before 1.3)", "Arp Random", "Arp Roll Up", "Arp Roll Down" }, 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scRate" + String (i), 9 }, "Sidechain Rate" + n, rates, 1));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "scGate" + String (i), 9 }, "Gate Length %" + n, 5, 100, 50));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "scDepth" + String (i), 9 }, "Pump Depth %" + n, 0, 100, 80));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "scRelease" + String (i), 9 }, "Pump Release %" + n, 5, 100, 60));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpOct" + String (i), 9 }, "Arp Octaves" + n, 1, 3, 1));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpVar" + String (i), 10 }, "Arp Variation" + n, 1, 99, 1));
        l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpRoll" + String (i), 11 }, "Arp Roll %" + n, 5, 100, 50));
    }

   #if NR_SYNTH
    for (int i = 0; i < c8::syn::NumParams; ++i)
    {
        const auto& p = c8::syn::paramTable()[i];
        const ParameterID pid { p.id, 4 };
        switch (p.kind)
        {
            case c8::syn::Kind::Bool:   l.add (std::make_unique<AudioParameterBool> (pid, p.name, p.def > 0.5f)); break;
            case c8::syn::Kind::Int:    l.add (std::make_unique<AudioParameterInt> (pid, p.name, (int) p.min, (int) p.max, (int) p.def)); break;
            case c8::syn::Kind::Choice: l.add (std::make_unique<AudioParameterChoice> (pid, p.name, StringArray::fromTokens (p.choices, "|", ""), (int) p.def)); break;
            case c8::syn::Kind::Float:
                l.add (std::make_unique<AudioParameterFloat> (pid, p.name, NormalisableRange<float> (p.min, p.max, 0.f, p.skew), p.def)); break;
        }
    }
    // layers 2 to 4 have a sound of their own: the same parameters again, "s_cutoff2" ...
    for (int layer = 2; layer <= c8::kLayers; ++layer)
        for (int i = 0; i < c8::syn::NumParams; ++i)
        {
            const auto& p = c8::syn::paramTable()[i];
            const ParameterID pid { String (p.id) + String (layer), 10 };
            const String name = String (p.name) + " (layer " + String (layer) + ")";
            switch (p.kind)
            {
                case c8::syn::Kind::Bool:   l.add (std::make_unique<AudioParameterBool> (pid, name, p.def > 0.5f)); break;
                case c8::syn::Kind::Int:    l.add (std::make_unique<AudioParameterInt> (pid, name, (int) p.min, (int) p.max, (int) p.def)); break;
                case c8::syn::Kind::Choice: l.add (std::make_unique<AudioParameterChoice> (pid, name, StringArray::fromTokens (p.choices, "|", ""), (int) p.def)); break;
                case c8::syn::Kind::Float:
                    l.add (std::make_unique<AudioParameterFloat> (pid, name, NormalisableRange<float> (p.min, p.max, 0.f, p.skew), p.def)); break;
            }
        }
   #endif
    return l;
}

const char* const* Crimson8Processor::layerSettingIds()
{
    static const char* const ids[kLayerSettings] = { "octave", "velocity", "voicing", "inversion", "scMode", "scRate", "scGate", "scDepth", "scRelease", "arpOct", "arpVar", "arpRoll" };
    return ids;
}

static void fillSidechain (c8::Settings& s, int mode, int rateIndex, float gate, float depth, float release, int arpOctaves, int arpVariation, int arpRoll)
{
    s.scMode = mode == 1 ? c8::ScGate : (mode == 2 || mode == 3) ? c8::ScPump : mode == 4 ? c8::ScTrigger : mode >= 5 ? c8::ScArp : c8::ScOff;
    s.arpPattern = mode >= 5 ? juce::jlimit (0, (int) c8::ArpNumPatterns - 1, mode - 5) : (int) c8::ArpUp;
    s.arpOctaves = arpOctaves;
    s.arpVariation = juce::jlimit (1, 99, arpVariation);
    s.arpRoll = juce::jlimit (5, 100, arpRoll);
    s.scCC = mode == 3 ? 7 : 11;
    const auto& rates = c8::scRates();
    s.scRate    = rates[(size_t) juce::jlimit (0, (int) rates.size() - 1, rateIndex)].second;
    s.scGate    = gate / 100.0;
    s.scDepth   = depth / 100.0;
    s.scRelease = release / 100.0;
}

// `base` is layer 1's settings plus everything shared. Another layer has its own octave, velocity, voicing, inversion and
// sidechain / arp when the settings aren't linked.
c8::Settings Crimson8Processor::layerSettings (const c8::Settings& base, int layer) const
{
    layer = juce::jlimit (0, c8::kLayers - 1, layer);
    if (layer == 0 || isSettingsLinked()) return base;
    auto s = base;
    const auto* r = layerSetRaw[layer];
    s.octave    = (int) r[0]->load();
    s.velocity  = (int) r[1]->load();
    s.voicing   = (int) r[2]->load();
    s.inversion = (int) r[3]->load();
    fillSidechain (s, (int) r[4]->load(), (int) r[5]->load(), r[6]->load(), r[7]->load(), r[8]->load(), (int) r[9]->load(), (int) r[10]->load(), (int) r[11]->load());
    return s;
}

void Crimson8Processor::setSettingsLinked (bool linked)
{
    if (! linked && isSettingsLinked())
    {
        for (int l = 1; l < c8::kLayers; ++l)
            for (int k = 0; k < kLayerSettings; ++k)
                if (auto* to = params.getParameter (layerParamId (layerSettingIds()[k], l)))
                    if (auto* from = params.getParameter (layerSettingIds()[k])) { to->beginChangeGesture(); to->setValueNotifyingHost (from->getValue()); to->endChangeGesture(); }
    }
    if (auto* prm = params.getParameter ("settingsLink")) { prm->beginChangeGesture(); prm->setValueNotifyingHost (linked ? 1.f : 0.f); prm->endChangeGesture(); }
}

void Crimson8Processor::setChordsLinked (bool linked)
{
    if (linked)
    {
        const auto first = layerData[0].read();
       #if NR_SYNTH
        if (! first.isBlank()) for (int l = 1; l < c8::kLayers; ++l) seedLayerSound (l);
       #endif
        for (int l = 1; l < c8::kLayers; ++l) layerData[l].write (first);
    }
    if (auto* prm = params.getParameter ("chordLink")) { prm->beginChangeGesture(); prm->setValueNotifyingHost (linked ? 1.f : 0.f); prm->endChangeGesture(); }
}

c8::Settings Crimson8Processor::currentSettings (int layer) const
{
    return layerSettings (baseSettings(), layer);
}

c8::Settings Crimson8Processor::baseSettings() const
{
    c8::Settings s;
    const auto* r = layerSetRaw[0];
    s.octave    = (int) r[0]->load();
    s.velocity  = (int) r[1]->load();
    s.voicing   = (int) r[2]->load();
    s.inversion = (int) r[3]->load();
    s.channel   = (int) params.getRawParameterValue ("channel")->load();
    fillSidechain (s, (int) r[4]->load(), (int) r[5]->load(), r[6]->load(), r[7]->load(), r[8]->load(), (int) r[9]->load(), (int) r[10]->load(), (int) r[11]->load());
    s.stoppedCell = selectedCell.load();
    return s;
}

void Crimson8Processor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.reset();
   #if NR_SYNTH
    synth.prepare (sampleRate);
   #endif
    events.reserve (512);
    triggers.reserve (256);
}

void Crimson8Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();
    diagBlocks.fetch_add (1);
    diagSamples.store (buffer.getNumSamples());
    diagChannels.store (buffer.getNumChannels());
    diagHasPlayhead.store (getPlayHead() != nullptr ? 1 : 0);

    c8::Transport t;
    t.bpm = previewBpm.load();   // a host that reports a tempo overrides this below
    double barStart = std::numeric_limits<double>::quiet_NaN();
    bool hasPpq = false;
    t.sampleRate = sr;
    t.numSamples = buffer.getNumSamples();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            t.playing = pos->getIsPlaying();
            t.recording = pos->getIsRecording();
            if (auto q = pos->getPpqPosition()) { t.ppq = *q; hasPpq = true; }
            if (auto q = pos->getPpqPositionOfLastBarStart()) barStart = *q;
            if (auto b = pos->getBpm()) t.bpm = *b;
            if (auto ts = pos->getTimeSignature()) { t.tsNum = ts->numerator; t.tsDen = ts->denominator; }
        }
    if (t.numSamples <= 0) return;

    const bool hostPlaying = t.playing;
    uiHostPlaying.store (hostPlaying);
    const double barLength = std::max (1, t.tsNum) * 4.0 / std::max (1, t.tsDen);
    if (hasPpq && ! std::isfinite (barStart)) barStart = std::floor (t.ppq / barLength) * barLength;
    const bool wasCapturing = take.state() == c8::LiveTake::Recording;
    const bool capture = take.beginBlock (hostPlaying, hasPpq ? t.ppq : std::numeric_limits<double>::quiet_NaN(), barStart, barLength,
                                          t.bpm / (60.0 * t.sampleRate), t.numSamples);
    // sequence preview: run our own clock while the host is stopped
    if (t.playing) internalPlay.store (false);
    if (internalRestart.exchange (false)) internalRunning = false;   // start again from the top of the loop
    const bool runInternal = ! t.playing && internalPlay.load();
    if (runInternal)
    {
        if (! internalRunning) internalPpq = 0.0;
        t.playing = true;
        t.ppq = internalPpq;
        internalPpq += t.numSamples * (t.bpm / 60.0) / t.sampleRate;
    }
    internalRunning = runInternal;

    c8::Pattern patterns[c8::kLayers];
    bool layerOn[c8::kLayers];
    const int length = getLength();
    for (int l = 0; l < c8::kLayers; ++l)
    {
        patterns[l] = layerData[l].read();
        patterns[l].numMeasures = length;
        layerOn[l] = isLayerOn (l);
    }
    const int active = juce::jlimit (0, c8::kLayers - 1, activeLayer.load());
    // A click selects a slot during playback, but must not queue an audition for later.
    const int audition = auditionRequest.exchange (-1);
    if (! hostPlaying && ! runInternal && audition >= 0)
    {
        if (audition < c8::kCells) engine.requestPreview (active, patterns[active].cells[audition], 0.7);
        else engine.requestNotePreview (active, audition - c8::kCells, 0.35);
    }

    auto settings = baseSettings();
    c8::Settings layerSet[c8::kLayers];
    for (int l = 0; l < c8::kLayers; ++l) layerSet[l] = layerSettings (settings, l);
    // In standby, do not consume or rescale the recorded region's MIDI on playback.
    const bool timelinePlayback = hostPlaying && isPrinted();
    if (timelinePlayback)
    {
        t.playing = false;
        for (auto& ls : layerSet) ls.scMode = c8::ScOff;
    }
    bool triggerMode = false;   // any layer that is on in Trigger mode takes the incoming notes
    for (int l = 0; l < c8::kLayers; ++l) triggerMode = triggerMode || (layerOn[l] && layerSet[l].scMode == c8::ScTrigger);

    // Trigger sidechain: incoming notes fire the chord instead of reaching the instrument
    triggers.clear();
    if (triggerMode)
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn()) triggers.push_back ({ meta.samplePosition, true, m.getNoteNumber(), (int) m.getVelocity() });
            else if (m.isNoteOff()) triggers.push_back ({ meta.samplePosition, false, m.getNoteNumber(), 0 });
        }

   #if NR_SYNTH
    engine.setCombineNotes (false);         // the synthesizer gives every layer its own voices, so nothing needs merging
    engine.setPerLayerControllers (true);   // the synthesizer keeps each layer's fades, glides and pump apart (one MIDI channel per layer, inside the plug-in)
   #else
    engine.setCombineNotes (isCombiningNotes());
   #endif
    engine.process (patterns, layerOn, layerSet, t, triggers, events);

    // keep incoming MIDI (so the track stays playable) and add the chords
    juce::MidiBuffer out;
    // REDLINE SYNTH tells its layers apart by MIDI channel (layer n is channel n); a take keeps the real channel, and only the
    // first layer's controllers (the one a MIDI file would carry too), since a take is one MIDI channel
    int capturePrimary = -1;
    for (int l = 0; l < c8::kLayers && capturePrimary < 0; ++l) if (layerOn[l] && ! patterns[l].isBlank()) capturePrimary = l;
    auto addGenerated = [&] (const juce::MidiMessage& m, int sample, int layer = 0)
    {
        auto routed = m;
       #if NR_SYNTH
        routed.setChannel (layer + 1);
       #endif
        out.addEvent (routed, sample);
        const bool controller = m.isController() || m.isPitchWheel();
        if (capture && (! controller || layer == capturePrimary || capturePrimary < 0)) take.add (sample, m.getRawData());
    };
    // LEVEL via CC reaches every layer
    auto addLevelCC = [&] (int cc, int value)
    {
        addGenerated (juce::MidiMessage::controllerEvent (settings.channel, cc, value), 0);
       #if NR_SYNTH
        for (int l = 1; l < c8::kLayers; ++l) out.addEvent (juce::MidiMessage::controllerEvent (l + 1, cc, value), 0);
       #endif
    };
    const int mix = (int) params.getRawParameterValue ("mix")->load();
    const double dry = timelinePlayback ? 1.0 : c8::mixDry (mix), wet = c8::mixWet (mix);
    const int level = (int) params.getRawParameterValue ("level")->load();

    const int levelMode = timelinePlayback ? -1 : (int) params.getRawParameterValue ("levelMode")->load();   // 0 velocity, 1 CC7, 2 CC11
    const int levelCC = levelMode == 1 ? 7 : levelMode == 2 ? 11 : -1;
    const double lv = levelMode == 0 ? level / 100.0 : 1.0;   // velocity mode scales every note-on

    // switching away from a CC: put the old controller back to full so nothing stays quiet
    if (lastLevelCC > 0 && lastLevelCC != levelCC)
    {
        addLevelCC (lastLevelCC, 127);
        lastLevelCC = -1; lastLevelSent = -1;
    }
    // CC modes: only sent once moved from 100%, so the instrument's own volume is left alone
    if (levelCC > 0 && (level != lastLevelSent || (capture && ! wasCapturing)) && (level < 100 || lastLevelSent >= 0))
    {
        addLevelCC (levelCC, (int) std::lround (127.0 * level / 100.0));
        lastLevelSent = level; lastLevelCC = levelCC;
    }

    for (const auto meta : midi)
    {
        auto m = meta.getMessage();
       #if NR_SYNTH
        m.setChannel (juce::jlimit (0, c8::kLayers - 1, activeLayer.load()) + 1);   // keys played into the synth sound like the layer being edited
       #endif
        if (triggerMode && m.isNoteOnOrOff()) continue;
        if (m.isNoteOn())
        {
            const int v = c8::scaleVelocity (m.getVelocity(), dry * lv);   // dry side of MIX
            if (v > 0) out.addEvent (juce::MidiMessage::noteOn (m.getChannel(), m.getNoteNumber(), (juce::uint8) v), meta.samplePosition);
            continue;
        }
        out.addEvent (m, meta.samplePosition);
    }
    for (const auto& e : events)
    {
        const int s = juce::jlimit (0, t.numSamples - 1, e.sample);
        if (e.bend) addGenerated (juce::MidiMessage::pitchWheel (e.channel, e.velocity), s, e.layer);
        else if (e.cc)
        {
            // Pump on the same controller as LEVEL: combine them
            const int v = e.note == levelCC ? (int) std::lround (e.velocity * level / 100.0) : e.velocity;
            addGenerated (juce::MidiMessage::controllerEvent (e.channel, e.note, v), s, e.layer);
        }
        else if (e.on)
        {
            const int v = c8::scaleVelocity (e.velocity, wet * lv);       // wet side of MIX
            if (v > 0) addGenerated (juce::MidiMessage::noteOn (e.channel, e.note, (juce::uint8) v), s, e.layer);
        }
        else addGenerated (juce::MidiMessage::noteOff (e.channel, e.note), s, e.layer);
    }
    if (capture) take.endBlock();
    midi.swapWith (out);
   #if NR_SYNTH
    renderSynth (buffer, midi);
    midi.clear();   // an instrument sends no MIDI on
   #endif
    diagEventsOut.fetch_add ((juce::uint64) midi.getNumEvents());
    for (const auto& e : events) if (e.on && ! e.cc) diagNoteOns.fetch_add (1);

    uiRecording.store (t.recording);

    uiPlayingCell.store (engine.playingCell (active));
    uiPlaying.store (t.playing);
    uiInternal.store (runInternal);
    uiPpq.store (t.ppq);
    uiBpm.store (t.bpm);
    uiTsNum.store (t.tsNum);
    uiTsDen.store (t.tsDen);
}

#if NR_SYNTH
// ---------------- synthesizer ----------------
void Crimson8Processor::renderSynth (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    float values[c8::syn::NumParams];
    for (int layer = 0; layer < c8::kLayers; ++layer)
    {
        for (int i = 0; i < c8::syn::NumParams; ++i) values[i] = synthRaw[layer][(size_t) i]->load();
        synth.setChannelParams (layer, values);   // each layer is a channel of the synth, with its own sound
    }
    const int editLayer = juce::jlimit (0, c8::kLayers - 1, activeLayer.load());

    // keys played on the editor's test keyboard: they sound like the layer being edited
    for (;;)
    {
        int s1, n1, s2, n2;
        testFifo.prepareToRead (1, s1, n1, s2, n2);
        if (n1 <= 0) break;
        const int code = testSlots[(size_t) s1];
        testFifo.finishedRead (1);
        const int note = code & 0x7f;
        midi.addEvent ((code & 0x100) ? juce::MidiMessage::noteOn (editLayer + 1, note, (juce::uint8) 100) : juce::MidiMessage::noteOff (editLayer + 1, note), 0);
    }

    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) return;
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (pos, n, meta.samplePosition);
        if (at > pos) { synth.render (left + pos, right + pos, at - pos); pos = at; }
        const auto m = meta.getMessage();
        const int chan = juce::jlimit (0, c8::syn::kChannels - 1, m.getChannel() - 1);
        if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getVelocity(), chan);
        else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber(), chan);
        else if (m.isPitchWheel()) synth.pitchBend (m.getPitchWheelValue(), chan);
        else if (m.isController()) synth.controller (m.getControllerNumber(), m.getControllerValue(), chan);
        else if (m.isAllNotesOff()) synth.allNotesOff();
        else if (m.isAllSoundOff()) synth.allSoundOff();
    }
    if (pos < n) synth.render (left + pos, right + pos, n - pos);
}

bool Crimson8Processor::applySynthPreset (int layer, int index)
{
    layer = juce::jlimit (0, c8::kLayers - 1, layer);
    const auto& list = c8::syn::presets();
    if (index < 0 || index >= (int) list.size()) return false;
    const auto values = c8::syn::presetValues (list[(size_t) index]);
    for (int i = 0; i < c8::syn::NumParams; ++i)
        if (auto* prm = params.getParameter (synthParamId (i, layer)))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (values[(size_t) i]));
            prm->endChangeGesture();
        }
    synthPresetIndex[layer] = index;
    return true;
}

// ---------------- MP3 export ----------------
c8::RenderedAudio Crimson8Processor::renderAudio (int loops, int sampleRate) const
{
    c8::Pattern pats[c8::kLayers];
    bool layerOn[c8::kLayers];
    for (int l = 0; l < c8::kLayers; ++l) { pats[l] = getPattern (l); layerOn[l] = isLayerOn (l); }
    float values[c8::kLayers][c8::syn::NumParams];
    for (int l = 0; l < c8::kLayers; ++l)
        for (int i = 0; i < c8::syn::NumParams; ++i) values[l][i] = synthRaw[l][(size_t) i]->load();

    c8::ExportSettings x;
    x.settings = baseSettings();
    x.perLayer = true;
    for (int l = 0; l < c8::kLayers; ++l) x.layers[l] = layerSettings (x.settings, l);
    x.mix = (int) params.getRawParameterValue ("mix")->load();
    x.level = (int) params.getRawParameterValue ("level")->load();
    x.levelMode = (int) params.getRawParameterValue ("levelMode")->load();
    x.bpm = exportBpm();
    x.ringOut = mp3RingOut.load();
    x.tsNum = juce::jmax (1, uiTsNum.load());
    x.tsDen = juce::jmax (1, uiTsDen.load());
    x.loops = juce::jmax (1, loops);
    x.sampleRate = sampleRate;
    return c8::renderSequenceAudio (pats, layerOn, values, x);
}

bool Crimson8Processor::exportMp3 (const juce::File& f, int loops, juce::String& message) const
{
    bool anything = false;
    for (int l = 0; l < c8::kLayers; ++l) anything = anything || (isLayerOn (l) && layerHasChords (l));
    if (! anything) { message = "NOTHING TO EXPORT  //  EVERY LAYER IS OFF OR EMPTY"; return false; }

    constexpr int kRate = 44100;
    const auto audio = renderAudio (loops, kRate);
    const auto mp3 = c8::encodeMp3 (audio.left.data(), audio.right.data(), audio.left.size(), kRate, 320);
    if (mp3.empty()) { message = "COULD NOT ENCODE THE MP3"; return false; }

    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk() || ! os.write (mp3.data(), mp3.size())) { message = "COULD NOT WRITE THE MP3 FILE"; return false; }
    os.flush();
    const double seconds = (double) audio.left.size() / kRate;
    message = "EXPORTED  " + f.getFileName().toUpperCase() + "  //  " + juce::String (seconds, 1) + " S AT " + juce::String (exportBpm(), 1) + " BPM";
    return true;
}

void Crimson8Processor::seedLayerSound (int layer)
{
    if (layer <= 0 || layer >= c8::kLayers || synthPresetIndex[layer] >= 0) return;
    for (int i = 0; i < c8::syn::NumParams; ++i)
    {
        const auto& info = c8::syn::paramTable()[i];
        if (std::abs (synthRaw[layer][(size_t) i]->load() - info.def) > (info.max - info.min) * 1e-4f) return;   // someone already shaped it
    }
    for (int i = 0; i < c8::syn::NumParams; ++i)
        if (auto* to = params.getParameter (synthParamId (i, layer)))
            if (auto* from = params.getParameter (synthParamId (i, 0))) { to->beginChangeGesture(); to->setValueNotifyingHost (from->getValue()); to->endChangeGesture(); }
    synthPresetIndex[layer] = synthPresetIndex[0];

    // this happens by itself (choosing a layer is enough), so it is not something to undo
    for (int i = 0; i < c8::syn::NumParams; ++i)
        if (auto* to = params.getParameter (synthParamId (i, layer))) touched.erase (to->getParameterIndex());
    baseSound[(size_t) layer] = synthPresetIndex[layer];
}

bool Crimson8Processor::synthEdited (int layer) const
{
    layer = juce::jlimit (0, c8::kLayers - 1, layer);
    const auto& list = c8::syn::presets();
    if (synthPresetIndex[layer] < 0 || synthPresetIndex[layer] >= (int) list.size()) return false;
    const auto values = c8::syn::presetValues (list[(size_t) synthPresetIndex[layer]]);
    for (int i = 0; i < c8::syn::NumParams; ++i)
    {
        const auto& info = c8::syn::paramTable()[i];
        const float tol = (info.max - info.min) * 0.004f;
        if (std::abs (synthRaw[layer][(size_t) i]->load() - values[(size_t) i]) > tol) return true;
    }
    return false;
}
#endif

// ---------------- state ----------------
void Crimson8Processor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = buildState().createXml())
    {
        xml->setAttribute ("mp3RingOut", mp3RingOut.load());
        xml->setAttribute ("previewBpm", previewBpm.load());   // only the standalone app uses it; it is not part of a .nrseq file
        copyXmlToBinary (*xml, destData);
    }
}

// one layer's chords as a tree: M nodes for the bar splits, C nodes for the slots
static juce::ValueTree seqToTree (const juce::String& type, const c8::Pattern& p)
{
    juce::ValueTree seq (type);
    for (int m = 0; m < c8::kMaxMeasures; ++m)
    {
        juce::ValueTree mt ("M");
        mt.setProperty ("i", m, nullptr);
        mt.setProperty ("div", p.division[m], nullptr);
        seq.appendChild (mt, nullptr);
    }
    for (int i = 0; i < c8::kCells; ++i)
    {
        juce::ValueTree c ("C");
        c.setProperty ("i", i, nullptr);
        c.setProperty ("root", p.cells[i].root, nullptr);
        c.setProperty ("mask", juce::String::toHexString ((juce::int64) p.cells[i].mask), nullptr);
        c.setProperty ("add", juce::String::toHexString ((juce::int64) p.cells[i].addMask), nullptr);
        c.setProperty ("rem", juce::String::toHexString ((juce::int64) p.cells[i].remMask), nullptr);
        c.setProperty ("oct", p.cells[i].octShift, nullptr);
        if (p.cells[i].vel > 0)        c.setProperty ("vel", p.cells[i].vel, nullptr);
        if (p.cells[i].voicing >= 0)   c.setProperty ("voi", p.cells[i].voicing, nullptr);
        if (p.cells[i].inversion >= 0) c.setProperty ("inv", p.cells[i].inversion, nullptr);
        if (p.cells[i].scMode >= 0)    c.setProperty ("scm", p.cells[i].scMode, nullptr);
        if (p.cells[i].scRate >= 0)    c.setProperty ("scr", p.cells[i].scRate, nullptr);
        if (p.cells[i].scGate >= 0)    c.setProperty ("scg", p.cells[i].scGate, nullptr);
        if (p.cells[i].scArpOct >= 0)  c.setProperty ("sco", p.cells[i].scArpOct, nullptr);
        if (p.cells[i].trMask != 0)
        {
            // transitions: "tm" is the set of effects, and each one has its own settings "t<type>l / a / b / c / d"
            c.setProperty ("tm", p.cells[i].trMask, nullptr);
            for (int t = 1; t < c8::TrNumTypes; ++t)
                if (p.cells[i].hasTr (t))
                {
                    const auto& x = p.cells[i].tr[t];
                    const juce::String k = "t" + juce::String (t);
                    c.setProperty (k + "l", x.len, nullptr);
                    c.setProperty (k + "a", x.a, nullptr);
                    c.setProperty (k + "b", x.b, nullptr);
                    if (x.c >= 0)                 c.setProperty (k + "c", x.c, nullptr);
                    if (x.d != c8::kSlideAuto)    c.setProperty (k + "d", x.d, nullptr);
                }
        }
        seq.appendChild (c, nullptr);
    }
    return seq;
}

static void treeToSeq (const juce::ValueTree& seq, c8::Pattern& p)
{
    for (auto child : seq)
    {
        const int i = child.getProperty ("i", -1);
        if (child.hasType ("M") && i >= 0 && i < c8::kMaxMeasures)
        {
            const int d = child.getProperty ("div", 1);
            p.division[i] = (d == 2 || d == 4) ? d : 1;
        }
        else if (child.hasType ("C") && i >= 0 && i < c8::kCells)
        {
            p.cells[i].root = juce::jlimit (-1, 11, (int) child.getProperty ("root", -1));
            p.cells[i].mask = (uint64_t) child.getProperty ("mask", "0").toString().getHexValue64();
            p.cells[i].addMask = (uint64_t) child.getProperty ("add", "0").toString().getHexValue64();
            p.cells[i].remMask = (uint64_t) child.getProperty ("rem", "0").toString().getHexValue64();
            p.cells[i].octShift = juce::jlimit (-3, 3, (int) child.getProperty ("oct", 0));
            p.cells[i].vel = juce::jlimit (0, 127, (int) child.getProperty ("vel", 0));
            p.cells[i].voicing = juce::jlimit (-1, 2, (int) child.getProperty ("voi", -1));
            p.cells[i].inversion = juce::jlimit (-1, 3, (int) child.getProperty ("inv", -1));
            const int scm = (int) child.getProperty ("scm", -1);
            p.cells[i].scMode = (scm == 0 || scm == 1 || (scm >= 5 && scm <= 11)) ? scm : -1;   // Off, Gate or an arpeggio; the rest belongs to the layer
            const int scr = (int) child.getProperty ("scr", -1);
            p.cells[i].scRate = (scr >= 0 && scr < (int) c8::scRates().size()) ? scr : -1;
            const int scg = (int) child.getProperty ("scg", -1);
            p.cells[i].scGate = scg < 0 ? -1 : juce::jlimit (5, 100, scg);
            const int sco = (int) child.getProperty ("sco", -1);
            p.cells[i].scArpOct = sco < 0 ? -1 : juce::jlimit (1, 3, sco);
            p.cells[i].clearTr();
            auto readTr = [&] (int type, const juce::String& k)   // k: "t" or "t<type>"
            {
                auto& x = p.cells[i].tr[type];
                x.len = juce::jlimit (1, 16, (int) child.getProperty (k + "l", 4));
                x.a = (int) child.getProperty (k + "a", -1);
                x.b = (int) child.getProperty (k + "b", -1);
                x.c = juce::jlimit (-1, (int) c8::CurveCount - 1, (int) child.getProperty (k + "c", -1));
                const int d = (int) child.getProperty (k + "d", c8::kSlideAuto);
                x.d = d == c8::kSlideAuto ? d : juce::jlimit (-24, 24, d);
            };
            if (child.hasProperty ("tm"))
            {
                for (int t = 1; t < c8::TrNumTypes; ++t)
                    if (((int) child.getProperty ("tm") >> t) & 1) { p.cells[i].addTr (t); readTr (t, "t" + juce::String (t)); }
            }
            else if (child.hasProperty ("tt"))   // files from before transitions could stack: one effect, settings "tl ta tb tc td"
            {
                const int t = juce::jlimit (0, (int) c8::TrNumTypes - 1, (int) child.getProperty ("tt", 0));
                if (t > 0) { p.cells[i].addTr (t); readTr (t, "t"); }
            }
        }
    }
}

// Layer 1 is the "SEQ" node, exactly as before layers existed; layers 2 to 4 are "SEQ2" to "SEQ4",
// written only when they hold chords, so older projects and files load unchanged.
static juce::String seqNodeName (int layer) { return layer == 0 ? juce::String ("SEQ") : "SEQ" + juce::String (layer + 1); }

juce::ValueTree Crimson8Processor::buildState()
{
    auto state = params.copyState();
    for (int l = 0; l < c8::kLayers; ++l)
        state.removeChild (state.getChildWithName (seqNodeName (l)), nullptr);
    for (int l = 0; l < c8::kLayers; ++l)
    {
        const auto p = layerData[l].read();
        if (l == 0 || ! p.isBlank()) state.appendChild (seqToTree (seqNodeName (l), p), nullptr);
    }
    state.setProperty ("presetName", presetName, nullptr);
   #if NR_SYNTH
    for (int l = 0; l < c8::kLayers; ++l) state.setProperty (l == 0 ? "synthPreset" : "synthPreset" + juce::String (l + 1), synthPresetIndex[l], nullptr);
   #endif
    return state;
}

void Crimson8Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    applyState (juce::ValueTree::fromXml (*xml));
    stateReplaced.store (true);
    mp3RingOut.store (xml->getBoolAttribute ("mp3RingOut", false));
    if (xml->hasAttribute ("previewBpm")) setPreviewBpm (xml->getDoubleAttribute ("previewBpm", 120.0));
}

void Crimson8Processor::applyState (juce::ValueTree state)
{
    if (! state.isValid() || ! state.hasType (params.state.getType())) return;
    auto seq = state.getChildWithName ("SEQ");
    if (state.hasProperty ("presetName")) presetName = state.getProperty ("presetName").toString();
   #if NR_SYNTH
    // replaceState() resets any parameter the new state doesn't list, so a sequence from a plugin
    // without a sound (a demo, or a file saved by NEO // REDLINE) must not take the sounds with it
    std::array<float, c8::syn::NumParams> keptSound[c8::kLayers] {};
    std::array<bool, c8::syn::NumParams> hasSound[c8::kLayers] {};
    bool layer1HasSound = false;
    for (int l = 0; l < c8::kLayers; ++l)
        for (int i = 0; i < c8::syn::NumParams; ++i)
        {
            keptSound[l][(size_t) i] = synthRaw[l][(size_t) i]->load();
            hasSound[l][(size_t) i] = state.getChildWithProperty ("id", synthParamId (i, l)).isValid();
            if (l == 0 && hasSound[0][(size_t) i]) layer1HasSound = true;
        }
    for (int l = 0; l < c8::kLayers; ++l)
    {
        const juce::String key = l == 0 ? "synthPreset" : "synthPreset" + juce::String (l + 1);
        if (state.hasProperty (key)) synthPresetIndex[l] = (int) state.getProperty (key);
        else if (l > 0 && state.hasProperty ("synthPreset")) synthPresetIndex[l] = (int) state.getProperty ("synthPreset");   // a project from before every layer had a sound
    }
   #endif
    params.replaceState (state);
   #if NR_SYNTH
    for (int l = 0; l < c8::kLayers; ++l)
        for (int i = 0; i < c8::syn::NumParams; ++i)
            if (! hasSound[l][(size_t) i])
                if (auto* prm = params.getParameter (synthParamId (i, l)))
                {
                    // a project saved before every layer had a sound: the other layers sound like layer 1 did; a state with no sound at all keeps the current ones
                    const float v = (l > 0 && layer1HasSound) ? synthRaw[0][(size_t) i]->load() : keptSound[l][(size_t) i];
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
                }
   #endif
    if (! seq.isValid()) return;
    c8::Pattern first = layerData[0].read();
    treeToSeq (seq, first);
    layerData[0].write (first);
    for (int l = 1; l < c8::kLayers; ++l)
    {
        c8::Pattern p;   // a layer the state doesn't list is empty
        treeToSeq (state.getChildWithName (seqNodeName (l)), p);
        layerData[l].write (p);
    }
}

void Crimson8Processor::clearLayer (int layer)
{
    layer = juce::jlimit (0, c8::kLayers - 1, layer);
    auto p = layerData[layer].read();
    for (auto& c : p.cells) c = {};
    setPattern (layer, p);   // with the chords linked, every layer is cleared
}

// ---------------- undo / redo ----------------
bool Crimson8Processor::isUndoable (int index) const
{
    // "printed" (standby) switches itself on and off around DROP MIDI and REC TAKE
    auto* prm = dynamic_cast<juce::AudioProcessorParameterWithID*> (getParameters()[index]);
    return prm != nullptr && prm->paramID != "printed";
}

void Crimson8Processor::parameterGestureChanged (int index, bool starting)
{
    if (restoringStep) return;
    lastGestureMs = juce::Time::getMillisecondCounter();
    if (starting && isUndoable (index)) touched.emplace (index, getParameters()[index]->getValue());   // the first value wins
}

std::array<int, c8::kLayers> Crimson8Processor::soundIndices() const
{
    std::array<int, c8::kLayers> a {};
   #if NR_SYNTH
    for (int l = 0; l < c8::kLayers; ++l) a[(size_t) l] = synthPresetIndex[l];
   #endif
    return a;
}

void Crimson8Processor::takeUndoBaseline()
{
    for (int l = 0; l < c8::kLayers; ++l) baseLayers[l] = seqToTree ("SEQ", layerData[l].read());
    baseName = presetName;
    baseSound = soundIndices();
    touched.clear();
}

void Crimson8Processor::resetUndo()
{
    undoSteps.clear();
    redoSteps.clear();
    takeUndoBaseline();
}

void Crimson8Processor::commitUndo()
{
    if (stateReplaced.exchange (false)) { resetUndo(); return; }

    UndoStep step;
    for (const auto& [index, before] : touched)
    {
        const float after = getParameters()[index]->getValue();
        if (std::abs (after - before) > 1e-6f) step.params.push_back ({ index, before, after });
    }
    for (int l = 0; l < c8::kLayers; ++l)
    {
        const auto now = seqToTree ("SEQ", layerData[l].read());
        if (! now.isEquivalentTo (baseLayers[l])) step.layers.push_back ({ l, baseLayers[l], now });
    }
    step.nameBefore = baseName;           step.nameAfter = presetName;
    step.soundBefore = baseSound;         step.soundAfter = soundIndices();
    takeUndoBaseline();

    // a new name alone (saving the sequence) is not a step
    if (step.params.empty() && step.layers.empty() && step.soundBefore == step.soundAfter) return;
    undoSteps.push_back (std::move (step));
    if ((int) undoSteps.size() > kUndoSteps) undoSteps.erase (undoSteps.begin());
    redoSteps.clear();
}

void Crimson8Processor::commitUndoWhenSettled()
{
    if (stateReplaced.load() || juce::Time::getMillisecondCounter() - lastGestureMs >= 400) commitUndo();
}

void Crimson8Processor::captureForUndo()
{
    commitUndo();
    for (int i = 0; i < getParameters().size(); ++i)
        if (isUndoable (i)) touched.emplace (i, getParameters()[i]->getValue());
}

int Crimson8Processor::stepHistory (bool backwards)
{
    commitUndo();   // anything not yet closed is the newest step
    auto& from = backwards ? undoSteps : redoSteps;
    auto& to   = backwards ? redoSteps : undoSteps;
    if (from.empty()) return -1;
    auto step = std::move (from.back());
    from.pop_back();

    int changedLayers = 0;
    restoringStep = true;
    for (const auto& l : step.layers)
    {
        c8::Pattern p;
        treeToSeq (backwards ? l.before : l.after, p);
        layerData[l.layer].write (p);   // not setPattern(): with the chords linked, that would copy one layer onto all
        changedLayers |= 1 << l.layer;
    }
    for (const auto& x : step.params)
    {
        auto* prm = getParameters()[x.index];
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (backwards ? x.before : x.after);
        prm->endChangeGesture();
    }
   #if NR_SYNTH
    for (int l = 0; l < c8::kLayers; ++l)
        if (step.soundBefore[(size_t) l] != step.soundAfter[(size_t) l])
            synthPresetIndex[l] = (backwards ? step.soundBefore : step.soundAfter)[(size_t) l];
   #endif
    if (step.nameBefore != step.nameAfter) presetName = backwards ? step.nameBefore : step.nameAfter;
    restoringStep = false;

    takeUndoBaseline();
    to.push_back (std::move (step));
    return changedLayers;
}

// ---------------- sequence files ----------------
juce::String Crimson8Processor::appVersion()
{
   #ifdef JucePlugin_VersionString
    return JucePlugin_VersionString;
   #else
    return "dev";
   #endif
}

static juce::String getApplicationVersion()
{
   #ifdef JucePlugin_VersionString
    return JucePlugin_VersionString;
   #else
    return "dev";
   #endif
}

bool Crimson8Processor::saveSequence (const juce::File& f)
{
    auto xml = buildState().createXml();
    if (xml == nullptr) return false;
    presetName = f.getFileNameWithoutExtension();
    xml->setAttribute ("presetName", presetName);
    xml->setAttribute ("format", "NEO REDLINE sequence");
    xml->setAttribute ("version", getApplicationVersion());
    return xml->writeTo (f);
}

bool Crimson8Processor::loadSequence (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (params.state.getType()) || ! state.getChildWithName ("SEQ").isValid()) return false;
    state.removeProperty ("format", nullptr);
    state.removeProperty ("version", nullptr);
    applyState (state);
    activeLayer.store (0);
    presetName = f.getFileNameWithoutExtension();
    return true;
}

bool Crimson8Processor::importMidi (const juce::File& f, juce::String& message)
{
    juce::FileInputStream in (f);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in)) { message = "NOT A MIDI FILE"; return false; }
    const int tpq = mf.getTimeFormat();
    if (tpq <= 0) { message = "THAT MIDI FILE USES SMPTE TIMING, WHICH IS NOT SUPPORTED"; return false; }

    std::vector<c8::ImportNote> notes;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t));
        seq.updateMatchedPairs();
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            auto* ev = seq.getEventPointer (i);
            const auto& m = ev->message;
            if (! m.isNoteOn() || m.getChannel() == 10) continue;   // channel 10 is drums
            const double start = m.getTimeStamp() / tpq;
            const double end = ev->noteOffObject != nullptr ? ev->noteOffObject->message.getTimeStamp() / tpq : start + 1.0;
            notes.push_back ({ start, end, m.getNoteNumber(), m.getVelocity() });
        }
    }
    if (notes.empty()) { message = "NO NOTES IN THAT MIDI FILE"; return false; }

    const auto r = c8::importNotes (notes, currentSettings());
    if (r.slots == 0) { message = "NO NOTES IN THAT MIDI FILE"; return false; }
    setPattern (r.pattern);
    if (auto* prm = params.getParameter ("length")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) r.bars));
    presetName = f.getFileNameWithoutExtension();
    message = "IMPORTED  " + f.getFileName().toUpperCase() + "  //  " + juce::String (r.bars) + (r.bars == 1 ? " BAR, " : " BARS, ")
            + juce::String (r.slots) + (r.slots == 1 ? " CHORD" : " CHORDS")
            + (r.tooLong ? "  //  ONLY THE FIRST 8 BARS FIT" : "");
    return true;
}

// ---------------- factory presets ----------------
int Crimson8Processor::getNumPrograms()
{
    int n = 0; c8::factoryPresets (n);
    return n + 1;
}

const juce::String Crimson8Processor::getProgramName (int i)
{
    int n = 0; auto* p = c8::factoryPresets (n);
    return (i >= 1 && i <= n) ? juce::String (p[i - 1].name) : juce::String ("Current");
}

void Crimson8Processor::setCurrentProgram (int i)
{
    currentProgram = i;
    if (i >= 1 && loadFactoryPreset (i - 1)) stateReplaced.store (true);
}

bool Crimson8Processor::loadFactoryPreset (int index)
{
    int n = 0; auto* p = c8::factoryPresets (n);
    if (index < 0 || index >= n) return false;
    auto xml = juce::parseXML (juce::String::fromUTF8 (p[index].xml));
    if (xml == nullptr) return false;
    auto state = juce::ValueTree::fromXml (*xml);
    // a preset only lists what it sets: start from defaults for everything else
    // (the sound of REDLINE SYNTH, the "s_" parameters, is not part of a sequence)
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (! r->paramID.startsWith ("s_") && ! state.getChildWithProperty ("id", r->paramID).isValid())
                r->setValueNotifyingHost (r->getDefaultValue());
    c8::Pattern blank;
    for (auto& c : blank.cells) c = {};
    for (auto& d : blank.division) d = 1;
    for (auto& layer : layerData) layer.write (blank);
    applyState (state);
    activeLayer.store (0);
    presetName = p[index].name;
    return true;
}

// ---------------- MIDI export ----------------
bool Crimson8Processor::armTake()
{
    if (uiHostPlaying.load() || ! take.arm()) return false;
    if (isPrinted()) setPrinted (false);
    return true;
}

juce::MidiFile Crimson8Processor::renderTake() const
{
    juce::MidiFile file;
    const auto state = take.state();
    if (state != c8::LiveTake::Ready && state != c8::LiveTake::Full) return file;

    std::vector<c8::LiveTake::Event> eventsInTime (take.begin(), take.end());
    std::stable_sort (eventsInTime.begin(), eventsInTime.end(), [] (const auto& a, const auto& b) { return a.tick < b.tick; });
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "NEO REDLINE Take"));
    bool held[16][128] {}, bent[16] {}, ccChanged[16][2] {};
    double end = std::ceil (take.lengthTicks());
    for (const auto& e : eventsInTime)
    {
        const juce::MidiMessage m (e.bytes, 3, std::round (e.tick));
        const int ch = m.getChannel() - 1;
        if (m.isNoteOnOrOff())
        {
            auto& on = held[ch][m.getNoteNumber()];
            if (m.isNoteOff() && ! on) continue;
            if (m.isNoteOn() && on)
                seq.addEvent (juce::MidiMessage::noteOff (ch + 1, m.getNoteNumber()), m.getTimeStamp());
            on = m.isNoteOn();
            if (on) end = std::max (end, m.getTimeStamp() + 1.0);
        }
        else if (m.isPitchWheel()) bent[ch] = m.getPitchWheelValue() != 8192;
        else if (m.isController())
        {
            const int cc = m.getControllerNumber();
            if (cc == 7 || cc == 11) ccChanged[ch][cc == 11] = m.getControllerValue() != 127;
        }
        seq.addEvent (m);
    }
    for (int ch = 0; ch < 16; ++ch)
    {
        for (int n = 0; n < 128; ++n)
            if (held[ch][n]) seq.addEvent (juce::MidiMessage::noteOff (ch + 1, n), end);
        if (bent[ch]) seq.addEvent (juce::MidiMessage::pitchWheel (ch + 1, 8192), end);
        if (ccChanged[ch][0]) seq.addEvent (juce::MidiMessage::controllerEvent (ch + 1, 7, 127), end);
        if (ccChanged[ch][1]) seq.addEvent (juce::MidiMessage::controllerEvent (ch + 1, 11, 127), end);
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), end);
    file.setTicksPerQuarterNote (c8::LiveTake::tpq);
    file.addTrack (seq);
    return file;
}

// Renders the loop offline with the same engine that plays it, so gate rhythms and pump curves match.
juce::MidiFile Crimson8Processor::renderMidi (int loops) const
{
    constexpr int tpq = 960;
    c8::Pattern pats[c8::kLayers];
    bool layerOn[c8::kLayers];
    for (int l = 0; l < c8::kLayers; ++l) { pats[l] = getPattern (l); layerOn[l] = isLayerOn (l); }
    const c8::Pattern& pat = pats[0];
    c8::Settings s = baseSettings();
    c8::Settings layerSet[c8::kLayers];
    for (int l = 0; l < c8::kLayers; ++l)
    {
        layerSet[l] = layerSettings (s, l);
        if (layerSet[l].scMode == c8::ScTrigger) layerSet[l].scMode = c8::ScOff;   // nothing to trigger offline
    }

    c8::Transport t;
    t.playing = true;
    t.bpm = 120.0;
    t.sampleRate = 120.0 / 60.0 * tpq;   // one "sample" = one tick
    t.numSamples = tpq;
    t.tsNum = juce::jmax (1, uiTsNum.load());
    t.tsDen = juce::jmax (1, uiTsDen.load());
    const double barLen = t.tsNum * 4.0 / t.tsDen;
    const long totalTicks = (long) std::llround (barLen * pat.numMeasures * juce::jmax (1, loops) * tpq);

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "NEO // REDLINE"), 0);
    // no tempo or time-signature events: they make Logic ask "Also import tempo information?"
    // on every drop, and the project's own tempo and meter should win anyway

    c8::LayeredEngine e;
    e.reset();
    e.setCombineNotes (isCombiningNotes());
    const std::vector<c8::TriggerEvent> noTriggers;
    std::vector<c8::NoteEvent> ev;
    const double wet = c8::mixWet ((int) params.getRawParameterValue ("mix")->load());
    const int level = (int) params.getRawParameterValue ("level")->load();
    const int levelMode = (int) params.getRawParameterValue ("levelMode")->load();
    const int levelCC = levelMode == 1 ? 7 : levelMode == 2 ? 11 : -1;
    const double lv = levelMode == 0 ? level / 100.0 : 1.0;
    if (levelCC > 0 && level < 100) seq.addEvent (juce::MidiMessage::controllerEvent (s.channel, levelCC, (int) std::lround (127.0 * level / 100.0)), 0.0);
    auto add = [&] (const c8::NoteEvent& x, long tick)
    {
        if (x.bend) seq.addEvent (juce::MidiMessage::pitchWheel (x.channel, x.velocity), (double) tick);
        else if (x.cc) seq.addEvent (juce::MidiMessage::controllerEvent (x.channel, x.note, x.note == levelCC ? (int) std::lround (x.velocity * level / 100.0) : x.velocity), (double) tick);
        else if (x.on) { const int v = c8::scaleVelocity (x.velocity, wet * lv); if (v > 0) seq.addEvent (juce::MidiMessage::noteOn (x.channel, x.note, (juce::uint8) v), (double) tick); }
        else seq.addEvent (juce::MidiMessage::noteOff (x.channel, x.note), (double) tick);
    };
    for (long pos = 0; pos < totalTicks; pos += tpq)
    {
        t.ppq = (double) pos / tpq;
        t.numSamples = (int) juce::jmin ((long) tpq, totalTicks - pos);
        e.process (pats, layerOn, layerSet, t, noTriggers, ev);
        for (const auto& x : ev) add (x, pos + x.sample);
    }
    // release everything at the loop end
    t.playing = false;
    t.numSamples = 1;
    e.process (pats, layerOn, layerSet, t, noTriggers, ev);
    for (const auto& x : ev) add (x, totalTicks);

    seq.addEvent (juce::MidiMessage::endOfTrack(), (double) totalTicks);
    seq.updateMatchedPairs();
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);
    return mf;
}

bool Crimson8Processor::exportMidi (const juce::File& f, int loops) const
{
    auto mf = renderMidi (loops);
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk()) return false;
    return mf.writeTo (os, 1);
}

juce::AudioProcessorEditor* Crimson8Processor::createEditor()
{
   #if JUCE_IOS
    return new IosEditorHost (*this);
   #else
    return new Crimson8Editor (*this);
   #endif
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Crimson8Processor(); }
