#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "IosEditorHost.h"
#include "MidiImport.h"
#include <limits>
#if NR_SYNTH
 #include "SynthPresets.h"
#endif

juce::AudioProcessor::BusesProperties Crimson8Processor::makeBuses()
{
   #if NR_SYNTH
    return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
   #else
    return BusesProperties();   // MIDI effect: no audio buses
   #endif
}

Crimson8Processor::Crimson8Processor()
    : AudioProcessor (makeBuses()),
      params (*this, nullptr, "C8", createLayout())
{
   #if NR_SYNTH
    for (int i = 0; i < c8::syn::NumParams; ++i)
        synthRaw[(size_t) i] = params.getRawParameterValue (c8::syn::paramTable()[i].id);
   #endif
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
    shared.write (p);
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
                                                   StringArray { "Off", "Gate", "Pump (CC11)", "Pump (CC7)", "Trigger", "Arp Up", "Arp Down", "Arp Up/Down", "Arp Random" }, 0));
    StringArray rates;
    for (const auto& r : c8::scRates()) rates.add (r.first);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scRate", 2 }, "Sidechain Rate", rates, 1));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "scGate", 2 }, "Gate Length %", 5, 100, 50));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "scDepth", 2 }, "Pump Depth %", 0, 100, 80));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "scRelease", 2 }, "Pump Release %", 5, 100, 60));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "arpOct", 5 }, "Arp Octaves", 1, 3, 1));

    // output: MIX = wet (NEO's chords) / dry (incoming notes), LEVEL = MIDI volume (CC7)
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "mix", 3 }, "Mix (dry/wet)", 0, 100, 50));
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "level", 3 }, "Level", 0, 100, 100));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "levelMode", 3 }, "Level via",
                                                   juce::StringArray { "Velocity", "CC7 (volume)", "CC11 (expression)" }, 0));

    // "printed": the sequence has been dropped onto the timeline, so stop generating while the host plays
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "printed", 2 }, "Printed (standby)", false));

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
   #endif
    return l;
}

c8::Settings Crimson8Processor::currentSettings() const
{
    c8::Settings s;
    s.octave    = (int) params.getRawParameterValue ("octave")->load();
    s.velocity  = (int) params.getRawParameterValue ("velocity")->load();
    s.voicing   = (int) params.getRawParameterValue ("voicing")->load();
    s.inversion = (int) params.getRawParameterValue ("inversion")->load();
    s.channel   = (int) params.getRawParameterValue ("channel")->load();

    const int mode = (int) params.getRawParameterValue ("scMode")->load();
    s.scMode = mode == 1 ? c8::ScGate : (mode == 2 || mode == 3) ? c8::ScPump : mode == 4 ? c8::ScTrigger : mode >= 5 ? c8::ScArp : c8::ScOff;
    s.arpPattern = mode >= 5 ? juce::jlimit (0, (int) c8::ArpNumPatterns - 1, mode - 5) : (int) c8::ArpUp;
    s.arpOctaves = (int) params.getRawParameterValue ("arpOct")->load();
    s.scCC = mode == 3 ? 7 : 11;
    const auto& rates = c8::scRates();
    s.scRate    = rates[(size_t) juce::jlimit (0, (int) rates.size() - 1, (int) params.getRawParameterValue ("scRate")->load())].second;
    s.scGate    = params.getRawParameterValue ("scGate")->load() / 100.0;
    s.scDepth   = params.getRawParameterValue ("scDepth")->load() / 100.0;
    s.scRelease = params.getRawParameterValue ("scRelease")->load() / 100.0;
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

    const auto pattern = getPattern();
    // A click selects a slot during playback, but must not queue an audition for later.
    const int audition = auditionRequest.exchange (-1);
    if (! hostPlaying && ! runInternal && audition >= 0)
    {
        if (audition < c8::kCells) engine.requestPreview (pattern.cells[audition], 0.7);
        else engine.requestNotePreview (audition - c8::kCells, 0.35);
    }

    auto settings = currentSettings();
    // In standby, do not consume or rescale the recorded region's MIDI on playback.
    const bool timelinePlayback = hostPlaying && isPrinted();
    if (timelinePlayback)
    {
        t.playing = false;
        settings.scMode = c8::ScOff;
    }
    const bool triggerMode = settings.scMode == c8::ScTrigger;

    // Trigger sidechain: incoming notes fire the chord instead of reaching the instrument
    triggers.clear();
    if (triggerMode)
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn()) triggers.push_back ({ meta.samplePosition, true, m.getNoteNumber(), (int) m.getVelocity() });
            else if (m.isNoteOff()) triggers.push_back ({ meta.samplePosition, false, m.getNoteNumber(), 0 });
        }

    engine.process (pattern, settings, t, triggers, events);

    // keep incoming MIDI (so the track stays playable) and add the chords
    juce::MidiBuffer out;
    auto addGenerated = [&] (const juce::MidiMessage& m, int sample)
    {
        out.addEvent (m, sample);
        if (capture) take.add (sample, m.getRawData());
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
        addGenerated (juce::MidiMessage::controllerEvent (settings.channel, lastLevelCC, 127), 0);
        lastLevelCC = -1; lastLevelSent = -1;
    }
    // CC modes: only sent once moved from 100%, so the instrument's own volume is left alone
    if (levelCC > 0 && (level != lastLevelSent || (capture && ! wasCapturing)) && (level < 100 || lastLevelSent >= 0))
    {
        addGenerated (juce::MidiMessage::controllerEvent (settings.channel, levelCC, (int) std::lround (127.0 * level / 100.0)), 0);
        lastLevelSent = level; lastLevelCC = levelCC;
    }

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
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
        if (e.bend) addGenerated (juce::MidiMessage::pitchWheel (e.channel, e.velocity), s);
        else if (e.cc)
        {
            // Pump on the same controller as LEVEL: combine them
            const int v = e.note == levelCC ? (int) std::lround (e.velocity * level / 100.0) : e.velocity;
            addGenerated (juce::MidiMessage::controllerEvent (e.channel, e.note, v), s);
        }
        else if (e.on)
        {
            const int v = c8::scaleVelocity (e.velocity, wet * lv);       // wet side of MIX
            if (v > 0) addGenerated (juce::MidiMessage::noteOn (e.channel, e.note, (juce::uint8) v), s);
        }
        else addGenerated (juce::MidiMessage::noteOff (e.channel, e.note), s);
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

    uiPlayingCell.store (engine.playingCell());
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
    for (int i = 0; i < c8::syn::NumParams; ++i) values[i] = synthRaw[(size_t) i]->load();
    synth.setParams (values);

    // keys played on the editor's test keyboard
    for (;;)
    {
        int s1, n1, s2, n2;
        testFifo.prepareToRead (1, s1, n1, s2, n2);
        if (n1 <= 0) break;
        const int code = testSlots[(size_t) s1];
        testFifo.finishedRead (1);
        const int note = code & 0x7f;
        midi.addEvent ((code & 0x100) ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, note), 0);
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
        if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getVelocity());
        else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) synth.pitchBend (m.getPitchWheelValue());
        else if (m.isController()) synth.controller (m.getControllerNumber(), m.getControllerValue());
        else if (m.isAllNotesOff()) synth.allNotesOff();
        else if (m.isAllSoundOff()) synth.allSoundOff();
    }
    if (pos < n) synth.render (left + pos, right + pos, n - pos);
}

bool Crimson8Processor::applySynthPreset (int index)
{
    const auto& list = c8::syn::presets();
    if (index < 0 || index >= (int) list.size()) return false;
    const auto values = c8::syn::presetValues (list[(size_t) index]);
    for (int i = 0; i < c8::syn::NumParams; ++i)
        if (auto* prm = params.getParameter (c8::syn::paramTable()[i].id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (values[(size_t) i]));
            prm->endChangeGesture();
        }
    synthPresetIndex = index;
    return true;
}

bool Crimson8Processor::synthEdited() const
{
    const auto& list = c8::syn::presets();
    if (synthPresetIndex < 0 || synthPresetIndex >= (int) list.size()) return false;
    const auto values = c8::syn::presetValues (list[(size_t) synthPresetIndex]);
    for (int i = 0; i < c8::syn::NumParams; ++i)
    {
        const auto& info = c8::syn::paramTable()[i];
        const float tol = (info.max - info.min) * 0.004f;
        if (std::abs (synthRaw[(size_t) i]->load() - values[(size_t) i]) > tol) return true;
    }
    return false;
}
#endif

// ---------------- state ----------------
void Crimson8Processor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = buildState().createXml()) copyXmlToBinary (*xml, destData);
}

juce::ValueTree Crimson8Processor::buildState()
{
    auto state = params.copyState();
    juce::ValueTree seq ("SEQ");
    const auto p = shared.read();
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
        if (p.cells[i].trType != 0)
        {
            c.setProperty ("tt", p.cells[i].trType, nullptr);
            c.setProperty ("tl", p.cells[i].trLen, nullptr);
            c.setProperty ("ta", p.cells[i].trA, nullptr);
            c.setProperty ("tb", p.cells[i].trB, nullptr);
            if (p.cells[i].trC >= 0)                  c.setProperty ("tc", p.cells[i].trC, nullptr);
            if (p.cells[i].trD != c8::kSlideAuto)     c.setProperty ("td", p.cells[i].trD, nullptr);
        }
        seq.appendChild (c, nullptr);
    }
    state.removeChild (state.getChildWithName ("SEQ"), nullptr);
    state.appendChild (seq, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
   #if NR_SYNTH
    state.setProperty ("synthPreset", synthPresetIndex, nullptr);
   #endif
    return state;
}

void Crimson8Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    applyState (juce::ValueTree::fromXml (*xml));
}

void Crimson8Processor::applyState (juce::ValueTree state)
{
    if (! state.isValid() || ! state.hasType (params.state.getType())) return;
    auto seq = state.getChildWithName ("SEQ");
    if (state.hasProperty ("presetName")) presetName = state.getProperty ("presetName").toString();
   #if NR_SYNTH
    if (state.hasProperty ("synthPreset")) synthPresetIndex = (int) state.getProperty ("synthPreset");
    // replaceState() resets any parameter the new state doesn't list, so a sequence from a plugin
    // without a sound (a demo, or a file saved by NEO // REDLINE) must not take the sound with it
    std::array<float, c8::syn::NumParams> keptSound {};
    std::array<bool, c8::syn::NumParams> hasSound {};
    for (int i = 0; i < c8::syn::NumParams; ++i)
    {
        keptSound[(size_t) i] = synthRaw[(size_t) i]->load();
        hasSound[(size_t) i] = state.getChildWithProperty ("id", c8::syn::paramTable()[i].id).isValid();
    }
   #endif
    params.replaceState (state);
   #if NR_SYNTH
    for (int i = 0; i < c8::syn::NumParams; ++i)
        if (! hasSound[(size_t) i])
            if (auto* prm = params.getParameter (c8::syn::paramTable()[i].id))
                prm->setValueNotifyingHost (prm->convertTo0to1 (keptSound[(size_t) i]));
   #endif
    if (! seq.isValid()) return;
    c8::Pattern p = shared.read();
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
            p.cells[i].trType = juce::jlimit (0, (int) c8::TrNumTypes - 1, (int) child.getProperty ("tt", 0));
            p.cells[i].trLen = juce::jlimit (1, 16, (int) child.getProperty ("tl", 4));
            p.cells[i].trA = (int) child.getProperty ("ta", -1);
            p.cells[i].trB = (int) child.getProperty ("tb", -1);
            p.cells[i].trC = juce::jlimit (-1, (int) c8::CurveCount - 1, (int) child.getProperty ("tc", -1));
            const int td = (int) child.getProperty ("td", c8::kSlideAuto);
            p.cells[i].trD = td == c8::kSlideAuto ? td : juce::jlimit (-24, 24, td);
        }
    }
    shared.write (p);
}

// ---------------- sequence files ----------------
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
    if (i >= 1) loadFactoryPreset (i - 1);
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
    shared.write (blank);
    applyState (state);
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
    c8::Pattern pat = getPattern();
    c8::Settings s = currentSettings();
    if (s.scMode == c8::ScTrigger) s.scMode = c8::ScOff;   // nothing to trigger offline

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

    c8::Engine e;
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
        e.process (pat, s, t, ev);
        for (const auto& x : ev) add (x, pos + x.sample);
    }
    // release everything at the loop end
    t.playing = false;
    t.numSamples = 1;
    e.process (pat, s, t, ev);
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
