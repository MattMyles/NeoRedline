// Renders the NEO // REDLINE editor to PNG files for visual checks (no host needed).
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#if NR_SYNTH
 #include "../Source/SynthPanel.h"
 #include "../Source/SynthPresets.h"
#endif

static uint64_t bit (const char* n)
{
    const auto& t = c8::chordTypes();
    for (int i = 0; i < (int) t.size(); ++i) if (juce::String (t[(size_t) i].name) == n) return uint64_t (1) << i;
    return 0;
}

static void save (juce::Component& c, const juce::String& path)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
    juce::File f (path); f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("wrote %s (%dx%d)\n", path.toRawUTF8(), img.getWidth(), img.getHeight());
}

#if ! NR_SYNTH
static bool checkTransport()
{
    struct PlayHead : juce::AudioPlayHead
    {
        PositionInfo position;
        juce::Optional<PositionInfo> getPosition() const override { return position; }
    } host;
    Crimson8Processor proc;
    proc.setPlayHead (&host);
    proc.prepareToPlay (48000.0, 512);
    auto p = proc.getPattern();
    p.cells[0] = { 0, bit ("maj") };
    proc.setPattern (p);
    juce::AudioBuffer<float> audio (0, 512);
    juce::MidiBuffer midi;

    host.position.setIsPlaying (true);
    host.position.setIsRecording (true);
    proc.processBlock (audio, midi);
    if (! proc.uiRecording.load() || midi.getNumEvents() != 3) return false;

    host.position.setIsPlaying (false);
    host.position.setIsRecording (false);
    midi.clear();
    proc.processBlock (audio, midi);
    if (proc.uiRecording.load() || midi.getNumEvents() != 3) return false;

    proc.setPrinted (true);
    auto setParam = [&] (const char* id, float v) { auto* prm = proc.params.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    setParam ("scMode", 4.f);  // Trigger would normally consume the region's notes
    setParam ("mix", 100.f);
    setParam ("level", 25.f);
    host.position.setIsPlaying (true);
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (2, 72, (juce::uint8) 91), 48);
    midi.addEvent (juce::MidiMessage::noteOff (2, 72), 400);
    proc.processBlock (audio, midi);
    if (midi.getNumEvents() != 2) return false;
    const auto first = *midi.begin();
    const auto note = first.getMessage();
    return first.samplePosition == 48 && note.isNoteOn() && note.getChannel() == 2
        && note.getNoteNumber() == 72 && note.getVelocity() == 91;
}

static bool checkLiveTake()
{
    struct PlayHead : juce::AudioPlayHead
    {
        PositionInfo position;
        juce::Optional<PositionInfo> getPosition() const override { return position; }
    } host;
    Crimson8Processor proc;
    proc.setPlayHead (&host);
    proc.prepareToPlay (48000.0, 480);
    auto pat = proc.getPattern();
    pat.cells[0] = { 0, bit ("maj") };
    proc.setPattern (pat);
    host.position.setBpm (120.0);
    host.position.setPpqPosition (0.0);
    host.position.setPpqPositionOfLastBarStart (0.0);
    juce::AudioBuffer<float> audio (0, 480);
    juce::MidiBuffer midi;
    if (! proc.armTake()) return false;
    proc.restartSequencePreview();
    proc.processBlock (audio, midi);
    if (proc.takeState() != c8::LiveTake::Armed) return false;
    host.position.setIsPlaying (true);  // host never reports isRecording
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOn (1, 30, (juce::uint8) 100), 0);
    proc.processBlock (audio, midi);
    if (proc.takeState() != c8::LiveTake::Recording) return false;
    pat.cells[0] = { 7, bit ("maj") };
    proc.setPattern (pat);
    host.position.setPpqPosition (0.02);
    midi.clear();
    proc.processBlock (audio, midi);
    host.position.setIsPlaying (false);
    midi.clear();
    proc.processBlock (audio, midi);
    const auto file = proc.renderTake();
    if (proc.takeState() != c8::LiveTake::Ready || proc.isPrinted() || file.getNumTracks() != 1) return false;
    int ons = 0, offs = 0;
    bool original = false, edited = false, ended = false;
    for (const auto* e : *file.getTrack (0))
    {
        const auto& m = e->message;
        if (m.isNoteOn())
        {
            if (m.getNoteNumber() == 30) return false;
            ++ons;
            original |= m.getNoteNumber() == 60 && m.getTimeStamp() == 0;
            edited |= m.getNoteNumber() == 67 && m.getTimeStamp() == 19;
        }
        if (m.isNoteOff()) { ++offs; ended |= m.getTimeStamp() == 39; }
    }
    return ons == 6 && offs == 6 && original && edited && ended;
}


// the arpeggiator as a user would set it: the dropdown's "Arp Up", 1/16, through processBlock on the preview clock
static bool checkArp()
{
    Crimson8Processor proc;
    proc.prepareToPlay (48000.0, 512);
    auto set = [&] (const char* id, float v) { auto* prm = proc.params.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    set ("scMode", 5.f);       // Arp Up
    set ("scRate", 7.f);       // 1/16
    set ("scGate", 50.f);
    juce::AudioBuffer<float> audio (0, 512);
    proc.restartSequencePreview();
    std::vector<int> ons; int held = 0, maxHeld = 0;
    for (int b = 0; b < 93; ++b)    // a little under one beat... plus a bit: 4 steps of a 16th at 120 bpm take 0.5 s
    {
        juce::MidiBuffer midi;
        proc.processBlock (audio, midi);
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn())  { ons.push_back (m.getNoteNumber()); ++held; }
            if (m.isNoteOff()) --held;
            maxHeld = std::max (maxHeld, held);
        }
        if (ons.size() >= 4 && b > 46) break;
    }
    // A minor: three notes climbing, then round again; never more than one note at a time
    const bool climbing = ons.size() >= 4 && ons[0] < ons[1] && ons[1] < ons[2] && ons[3] == ons[0];
    if (! climbing || maxHeld != 1) { std::fprintf (stderr, "arp check FAILED: %zu note-ons, %d at once\n", ons.size(), maxHeld); return false; }
    return true;
}
#endif

#if NR_SYNTH
// REDLINE SYNTH: the sound path, from presets and from the sequencer, through processBlock
static float peakOf (const juce::AudioBuffer<float>& b)
{
    float m = 0.f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v)) return 99.f; m = std::max (m, std::abs (v)); }
    return m;
}

static bool checkSynth()
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "synth check FAILED: %s\n", msg.toRawUTF8()); ok = false; };
    const auto& list = c8::syn::presets();

    // 1. every factory sound loads as parameters and plays through processBlock
    for (int i = 0; i < (int) list.size(); ++i)
    {
        Crimson8Processor proc;
        proc.prepareToPlay (48000.0, 512);
        if (! proc.applySynthPreset (i) || proc.currentSynthPreset() != i || proc.synthEdited()) fail (juce::String ("apply ") + list[(size_t) i].name);
        const auto want = c8::syn::presetValues (list[(size_t) i]);
        for (int k = 0; k < c8::syn::NumParams; ++k)
            if (std::abs (proc.params.getRawParameterValue (c8::syn::paramTable()[k].id)->load() - want[(size_t) k]) > 1e-3f * (c8::syn::paramTable()[k].max - c8::syn::paramTable()[k].min))
                fail (juce::String (list[(size_t) i].name) + " parameter " + c8::syn::paramTable()[k].id);
        juce::AudioBuffer<float> audio (2, 512);
        float peak = 0.f; bool midiLeft = false;
        for (int b = 0; b < 40; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) for (int n : { 48, 52, 55, 59 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            proc.processBlock (audio, midi);
            midiLeft |= midi.getNumEvents() > 0;
            peak = std::max (peak, peakOf (audio));
        }
        if (! (peak > 0.05f && peak <= 1.0001f)) fail (juce::String ("level of ") + list[(size_t) i].name + " " + juce::String (peak));
        if (midiLeft) fail ("an instrument must not send MIDI on");
    }

    // 2. the sequencer drives the synth: no MIDI in, sound out
    {
        Crimson8Processor proc;
        proc.prepareToPlay (48000.0, 512);
        proc.applySynthPreset (0);
        proc.restartSequencePreview();
        juce::AudioBuffer<float> audio (2, 512);
        float peak = 0.f;
        for (int b = 0; b < 60; ++b) { juce::MidiBuffer midi; proc.processBlock (audio, midi); peak = std::max (peak, peakOf (audio)); }
        if (! (peak > 0.05f)) fail ("sequence preview makes no sound");
    }

    // 2b. the test keyboard plays the synth while a key is held, and goes quiet after the release
    {
        Crimson8Processor proc;
        proc.prepareToPlay (48000.0, 512);
        proc.applySynthPreset (0);
        juce::AudioBuffer<float> audio (2, 512);
        proc.testKey (60, true);
        float held = 0.f;
        for (int b = 0; b < 20; ++b) { juce::MidiBuffer midi; proc.processBlock (audio, midi); held = std::max (held, peakOf (audio)); }
        if (! (held > 0.05f)) fail ("a test key makes no sound");
        proc.testKey (60, false);
        float tail = 1.f;
        for (int b = 0; b < 400; ++b) { juce::MidiBuffer midi; proc.processBlock (audio, midi); tail = peakOf (audio); }
        if (! (tail < 0.01f)) fail ("a released test key keeps sounding");
    }

    // 3. a sound survives save and load, and demo sequences leave it alone
    {
        Crimson8Processor a;
        a.applySynthPreset (5);
        if (auto* prm = a.params.getParameter ("s_cutoff")) { prm->setValueNotifyingHost (prm->convertTo0to1 (0.33f)); }
        if (! a.synthEdited()) fail ("an edited sound should be flagged");
        a.loadFactoryPreset (0);
        if (std::abs (a.params.getRawParameterValue ("s_cutoff")->load() - 0.33f) > 1e-3f || a.currentSynthPreset() != 5) fail ("a demo sequence changed the sound");
        juce::MemoryBlock state; a.getStateInformation (state);
        Crimson8Processor b;
        b.setStateInformation (state.getData(), (int) state.getSize());
        if (b.currentSynthPreset() != 5 || std::abs (b.params.getRawParameterValue ("s_cutoff")->load() - 0.33f) > 1e-3f) fail ("the sound was not restored");
    }
    return ok;
}
#endif


// The transition popup's curve editor, driven with real mouse events: drag the length dot and the amount dot, press AUTO, switch type
static bool checkGlideDrag (Crimson8Editor& e, Crimson8Processor& proc)
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "glide editor check FAILED: %s\n", msg.toRawUTF8()); ok = false; };
    c8::Pattern p; p.numMeasures = 2;
    p.cells[0] = { 0, bit ("maj") };
    p.cells[4] = { 7, bit ("maj") };
    p.cells[4].trType = c8::TrSlide;                 // C -> G: the nearest G is 5 down, limited to the +-2 range
    proc.setPattern (p);
    e.openTransitionPopupFor (4);
    juce::Component* panel = nullptr;
    for (int i = e.getNumChildComponents() - 1; i >= 0 && panel == nullptr; --i)
        if (auto* box = dynamic_cast<juce::CallOutBox*> (e.getChildComponent (i)))
            if (box->getNumChildComponents() > 0) panel = box->getChildComponent (0);
    if (panel == nullptr) { fail ("the popup did not open"); return false; }

    auto event = [&] (juce::Point<float> at) {
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                 panel, panel, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false);
    };
    auto drag = [&] (juce::Point<float> from, juce::Point<float> to) { panel->mouseDown (event (from)); panel->mouseDrag (event (to)); panel->mouseUp (event (to)); };
    auto cell = [&] { return proc.getPattern().cells[4]; };

    // the curve box is at (10,112) 352x126; time ends 80% across; one 16th is (xb - x0) / 16 wide
    const float x0 = 20.f, xb = 20.f + 0.8f * 332.f, unit = (xb - x0) / 16.f, yc = 112.f + 63.f;
    const float halfHeight = (126.f - 16.f) * 0.5f - 14.f;   // the box minus its padding, halved, minus room for the dots

    if (cell().trLen != 4 || cell().trD != c8::kSlideAuto || cell().trC != -1) fail ("a new slide should start at 1/4, AUTO, default curve");
    drag ({ xb - 4.f * unit, yc }, { xb - 8.f * unit, yc });
    if (cell().trLen != 8) fail ("dragging the left dot left to 8 sixteenths gave " + juce::String (cell().trLen));
    drag ({ xb - 8.f * unit, yc }, { xb - 2.f * unit + 3.f, yc + 25.f });
    if (cell().trLen != 2) fail ("dragging the left dot right to 2 sixteenths gave " + juce::String (cell().trLen));
    drag ({ xb - 2.f * unit, yc }, { xb - 20.f * unit, yc });
    if (cell().trLen != 16) fail ("the length stops at one bar, not " + juce::String (cell().trLen));
    drag ({ xb, yc + halfHeight }, { xb, yc - 0.5f * halfHeight });   // auto sits at -2 st on a +-2 range: pull it to +1
    if (cell().trD != 1) fail ("dragging the right dot up to +1 st gave " + juce::String (cell().trD));
    drag ({ xb, yc - halfHeight * 0.5f }, { xb, yc - 5.f * halfHeight });   // far past the top: stays within the range
    if (cell().trD != 2) fail ("the amount stops at the bend range, not " + juce::String (cell().trD));
    panel->mouseDown (event ({ 333.f, 125.f })); panel->mouseUp (event ({ 333.f, 125.f }));   // AUTO chip
    if (cell().trD != c8::kSlideAuto) fail ("AUTO should go back to the next root");
    panel->mouseDown (event ({ 333.f, 125.f })); panel->mouseUp (event ({ 333.f, 125.f }));
    if (cell().trD != -2) fail ("AUTO off should keep where AUTO was (-2 st), not " + juce::String (cell().trD));
    // choosing another type resets the type's own settings
    auto q = proc.getPattern(); q.cells[4].trC = c8::CurveLate; proc.setPattern (q);
    panel->mouseDown (event ({ 67.f, 89.f })); panel->mouseUp (event ({ 67.f, 89.f }));   // FADE
    if (cell().trType != c8::TrFade || cell().trC != -1 || cell().trD != c8::kSlideAuto) fail ("switching to FADE should reset curve and amount");
    // FADE: its right dot sets the depth in steps of 10 %
    const float yTop = 112.f + 8.f + 14.f, yBot = 112.f + 126.f - 8.f - 14.f;
    drag ({ xb, yTop + (yBot - yTop) * 0.8f }, { xb, yTop + (yBot - yTop) * 0.3f });
    if (c8::trFadeDepth (cell().trA) != 30) fail ("dragging the fade dot to 30 % gave " + juce::String (c8::trFadeDepth (cell().trA)));
    for (int i = e.getNumChildComponents() - 1; i >= 0; --i)
        if (auto* box = dynamic_cast<juce::CallOutBox*> (e.getChildComponent (i))) box->setVisible (false);
    return ok;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
   #if NR_SYNTH
    if (! checkSynth()) return 1;
    std::puts ("synth smoke test passed");
   #else
    if (! checkTransport()) { std::fprintf (stderr, "transport/recording smoke test FAILED\n"); return 1; }
    std::puts ("transport/recording smoke test passed");
    if (! checkLiveTake()) { std::fprintf (stderr, "live MIDI take smoke test FAILED\n"); return 1; }
    std::puts ("live MIDI take smoke test passed");
    if (! checkArp()) return 1;
    std::puts ("arpeggiator smoke test passed");
   #endif
    const juce::String out = argc > 1 ? argv[1] : "/tmp";
    Crimson8Processor proc;

    // demo pattern: splits, stacked chords, keyboard edits, slot octave
    c8::Pattern p;
    p.numMeasures = 6;
    p.division[1] = 2; p.division[3] = 4;
    p.cells[0]  = { 9, bit ("m9") };
    p.cells[4]  = { 5, bit ("maj7") | bit ("add#11") };
    p.cells[6]  = { 5, bit ("6/9") };
    p.cells[8]  = { 0, bit ("maj") | bit ("sus4"), c8::offsetBit (14), c8::offsetBit (7) };
    p.cells[12] = { 7, bit ("7sus4") };
    p.cells[13] = { 7, bit ("7") };
    p.cells[14] = {};
    p.cells[15] = { 11, bit ("m7b5") }; p.cells[15].octShift = -1;
    p.cells[16] = { 2, 0, c8::offsetBit (0) | c8::offsetBit (5) | c8::offsetBit (10) | c8::offsetBit (15) };
    p.cells[20] = { 4, bit ("7alt") };
    proc.setPattern (p);
    if (auto* prm = proc.params.getParameter ("length")) prm->setValueNotifyingHost (prm->convertTo0to1 (6.f));

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* e = dynamic_cast<Crimson8Editor*> (ed.get());
    auto setParam = [&] (const char* id, float v) { if (auto* prm = proc.params.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    setParam ("scMode", 2.f);   // Pump (CC11)
    e->selectCell (8);
    save (*e, out + "/redline_main.png");

    // playing state
    proc.toggleSequencePreview();
    proc.uiInternal.store (true);
    proc.uiPlaying.store (true); proc.uiPpq.store (13.4); proc.uiBpm.store (174.0); proc.uiPlayingCell.store (13);
    e->selectCell (15);
    e->setStackMode (true);
    setParam ("scMode", 1.f); setParam ("scRate", 4.f); setParam ("scGate", 35.f);   // Gate, 1/8, 35%
    save (*e, out + "/redline_playing.png");
    e->setFileMode (true);
    save (*e, out + "/redline_filemode.png");
    e->setFileMode (false);
    setParam ("scMode", 7.f); setParam ("scRate", 7.f); setParam ("scGate", 60.f); setParam ("arpOct", 2.f);   // Arp Up/Down, 1/16, 60 %, 2 octaves
    save (*e, out + "/redline_arp.png");
    setParam ("scMode", 1.f); setParam ("scRate", 4.f); setParam ("scGate", 35.f);
    // MIDI export of the demo pattern (gate mode is active at this point)
    std::printf ("midi export %s\n", proc.exportMidi (juce::File (out + "/redline_export.mid")) ? "ok" : "FAILED");
    setParam ("scMode", 0.f);
    proc.exportMidi (juce::File (out + "/redline_export_plain.mid"));
    {
        // import what was just exported: the chords must come back as the same notes
        const auto before = proc.getPattern();
        const auto settings = proc.currentSettings();
        juce::String msg;
        const bool ok = proc.importMidi (juce::File (out + "/redline_export_plain.mid"), msg);
        const auto after = proc.getPattern();
        int compared = 0, differ = 0;
        for (int c = 0; c < c8::kCells; ++c)
        {
            if (c / 4 >= before.numMeasures || before.cells[c].isRest()) continue;
            const int next = before.cellFor (((c / 4) + ((c % 4) + 1 > 3 ? 1 : 0)) % before.numMeasures, 0);
            if (before.cells[c].trType != 0 || before.cells[next].trType != 0) continue;   // transitions add or move notes near the change
            ++compared;
            if (before.cells[c].notes (settings) != after.cells[c].notes (settings)) { ++differ; std::printf ("  import: slot %d differs\n", c); }
        }
        std::printf ("midi import %s  (%s)  slots compared %d  differing %d\n", ok ? "ok" : "FAILED", msg.toRawUTF8(), compared, differ);
        if (! ok || compared == 0 || differ != 0) return 1;
        proc.setPattern (before);
    }
    juce::File seqFile (out + "/redline.nrseq");
    const bool saved = proc.saveSequence (seqFile);
    auto pat = proc.getPattern(); pat.cells[0] = {}; proc.setPattern (pat);          // change something...
    const bool loaded = proc.loadSequence (seqFile);                                  // ...and load it back
    std::printf ("save %d  load %d  restored %d\n", (int) saved, (int) loaded, (int) (proc.getPattern().cells[0].root == 9));
    // factory preset: Test Sequence
    std::printf ("programs %d: %s\n", proc.getNumPrograms(), proc.getProgramName (2).toRawUTF8());
    proc.setCurrentProgram (1);
    {
        auto pt = proc.getPattern();
        std::printf ("test sequence: len %d  roots %d %d %d %d  rest1 %d\n", pt.numMeasures, pt.cells[0].root, pt.cells[4].root, pt.cells[8].root, pt.cells[12].root, (int) pt.cells[1].isRest());
        e->selectCell (8);
        save (*e, out + "/redline_testseq.png");
    }
    {
        auto pt = proc.getPattern(); pt.cells[4].vel = 64; pt.cells[4].inversion = 1; proc.setPattern (pt);
        e->selectCell (4);
        e->setSlotScope (true);
        save (*e, out + "/redline_slotscope.png");
        e->setSlotScope (false);
    }
    proc.uiInternal.store (false);
    proc.uiRecording.store (true);
    save (*e, out + "/redline_recording.png");
    proc.uiRecording.store (false);
    proc.setPrinted (true);
    save (*e, out + "/redline_printed.png");
    proc.setPrinted (false);
    // transitions
    {
        proc.setCurrentProgram (2);   // Demo 2: split bars
        auto pt = proc.getPattern();
        pt.cells[4].trType = c8::TrGlitch; pt.cells[8].trType = c8::TrSlide; pt.cells[12].trType = c8::TrFade; pt.cells[0].trType = c8::TrTapeStop;
        pt.cells[2].trType = c8::TrStrum;
        proc.setPattern (pt);
        e->selectCell (8);
        save (*e, out + "/redline_transitions.png");
        e->openTransitionPopupFor (8);
        save (*e, out + "/redline_transition_popup.png");
        auto closeBoxes = [&] {
            for (int i = e->getNumChildComponents() - 1; i >= 0; --i)
                if (auto* b = dynamic_cast<juce::CallOutBox*> (e->getChildComponent (i))) b->setVisible (false);
        };
        closeBoxes();
        // the other curve types, and a glide set by hand
        {
            auto q = proc.getPattern();
            q.cells[8].trD = 7; q.cells[8].trA = 1; q.cells[8].trC = c8::CurveSharp; q.cells[8].trLen = 8;   // +7 st on a +-12 range, sharp, half a bar
            proc.setPattern (q);
            e->openTransitionPopupFor (8);
            save (*e, out + "/redline_transition_popup_manual.png");
            closeBoxes();
            e->openTransitionPopupFor (12);   // FADE
            save (*e, out + "/redline_transition_popup_fade.png");
            closeBoxes();
            e->openTransitionPopupFor (0);    // TAPE STOP
            save (*e, out + "/redline_transition_popup_tape.png");
            closeBoxes();
            q.cells[4].trType = c8::TrGlitch; proc.setPattern (q);
            e->openTransitionPopupFor (4);
            save (*e, out + "/redline_transition_popup_glitch.png");
            closeBoxes();
        }
        e->openDropInfo();
        save (*e, out + "/redline_dropinfo.png");
        closeBoxes();
    }
   #if NR_SYNTH
    {
        proc.applySynthPreset (0);
        e->selectCell (0);
        e->showSynthPage (true);
        save (*e, out + "/redline_synth.png");
        proc.applySynthPreset (33);   // GLITTER PLUCK (Outrun), one of the longest names
        if (auto* prm = proc.params.getParameter ("s_res")) prm->setValueNotifyingHost (prm->convertTo0to1 (0.6f));
        save (*e, out + "/redline_synth_edited.png");
        e->showSynthPage (false);
    }
    {
        // the SYNTH page's keyboard is for trying the sound: a click must not change the chord; EDIT NOTES makes it edit again
        auto cellOf = [&] { const auto c = proc.getPattern().cells[0]; return std::array<uint64_t, 4> { (uint64_t) c.root + 1, c.mask, c.addMask, c.remMask }; };
        auto click = [&] (juce::Point<float> at)
        {
            auto ev = [&] { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                      e, e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
            e->mouseDown (ev()); e->mouseUp (ev());
        };
        proc.applySynthPreset (0);
        e->selectCell (0);
        auto before = proc.getPattern();
        e->showSynthPage (true);
        const auto c0 = cellOf();
        click ({ 430.f, 640.f });
        if (cellOf() != c0) { std::fputs ("keyboard test FAILED: a key click on the SYNTH page changed the chord\n", stderr); return 1; }
        click ({ 1208.f, 547.f });   // EDIT NOTES
        click ({ 430.f, 640.f });
        if (cellOf() == c0) { std::fputs ("keyboard test FAILED: EDIT NOTES did not make the keys edit the chord\n", stderr); return 1; }
        proc.setPattern (before);
        e->showSynthPage (false);
        std::puts ("test keyboard test passed");
    }
    {
        // screenshots for the standalone app guide: file buttons (IMPORT .MID), a plain Am - F - C - G to build, the test keyboard held
        const auto savedPattern = proc.getPattern();
        auto param = [&] (const char* id, float v) { if (auto* prm = proc.params.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
        const auto savedSc = (float) proc.params.getRawParameterValue ("scMode")->load();
        param ("scMode", 0.f);
        e->setFileMode (true);
        proc.stopSequencePreview();
        const auto savedName = proc.presetName;
        proc.presetName = "INIT";
        proc.uiPlaying.store (false); proc.uiInternal.store (false); proc.uiBpm.store (120.0); proc.uiPpq.store (0.0); proc.uiPlayingCell.store (-1);

        proc.setPattern (c8::Pattern {});
        param ("length", 4.f);
        proc.applySynthPreset (0);
        e->selectCell (0);
        e->showSynthPage (true);
        save (*e, out + "/app_synth.png");

        // hold a key (mouse down, no mouse up yet)
        const juce::Point<float> keyAt { 430.f, 640.f };
        auto ev = [&] (juce::Point<float> at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                                       e, e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        e->mouseDown (ev (keyAt));
        save (*e, out + "/app_synth_keyheld.png");
        e->mouseUp (ev (keyAt));

        proc.applySynthPreset (33);
        if (auto* prm = proc.params.getParameter ("s_cutoff")) prm->setValueNotifyingHost (prm->convertTo0to1 (0.38f));
        save (*e, out + "/app_synth_edited.png");
        proc.applySynthPreset (0);

        e->showSynthPage (false);
        save (*e, out + "/app_seq_empty.png");

        c8::Pattern p;
        p.numMeasures = 4;
        p.cells[0]  = { 9, bit ("min") };
        p.cells[4]  = { 5, bit ("maj") };
        p.cells[8]  = { 0, bit ("maj") };
        p.cells[12] = { 7, bit ("maj") };
        proc.setPattern (p);
        e->selectCell (4);
        save (*e, out + "/app_seq_prog.png");

        param ("scMode", 7.f); param ("scRate", 7.f); param ("scGate", 60.f); param ("arpOct", 2.f);
        save (*e, out + "/app_arp.png");
        param ("scMode", 0.f);

        proc.toggleSequencePreview();
        proc.uiInternal.store (true);
        proc.uiPlaying.store (true); proc.uiPpq.store (5.5); proc.uiBpm.store (120.0); proc.uiPlayingCell.store (4);
        save (*e, out + "/app_playing.png");
        proc.stopSequencePreview();
        proc.uiInternal.store (false); proc.uiPlaying.store (false);

        proc.presetName = savedName;
        e->setFileMode (false);
        param ("scMode", savedSc);
        proc.setPattern (savedPattern);
    }
   #endif
    {
        auto before = proc.getPattern();
        const bool ok = checkGlideDrag (*e, proc);
        proc.setPattern (before);
        if (! ok) return 1;
        std::puts ("glide editor drag test passed");
    }
    return 0;
}
