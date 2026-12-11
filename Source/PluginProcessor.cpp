#include "PluginProcessor.h"
#include "PluginEditor.h"

Crimson8Processor::Crimson8Processor()
    : AudioProcessor (BusesProperties()), // MIDI effect: no audio buses
      params (*this, nullptr, "C8", createLayout())
{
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
    return s;
}

void Crimson8Processor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.reset();
    events.reserve (512);
}

void Crimson8Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();
    diagBlocks.fetch_add (1);
    diagSamples.store (buffer.getNumSamples());
    diagChannels.store (buffer.getNumChannels());
    diagHasPlayhead.store (getPlayHead() != nullptr ? 1 : 0);

    c8::Transport t;
    t.sampleRate = sr;
    t.numSamples = buffer.getNumSamples();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            t.playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) t.ppq = *q;
            if (auto b = pos->getBpm()) t.bpm = *b;
            if (auto ts = pos->getTimeSignature()) { t.tsNum = ts->numerator; t.tsDen = ts->denominator; }
        }
    if (t.numSamples <= 0) return;

    // sequence preview: run our own clock while the host is stopped
    if (t.playing) internalPlay.store (false);
    const bool runInternal = ! t.playing && internalPlay.load();
    if (runInternal)
    {
        if (! internalRunning) internalPpq = 0.0;
        t.playing = true;
        t.ppq = internalPpq;
        internalPpq += t.numSamples * (t.bpm / 60.0) / t.sampleRate;
    }
    internalRunning = runInternal;

    const int pc = previewCounter.load();
    if (pc != previewSeen)
    {
        previewSeen = pc;
        engine.requestPreview (c8::Cell { previewRoot.load(), previewMask.load(), previewAdd.load(), previewRem.load(), previewOct.load() },
                               previewSeconds.exchange (0.7));
    }
    const int rc = releaseCounter.load();
    if (rc != releaseSeen) { releaseSeen = rc; engine.releasePreview(); }

    engine.process (getPattern(), currentSettings(), t, events);

    // keep incoming MIDI (so the track stays playable) and add the chords
    juce::MidiBuffer out;
    for (const auto meta : midi) out.addEvent (meta.getMessage(), meta.samplePosition);
    for (const auto& e : events)
    {
        const int s = juce::jlimit (0, t.numSamples - 1, e.sample);
        out.addEvent (e.on ? juce::MidiMessage::noteOn (e.channel, e.note, (juce::uint8) e.velocity)
                           : juce::MidiMessage::noteOff (e.channel, e.note), s);
    }
    midi.swapWith (out);
    diagEventsOut.fetch_add ((juce::uint64) midi.getNumEvents());
    for (const auto& e : events) if (e.on) diagNoteOns.fetch_add (1);

    uiPlayingCell.store (engine.playingCell());
    uiPlaying.store (t.playing);
    uiInternal.store (runInternal);
    uiPpq.store (t.ppq);
    uiBpm.store (t.bpm);
    uiTsNum.store (t.tsNum);
    uiTsDen.store (t.tsDen);
}

// ---------------- state ----------------
void Crimson8Processor::getStateInformation (juce::MemoryBlock& destData)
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
        seq.appendChild (c, nullptr);
    }
    state.removeChild (state.getChildWithName ("SEQ"), nullptr);
    state.appendChild (seq, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void Crimson8Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.isValid()) return;
    auto seq = state.getChildWithName ("SEQ");
    params.replaceState (state);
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
        }
    }
    shared.write (p);
}

juce::AudioProcessorEditor* Crimson8Processor::createEditor() { return new Crimson8Editor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Crimson8Processor(); }
