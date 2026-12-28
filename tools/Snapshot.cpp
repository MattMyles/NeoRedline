// Renders the NEO // REDLINE editor to PNG files for visual checks (no host needed).
#include <juce_audio_utils/juce_audio_utils.h>
#include <set>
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
    p.cells[4].setOnlyTr (c8::TrSlide);                 // C -> G: the nearest G is 5 down, limited to the +-2 range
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

    if (cell().tr[c8::TrSlide].len != 4 || cell().tr[c8::TrSlide].d != c8::kSlideAuto || cell().tr[c8::TrSlide].c != -1) fail ("a new slide should start at 1/4, AUTO, default curve");
    drag ({ xb - 4.f * unit, yc }, { xb - 8.f * unit, yc });
    if (cell().tr[c8::TrSlide].len != 8) fail ("dragging the left dot left to 8 sixteenths gave " + juce::String (cell().tr[c8::TrSlide].len));
    drag ({ xb - 8.f * unit, yc }, { xb - 2.f * unit + 3.f, yc + 25.f });
    if (cell().tr[c8::TrSlide].len != 2) fail ("dragging the left dot right to 2 sixteenths gave " + juce::String (cell().tr[c8::TrSlide].len));
    drag ({ xb - 2.f * unit, yc }, { xb - 20.f * unit, yc });
    if (cell().tr[c8::TrSlide].len != 16) fail ("the length stops at one bar, not " + juce::String (cell().tr[c8::TrSlide].len));
    drag ({ xb, yc + halfHeight }, { xb, yc - 0.5f * halfHeight });   // auto sits at -2 st on a +-2 range: pull it to +1
    if (cell().tr[c8::TrSlide].d != 1) fail ("dragging the right dot up to +1 st gave " + juce::String (cell().tr[c8::TrSlide].d));
    drag ({ xb, yc - halfHeight * 0.5f }, { xb, yc - 5.f * halfHeight });   // far past the top: stays within the range
    if (cell().tr[c8::TrSlide].d != 2) fail ("the amount stops at the bend range, not " + juce::String (cell().tr[c8::TrSlide].d));
    panel->mouseDown (event ({ 333.f, 125.f })); panel->mouseUp (event ({ 333.f, 125.f }));   // AUTO chip
    if (cell().tr[c8::TrSlide].d != c8::kSlideAuto) fail ("AUTO should go back to the next root");
    panel->mouseDown (event ({ 333.f, 125.f })); panel->mouseUp (event ({ 333.f, 125.f }));
    if (cell().tr[c8::TrSlide].d != -2) fail ("AUTO off should keep where AUTO was (-2 st), not " + juce::String (cell().tr[c8::TrSlide].d));
    // choosing another effect stacks it onto the slide: the slide keeps everything, the new one starts from its defaults
    auto q = proc.getPattern(); q.cells[4].tr[c8::TrSlide].c = c8::CurveLate; proc.setPattern (q);
    panel->mouseDown (event ({ 67.f, 89.f })); panel->mouseUp (event ({ 67.f, 89.f }));   // FADE
    if (! cell().hasTr (c8::TrFade) || ! cell().hasTr (c8::TrSlide) || cell().numTr() != 2) fail ("choosing FADE should stack it onto the slide");
    if (cell().tr[c8::TrSlide].c != c8::CurveLate || cell().tr[c8::TrSlide].d != -2 || cell().tr[c8::TrSlide].len != 16) fail ("the slide should keep its own settings when FADE is added");
    if (cell().tr[c8::TrFade].c != -1 || cell().tr[c8::TrFade].a != -1 || cell().tr[c8::TrFade].len != 4) fail ("a newly added FADE should start from its defaults");
    // FADE: its right dot sets the depth in steps of 10 %
    const float yTop = 112.f + 8.f + 14.f, yBot = 112.f + 126.f - 8.f - 14.f;
    drag ({ xb - 0.f, yTop + (yBot - yTop) * 0.8f }, { xb, yTop + (yBot - yTop) * 0.3f });
    if (c8::trFadeDepth (cell().tr[c8::TrFade].a) != 30) fail ("dragging the fade dot to 30 % gave " + juce::String (c8::trFadeDepth (cell().tr[c8::TrFade].a)));
    if (cell().tr[c8::TrSlide].d != -2) fail ("editing the fade must not change the slide");
    // the x on a chip takes just that effect off
    panel->mouseDown (event ({ 114.f, 82.f })); panel->mouseUp (event ({ 114.f, 82.f }));   // x on FADE
    if (cell().hasTr (c8::TrFade) || ! cell().hasTr (c8::TrSlide)) fail ("the x on FADE should take off FADE only");
    if (cell().tr[c8::TrSlide].c != c8::CurveLate || cell().tr[c8::TrSlide].d != -2) fail ("taking FADE off must leave the slide's settings alone");
    if (cell().tr[c8::TrFade].a != -1) fail ("a removed effect should forget its settings");
    // three at once, then CUT takes them all off
    panel->mouseDown (event ({ 185.f, 55.f })); panel->mouseUp (event ({ 185.f, 55.f }));   // GLITCH
    panel->mouseDown (event ({ 303.f, 89.f })); panel->mouseUp (event ({ 303.f, 89.f }));   // TAPE STOP
    if (cell().numTr() != 3) fail ("glitch, slide and tape stop should be on together");
    panel->mouseDown (event ({ 350.f, 48.f })); panel->mouseUp (event ({ 350.f, 48.f }));   // x on SLIDE
    if (cell().hasTr (c8::TrSlide) || cell().numTr() != 2) fail ("the x on SLIDE should leave glitch and tape stop");
    panel->mouseDown (event ({ 67.f, 55.f })); panel->mouseUp (event ({ 67.f, 55.f }));     // CUT
    if (cell().hasAnyTr()) fail ("CUT should take every effect off");
    // GLITCH has a GATE row (how much of each step sounds): the third row, + and - at the ends
    panel->mouseDown (event ({ 185.f, 55.f })); panel->mouseUp (event ({ 185.f, 55.f }));   // GLITCH
    if (c8::trGlitchGatePct (cell().tr[c8::TrGlitch].b) != 50) fail ("a new glitch should start with a 50 % gate");
    panel->mouseDown (event ({ 347.f, 329.f })); panel->mouseUp (event ({ 347.f, 329.f }));  // GATE +
    if (c8::trGlitchGatePct (cell().tr[c8::TrGlitch].b) != 60) fail ("GATE + should give 60 %, got " + juce::String (c8::trGlitchGatePct (cell().tr[c8::TrGlitch].b)));
    panel->mouseDown (event ({ 167.f, 329.f })); panel->mouseUp (event ({ 167.f, 329.f }));  // GATE -
    panel->mouseDown (event ({ 167.f, 329.f })); panel->mouseUp (event ({ 167.f, 329.f }));
    if (c8::trGlitchGatePct (cell().tr[c8::TrGlitch].b) != 40) fail ("GATE - twice should give 40 %");
    for (int i = e.getNumChildComponents() - 1; i >= 0; --i)
        if (auto* box = dynamic_cast<juce::CallOutBox*> (e.getChildComponent (i))) box->setVisible (false);
    return ok;
}

// Layers: state, file round trips, the MIDI render, and the 1 2 3 4 / lamp / CLEAR LAYER controls driven with real mouse events
static bool checkLayers (Crimson8Editor& e, Crimson8Processor& proc, const juce::String& out)
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "layers check FAILED: %s\n", msg.toRawUTF8()); ok = false; };
    auto setParam = [&] (const char* id, float v) { if (auto* prm = proc.params.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    auto sameCells = [] (const c8::Pattern& a, const c8::Pattern& b)
    {
        for (int i = 0; i < c8::kCells; ++i)
            if (a.cells[i].root != b.cells[i].root || a.cells[i].mask != b.cells[i].mask || a.cells[i].addMask != b.cells[i].addMask) return false;
        for (int m = 0; m < c8::kMaxMeasures; ++m) if (a.division[m] != b.division[m]) return false;
        return true;
    };
    auto notesOf = [] (const juce::MidiFile& f)
    {
        std::set<int> n;
        for (int t = 0; t < f.getNumTracks(); ++t)
            for (auto* ev : *f.getTrack (t)) if (ev->message.isNoteOn()) n.insert (ev->message.getNoteNumber());
        return n;
    };

    const auto savedLayers0 = proc.getPattern (0);
    const auto savedActive = proc.activeLayer.load();
    const auto savedPreset = proc.presetName;
    const bool savedOn[c8::kLayers] = { proc.isLayerOn (0), proc.isLayerOn (1), proc.isLayerOn (2), proc.isLayerOn (3) };

    // a known starting point: layer 1 = Am F C G (4 bars), layer 2 = a bass-note line, layer 3 = something else and switched off
    setParam ("scMode", 0.f); setParam ("length", 4.f);
    c8::Pattern l1; l1.numMeasures = 4;
    l1.cells[0] = { 9, bit ("min") }; l1.cells[4] = { 5, bit ("maj") }; l1.cells[8] = { 0, bit ("maj") }; l1.cells[12] = { 7, bit ("maj") };
    c8::Pattern l2; l2.numMeasures = 4; l2.division[0] = 2; l2.division[2] = 4;
    l2.cells[0] = { 9, bit ("m7") }; l2.cells[2] = { 4, bit ("m7") }; l2.cells[8] = { 0, bit ("maj7") }; l2.cells[10] = { 7, bit ("7") }; l2.cells[11] = { 2, bit ("m7") };
    c8::Pattern l3; l3.numMeasures = 4;
    l3.cells[4] = { 1, bit ("maj") }; l3.cells[12] = { 6, bit ("min") };
    for (auto& d : proc.layerData) d.write (c8::Pattern {});
    proc.setPattern (0, l1); proc.setPattern (1, l2); proc.setPattern (2, l3);
    for (int l = 0; l < c8::kLayers; ++l) proc.setLayerOn (l, l != 2);
    proc.activeLayer.store (0);

    // the editor reads the active layer
    if (! sameCells (proc.getPattern(), l1)) fail ("getPattern should be layer 1");
    proc.activeLayer.store (1);
    if (! sameCells (proc.getPattern(), l2)) fail ("getPattern should be layer 2 once it is active");
    proc.activeLayer.store (0);

    // state round trip, and a state without layers clears them
    {
        juce::MemoryBlock state; proc.getStateInformation (state);
        Crimson8Processor b;
        b.setStateInformation (state.getData(), (int) state.getSize());
        for (int l = 0; l < c8::kLayers; ++l)
            if (! sameCells (b.getPattern (l), proc.getPattern (l))) fail ("layer " + juce::String (l + 1) + " did not survive the state round trip");
        if (! b.isLayerOn (0) || ! b.isLayerOn (1) || b.isLayerOn (2) || ! b.isLayerOn (3)) fail ("layer on/off flags did not survive the state round trip");

        Crimson8Processor plain;   // a project saved before layers existed: only the first layer
        plain.setPattern (0, l1);
        juce::MemoryBlock old; plain.getStateInformation (old);
        auto xml = juce::AudioProcessor::getXmlFromBinary (old.getData(), (int) old.getSize());
        const bool hasExtra = xml != nullptr && (xml->getChildByName ("SEQ2") != nullptr || xml->getChildByName ("SEQ3") != nullptr || xml->getChildByName ("SEQ4") != nullptr);
        if (hasExtra) fail ("empty layers should not be written to the state");
        b.setStateInformation (old.getData(), (int) old.getSize());
        if (! sameCells (b.getPattern (0), l1) || ! b.getPattern (1).isBlank() || ! b.getPattern (2).isBlank() || ! b.isLayerOn (2))
            fail ("a project with only the first layer should load with empty layers 2 to 4, all on");
    }

    // .nrseq files carry the layers, and loading one starts on layer 1
    {
        const juce::File f (out + "/redline_layers.nrseq");
        if (! proc.saveSequence (f)) fail ("could not save a layered sequence");
        Crimson8Processor b;
        b.activeLayer.store (2);
        if (! b.loadSequence (f)) fail ("could not load a layered sequence");
        if (b.activeLayer.load() != 0) fail ("loading a sequence should go back to layer 1");
        for (int l = 0; l < c8::kLayers; ++l)
            if (! sameCells (b.getPattern (l), proc.getPattern (l))) fail ("layer " + juce::String (l + 1) + " did not survive a .nrseq round trip");
        proc.presetName = savedPreset;
        b.loadFactoryPreset (0);
        if (! b.getPattern (1).isBlank() || ! b.getPattern (2).isBlank() || ! b.isLayerOn (2) || b.activeLayer.load() != 0) fail ("a demo should replace every layer and turn them all on");
    }

    // MIDI render: every layer that is on, none that is off
    {
        const auto on = notesOf (proc.renderMidi());
        std::set<int> only1, only2, only3;
        {
            auto count = [&] (const c8::Pattern& p) { std::set<int> n; const auto s = proc.currentSettings(); for (int i = 0; i < c8::kCells; ++i) if (! p.cells[i].isRest()) for (int x : p.cells[i].notes (s)) n.insert (x); return n; };
            only1 = count (l1); only2 = count (l2); only3 = count (l3);
        }
        std::set<int> expected = only1; expected.insert (only2.begin(), only2.end());
        if (on != expected) fail ("the MIDI render should hold the notes of layers 1 and 2 only");
        bool hasLayer3Only = false;
        for (int n : only3) if (! expected.count (n)) hasLayer3Only = true;
        if (! hasLayer3Only) fail ("test setup: layer 3 should have a note of its own");
        proc.setLayerOn (2, true);
        std::set<int> all = expected; all.insert (only3.begin(), only3.end());
        if (notesOf (proc.renderMidi()) != all) fail ("with layer 3 on, its notes should be in the MIDI render");
        proc.setLayerOn (2, false);
        proc.setLayerOn (0, false);
        if (notesOf (proc.renderMidi()) != only2) fail ("with layer 1 off, only layer 2 should be in the MIDI render");
        proc.setLayerOn (0, true);
    }

    // clearing one layer leaves the others alone
    {
        proc.clearLayer (1);
        if (! proc.getPattern (1).isBlank() || ! sameCells (proc.getPattern (0), l1) || ! sameCells (proc.getPattern (2), l3)) fail ("clearLayer touched the wrong layer");
        proc.setPattern (1, l2);
    }

   #if NR_SYNTH
    // the MP3: layers on make a different, longer-or-equal file than layer 1 alone, and the file is a valid run of frames
    {
        juce::String msg;
        const juce::File a (out + "/redline_layers_a.mp3"), b (out + "/redline_layers_b.mp3");
        proc.applySynthPreset (0);
        proc.uiBpm.store (120.0);
        const bool exportedBoth = proc.exportMp3 (a, 1, msg);
        proc.setLayerOn (1, false);
        const bool exportedOne = proc.exportMp3 (b, 1, msg);
        proc.setLayerOn (1, true);
        if (! exportedBoth || ! exportedOne || a.getSize() < 100000 || b.getSize() < 100000) fail ("the MP3 export should write files of a few hundred kB for four bars: " + msg);
        juce::MemoryBlock ma, mb; a.loadFileAsData (ma); b.loadFileAsData (mb);
        if (ma.getSize() < 4 || (juce::uint8) ma[0] != 0xFF || ((juce::uint8) ma[1] & 0xE0) != 0xE0) fail ("the MP3 should start with a frame header");
        if (ma.getSize() == mb.getSize() && std::memcmp (ma.getData(), mb.getData(), ma.getSize()) == 0) fail ("turning a layer off should change the MP3");
        proc.setLayerOn (0, false); proc.setLayerOn (1, false); proc.setLayerOn (3, false);
        {
            // the end of the file: exactly the bars (the default), or ringing out; the choice is kept with the state
            proc.setPreviewBpm (120.0);
            const int bars = proc.getLength();
            proc.mp3RingOut.store (false);
            const auto cutEnd = proc.renderAudio (2, 44100);
            const double wantSamples = bars * 4 * 2 * (60.0 / proc.exportBpm()) * 44100.0;   // 4/4: bars x 4 beats x 2 passes
            if (std::abs ((double) cutEnd.left.size() - wantSamples) > 2.0) fail ("an MP3 export that ends at the last bar must be exactly the bars long (" + juce::String ((int) cutEnd.left.size()) + " vs " + juce::String (wantSamples, 0) + ")");
            proc.mp3RingOut.store (true);
            const auto ringEnd = proc.renderAudio (2, 44100);
            if (ringEnd.left.size() <= cutEnd.left.size()) fail ("an MP3 export that rings out must be longer than the bars");
            juce::MemoryBlock rs; proc.getStateInformation (rs);
            { Crimson8Processor b; b.setStateInformation (rs.getData(), (int) rs.getSize()); if (! b.mp3RingOut.load()) fail ("the MP3 end choice did not survive the state round trip"); }
            proc.mp3RingOut.store (false);
        }
        const bool nothing = proc.exportMp3 (out + "/redline_nothing.mp3", 1, msg);
        proc.setLayerOn (0, true); proc.setLayerOn (1, true); proc.setLayerOn (3, true);
        if (nothing || ! msg.startsWith ("NOTHING TO EXPORT")) fail ("exporting with every layer off should say so");
    }
   #endif

   #if NR_SYNTH
    // through processBlock: a tape stop on the second layer is heard (it used to be dropped because the first layer has chords),
    // and the first layer's own audio doesn't care whether the second layer has one
    {
        auto renderPreview = [&] (bool tapeStopOnLayer2, bool layer2On)
        {
            Crimson8Processor p;
            p.prepareToPlay (48000.0, 512);
            p.applySynthPreset (0);
            if (auto* prm = p.params.getParameter ("length")) prm->setValueNotifyingHost (prm->convertTo0to1 (2.f));
            c8::Pattern a; a.numMeasures = 2; a.cells[0] = { 0, bit ("maj") }; a.cells[4] = { 0, bit ("maj") };
            c8::Pattern b; b.numMeasures = 2; b.cells[0] = { 7, bit ("maj") }; b.cells[4] = { 9, bit ("min") };
            if (tapeStopOnLayer2) { b.cells[4].setOnlyTr (c8::TrTapeStop); b.cells[4].tr[c8::TrTapeStop].len = 16; }
            p.setPattern (0, a); p.setPattern (1, b);
            p.setLayerOn (1, layer2On);
            p.restartSequencePreview();
            juce::AudioBuffer<float> audio (2, 512);
            std::vector<float> out;
            for (int blk = 0; blk < 150; ++blk)
            {
                juce::MidiBuffer midi;
                p.processBlock (audio, midi);
                for (int i = 0; i < 512; ++i) out.push_back (audio.getSample (0, i));
            }
            return out;
        };

        // every kind of transition on the second layer changes what comes out of processBlock (a different test per kind)
        auto renderWith = [&] (int type, bool onLayer2, bool sameChords)
        {
            Crimson8Processor p;
            p.prepareToPlay (48000.0, 512);
            p.applySynthPreset (0);
            if (auto* prm = p.params.getParameter ("length")) prm->setValueNotifyingHost (prm->convertTo0to1 (2.f));
            c8::Pattern a; a.numMeasures = 2; a.cells[0] = { 0, bit ("maj") }; a.cells[4] = { 5, bit ("maj") };
            c8::Pattern b; b.numMeasures = 2;
            if (sameChords) b = a; else { b.cells[0] = { 7, bit ("maj") }; b.cells[4] = { 9, bit ("min") }; }
            if (type > 0) { auto& target = onLayer2 ? b : a; target.cells[4].setOnlyTr (type); target.cells[4].tr[type].len = 16; }
            p.setPattern (0, a); p.setPattern (1, b);
            p.restartSequencePreview();
            juce::AudioBuffer<float> audio (2, 512);
            std::vector<float> out;
            for (int blk = 0; blk < 330; ++blk)
            {
                juce::MidiBuffer midi;
                p.processBlock (audio, midi);
                for (int i = 0; i < 512; ++i) out.push_back (audio.getSample (0, i));
            }
            return out;
        };
        for (bool same : { false, true })
        {
            const auto base = renderWith (0, true, same);
            for (int type = 1; type < c8::TrNumTypes; ++type)
                if (renderWith (type, true, same) == base)
                    fail (juce::String (c8::trName (type)) + " on the second layer is not heard through processBlock" + (same ? " (both layers play the same chord)" : ""));
        }
        const auto plain = renderPreview (false, true), stopped = renderPreview (true, true), without = renderPreview (false, false);
        if (plain == stopped) fail ("a tape stop on the second layer should be heard through processBlock");
        if (plain == without) fail ("the second layer should add to the sound through processBlock");
        // the opening beat, before the tape stop has moved far, still starts with the same note-ons: both sound from the first block
        float early = 0.f; for (size_t i = 0; i < 4000; ++i) early = std::max (early, std::abs (stopped[i]));
        if (! (early > 0.05f)) fail ("the layered preview makes no sound at the start");
    }
   #endif

    // the controls, with real mouse events: layer boxes at x = 201 + 46 n; lamps at x = 223 + 46 n; CLEAR LAYER at x = 418
    {
        auto ev = [&] (juce::Point<float> at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                                       &e, &e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        auto click = [&] (juce::Point<float> at) { e.mouseDown (ev (at)); e.mouseUp (ev (at)); };
        const float y = 684.f;
        auto box = [&] (int i) { return juce::Point<float> { 201.f + 46.f * (float) i, y }; };
        auto lamp = [&] (int i) { return juce::Point<float> { 223.f + 46.f * (float) i, y }; };
        const juce::Point<float> clear { 418.f, y };

        e.selectLayer (0);
        click (box (2));
        if (proc.activeLayer.load() != 2) fail ("clicking 3 should select layer 3");
        click (box (1));
        if (proc.activeLayer.load() != 1 || ! sameCells (proc.getPattern(), l2)) fail ("clicking 2 should show layer 2's chords");
        const bool before = proc.isLayerOn (1);
        click (lamp (1));
        if (proc.isLayerOn (1) == before) fail ("clicking the lamp should switch the layer");
        click (lamp (1));
        if (proc.isLayerOn (1) != before) fail ("clicking the lamp again should switch it back");
        if (proc.activeLayer.load() != 1) fail ("a lamp click should not change the layer being edited");

        // CLEAR LAYER asks twice, and only clears the layer being edited
        click (clear);
        if (proc.getPattern (1).isBlank()) fail ("the first CLEAR LAYER click must not clear anything");
        click (clear);
        if (! proc.getPattern (1).isBlank()) fail ("the second CLEAR LAYER click should clear layer 2");
        if (! sameCells (proc.getPattern (0), l1) || ! sameCells (proc.getPattern (2), l3)) fail ("CLEAR LAYER touched another layer");
        proc.setPattern (0, l1);
        click (box (0));
        click (clear);    // arms
        click (box (1));  // another layer: the arming is dropped
        click (box (0));
        click (clear);    // arms again, nothing is cleared
        if (! sameCells (proc.getPattern (0), l1)) fail ("CLEAR LAYER needs two clicks in a row on the same layer");
        proc.setPattern (1, l2);
    }

    // LINK SETTINGS: linked, every layer plays with layer 1's settings; unlinked, each has its own (starting as copies)
    {
        auto setInt = [&] (const juce::String& id, float v) { if (auto* prm = proc.params.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
        if (! proc.isSettingsLinked()) fail ("settings should start linked");
        setParam ("octave", 4.f);
        if (proc.currentSettings (1).octave != 4 || proc.currentSettings (3).octave != 4) fail ("linked layers should all use layer 1's octave");
        proc.setSettingsLinked (false);
        if (proc.currentSettings (1).octave != 4 || proc.currentSettings (1).velocity != proc.currentSettings (0).velocity) fail ("unlinking should copy layer 1's settings, so nothing jumps");
        setInt ("octave2", 2.f); setInt ("voicing2", 1.f); setInt ("velocity2", 70.f);
        if (proc.currentSettings (0).octave != 4 || proc.currentSettings (1).octave != 2 || proc.currentSettings (1).voicing != 1 || proc.currentSettings (1).velocity != 70)
            fail ("an unlinked layer should keep its own octave, voicing and velocity");
        if (proc.currentSettings (1).channel != proc.currentSettings (0).channel) fail ("the channel stays shared");

        // the same chord on layers 1 and 2: the MIDI holds both octaves
        c8::Pattern same; same.numMeasures = 1; same.cells[0] = { 0, bit ("maj") };
        proc.setPattern (0, same); proc.setPattern (1, same);
        proc.setLayerOn (0, true); proc.setLayerOn (1, true);
        setParam ("length", 1.f);
        const auto notes = notesOf (proc.renderMidi());
        const bool hasBoth = notes.count (72) && notes.count (48) && ! notes.count (60);   // layer 1: C4 (octave 4), layer 2: C2 (octave 2, Spread moves notes around, but the root stays)
        if (! hasBoth) fail ("the MIDI should hold each layer at its own octave");

        juce::MemoryBlock state; proc.getStateInformation (state);
        Crimson8Processor b;
        b.setStateInformation (state.getData(), (int) state.getSize());
        if (b.isSettingsLinked() || b.currentSettings (1).octave != 2 || b.currentSettings (0).octave != 4) fail ("per-layer settings did not survive the state round trip");

        // the editor's OCTAVE + (x 1141, y 377) edits the layer being edited
        auto ev = [&] (juce::Point<float> at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                                       &e, &e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        auto click = [&] (juce::Point<float> at) { e.mouseDown (ev (at)); e.mouseUp (ev (at)); };
        e.selectLayer (1);
        click ({ 1141.f, 377.f });
        if (proc.currentSettings (1).octave != 3 || proc.currentSettings (0).octave != 4) fail ("OCTAVE + on layer 2 should change only layer 2's octave");
        e.selectLayer (0);
        click ({ 1141.f, 377.f });
        if (proc.currentSettings (0).octave != 5 || proc.currentSettings (1).octave != 3) fail ("OCTAVE + on layer 1 should change only layer 1's octave");

        // the LINK SETTINGS button (x 519) links them again: layer 1's values rule
        click ({ 519.f, 684.f });
        if (! proc.isSettingsLinked() || proc.currentSettings (1).octave != 5) fail ("clicking LINK SETTINGS should link the layers to layer 1's settings");
        click ({ 519.f, 684.f });
        if (proc.isSettingsLinked() || proc.currentSettings (1).octave != 5) fail ("clicking LINK SETTINGS again should unlink, starting from layer 1's values");
        proc.setSettingsLinked (true);
        setParam ("octave", 3.f); setParam ("length", 4.f);
        proc.setPattern (1, l2);
        proc.setPattern (0, l1);
    }

    // LINK CHORDS: every layer holds the same chords and edits go to all of them
    {
        auto ev = [&] (juce::Point<float> at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                                       &e, &e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        auto click = [&] (juce::Point<float> at) { e.mouseDown (ev (at)); e.mouseUp (ev (at)); };
        const juce::Point<float> linkChords { 624.f, 684.f };
        if (proc.isChordsLinked()) fail ("chords should start unlinked");

        // layers 2 and 3 hold other chords, so the first click only asks
        click (linkChords);
        if (proc.isChordsLinked() || ! sameCells (proc.getPattern (1), l2)) fail ("the first LINK CHORDS click must not replace anything");
        click (linkChords);
        if (! proc.isChordsLinked()) fail ("the second LINK CHORDS click should link the chords");
        for (int l = 1; l < c8::kLayers; ++l) if (! sameCells (proc.getPattern (l), l1)) fail ("linking should copy layer 1's chords onto layer " + juce::String (l + 1));

        // an edit on any layer reaches all of them
        e.selectLayer (2);
        auto edited = proc.getPattern();
        edited.cells[3] = { 2, bit ("m7") };
        proc.setPattern (edited);
        for (int l = 0; l < c8::kLayers; ++l) if (proc.getPattern (l).cells[3].root != 2) fail ("an edit on layer 3 should reach layer " + juce::String (l + 1));
        proc.clearLayer (3);
        for (int l = 0; l < c8::kLayers; ++l) if (! proc.getPattern (l).isBlank()) fail ("CLEAR LAYER with chords linked should clear every layer");

        // linked state survives a save and load; unlinking keeps the copies, then edits are separate again
        proc.setPattern (0, l1);
        juce::MemoryBlock state; proc.getStateInformation (state);
        Crimson8Processor b;
        b.setStateInformation (state.getData(), (int) state.getSize());
        if (! b.isChordsLinked() || ! sameCells (b.getPattern (2), l1)) fail ("linked chords did not survive the state round trip");
        click (linkChords);
        if (proc.isChordsLinked() || ! sameCells (proc.getPattern (3), l1)) fail ("unlinking should keep each layer's chords");
        proc.setPattern (1, l2);
        if (! sameCells (proc.getPattern (0), l1) || ! sameCells (proc.getPattern (1), l2)) fail ("after unlinking, an edit should stay on its own layer");
        proc.setPattern (2, l3);
        for (int l = 3; l < c8::kLayers; ++l) proc.setPattern (l, c8::Pattern {});
        e.selectLayer (0);
    }

    // COMBINE NOTES: the same chord on two layers is one note, as loud as both together (on), or two notes (off)
    {
        c8::Pattern same; same.numMeasures = 1; same.cells[0] = { 0, bit ("maj") };
        proc.setPattern (0, same); proc.setPattern (1, same);
        proc.setLayerOn (0, true); proc.setLayerOn (1, true);
        setParam ("length", 1.f); setParam ("velocity", 50.f);
        auto strikes = [&] ()
        {
            auto mf = proc.renderMidi();
            std::vector<int> v;
            for (int t = 0; t < mf.getNumTracks(); ++t)
                for (auto* ev : *mf.getTrack (t)) if (ev->message.isNoteOn() && ev->message.getNoteNumber() == 60 && ev->message.getTimeStamp() == 0.0) v.push_back (ev->message.getVelocity());
            return v;
        };
        if (! proc.isCombiningNotes()) fail ("combine should start on");
        const auto on = strikes();
        if (on.size() != 1 || on[0] != 100) fail ("two layers with the same chord should be one note at the added velocity (50 + 50), got " + juce::String ((int) on.size()) + " notes");
        auto ev = [&] (juce::Point<float> at) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                                       &e, &e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        e.mouseDown (ev ({ 730.f, 684.f })); e.mouseUp (ev ({ 730.f, 684.f }));
        if (proc.isCombiningNotes()) fail ("clicking COMBINE NOTES should switch it off");
        const auto off = strikes();
        if (off.size() != 2 || off[0] != 50 || off[1] != 50) fail ("with combine off each layer should send its own note, got " + juce::String ((int) off.size()) + " notes");
        juce::MemoryBlock state; proc.getStateInformation (state);
        Crimson8Processor b; b.setStateInformation (state.getData(), (int) state.getSize());
        if (b.isCombiningNotes()) fail ("combine off did not survive the state round trip");
        e.mouseDown (ev ({ 730.f, 684.f })); e.mouseUp (ev ({ 730.f, 684.f }));
        if (! proc.isCombiningNotes()) fail ("clicking COMBINE NOTES again should switch it on");
        setParam ("velocity", 100.f); setParam ("length", 4.f);
        proc.setPattern (0, l1); proc.setPattern (1, l2);
    }

    // SIDECHAIN / ARP: kept when switched Off and back, one per layer when the settings aren't linked, and per slot
    {
        auto raw = [&] (const char* id) { return proc.params.getRawParameterValue (id)->load(); };
        auto setInt = [&] (const juce::String& id, float v) { if (auto* prm = proc.params.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };

        // Off and back on keeps RATE, GATE and OCTAVES
        setParam ("scMode", 7.f); setParam ("scRate", 7.f); setParam ("scGate", 70.f); setParam ("arpOct", 3.f); setParam ("scDepth", 40.f); setParam ("scRelease", 30.f);
        setParam ("scMode", 0.f);
        setParam ("scMode", 5.f);
        if (raw ("scRate") != 7.f || raw ("scGate") != 70.f || raw ("arpOct") != 3.f || raw ("scDepth") != 40.f || raw ("scRelease") != 30.f)
            fail ("switching the sidechain Off and back on must keep RATE, GATE, OCTAVES, DEPTH and RELEASE");
        setParam ("scMode", 0.f);

        // ARP RANDOM: the variation number reaches the engine, belongs to its layer and survives the state round trip
        proc.setSettingsLinked (true);
        setParam ("scMode", 9.f); setParam ("arpVar", 37.f);
        if (proc.currentSettings().scMode != c8::ScArp || proc.currentSettings().arpPattern != c8::ArpRandom || proc.currentSettings().arpVariation != 37)
            fail ("ARP RANDOM and its variation number must reach the engine");
        setParam ("scMode", 5.f);
        if (raw ("arpVar") != 37.f) fail ("switching the arp mode must keep the variation number");
        setParam ("scMode", 9.f);
        proc.setSettingsLinked (false);
        setInt ("scMode2", 9.f); setInt ("arpVar2", 5.f);
        if (proc.currentSettings (1).arpVariation != 5 || proc.currentSettings (0).arpVariation != 37) fail ("each unlinked layer should have its own variation number");
        { juce::MemoryBlock vs; proc.getStateInformation (vs); Crimson8Processor b; b.setStateInformation (vs.getData(), (int) vs.getSize());
          if (b.currentSettings (1).arpVariation != 5 || b.currentSettings (1).arpPattern != c8::ArpRandom || b.currentSettings (0).arpVariation != 37)
              fail ("the variation numbers did not survive the state round trip"); }
        { auto p9 = proc.getPattern(); p9.cells[2].scMode = 9; proc.setPattern (p9);
          juce::MemoryBlock vs; proc.getStateInformation (vs); Crimson8Processor b; b.setStateInformation (vs.getData(), (int) vs.getSize());
          if (b.getPattern().cells[2].scMode != 9) fail ("a slot set to ARP RANDOM did not survive the state round trip");
          p9.cells[2].scMode = -1; proc.setPattern (p9); }
        setParam ("scMode", 10.f); setParam ("arpRoll", 80.f);
        if (proc.currentSettings (0).arpPattern != c8::ArpRollUp || proc.currentSettings (0).arpRoll != 80) fail ("ARP ROLL UP and its ROLL amount must reach the engine");
        setInt ("scMode2", 11.f); setInt ("arpRoll2", 25.f);
        { juce::MemoryBlock vs; proc.getStateInformation (vs); Crimson8Processor b; b.setStateInformation (vs.getData(), (int) vs.getSize());
          if (b.currentSettings (1).arpPattern != c8::ArpRollDown || b.currentSettings (1).arpRoll != 25 || b.currentSettings (0).arpRoll != 80) fail ("the rolled chord settings did not survive the state round trip"); }
        setParam ("scMode", 0.f); setInt ("scMode2", 0.f); setParam ("arpVar", 1.f); setInt ("arpVar2", 1.f); setParam ("arpRoll", 50.f); setInt ("arpRoll2", 50.f);
        proc.setSettingsLinked (true);

        // each layer its own: layer 2 arpeggiates while layer 1 holds
        proc.setSettingsLinked (true);
        setParam ("scMode", 1.f); setParam ("scRate", 4.f);   // layer 1: gate 1/8
        proc.setSettingsLinked (false);
        if (proc.currentSettings (1).scMode != c8::ScGate || proc.currentSettings (1).scRate != 0.5) fail ("unlinking should copy layer 1's sidechain to the other layers");
        setInt ("scMode2", 5.f); setInt ("scRate2", 7.f); setInt ("arpOct2", 2.f);
        if (proc.currentSettings (0).scMode != c8::ScGate || proc.currentSettings (1).scMode != c8::ScArp || proc.currentSettings (1).arpOctaves != 2 || proc.currentSettings (1).scRate != 0.25)
            fail ("an unlinked layer should keep its own sidechain / arp");
        setParam ("scMode", 0.f);
        if (proc.currentSettings (1).scMode != c8::ScArp) fail ("changing layer 1's sidechain must not change layer 2's");
        juce::MemoryBlock state; proc.getStateInformation (state);
        { Crimson8Processor b; b.setStateInformation (state.getData(), (int) state.getSize());
          if (b.currentSettings (1).scMode != c8::ScArp || b.currentSettings (0).scMode != c8::ScOff) fail ("per-layer sidechain did not survive the state round trip"); }
        proc.setSettingsLinked (true);
        if (proc.currentSettings (1).scMode != c8::ScOff) fail ("linked layers should all use layer 1's sidechain again");
        proc.setSettingsLinked (false);       // starts from copies of layer 1's again
        setInt ("scMode2", 5.f); setInt ("scRate2", 7.f); setInt ("arpOct2", 2.f);

        // the MIDI render: layer 1 holds C maj, layer 2 arpeggiates F maj
        c8::Pattern hold; hold.numMeasures = 1; hold.cells[0] = { 0, bit ("maj") };
        c8::Pattern arpd; arpd.numMeasures = 1; arpd.cells[0] = { 5, bit ("maj") };
        proc.setPattern (0, hold); proc.setPattern (1, arpd);
        proc.setLayerOn (0, true); proc.setLayerOn (1, true); proc.setLayerOn (2, false); proc.setLayerOn (3, false);
        setParam ("length", 1.f);
        {
            auto mf = proc.renderMidi();
            int holds = 0, arps = 0;
            for (int t = 0; t < mf.getNumTracks(); ++t)
                for (auto* ev : *mf.getTrack (t))
                    if (ev->message.isNoteOn()) { const int n = ev->message.getNoteNumber(); (n == 60 || n == 64 || n == 67) ? ++holds : ++arps; }
            if (holds != 3 || arps < 8) fail ("the MIDI should hold layer 1's chord once and arpeggiate layer 2's, got " + juce::String (holds) + " / " + juce::String (arps));
        }

        // the strip edits the layer being edited: RATE + (x 560, y 506) on layer 2 changes scRate2 only
        auto ev = [&] (juce::Point<float> at, bool right) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                                       &e, &e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        auto click = [&] (juce::Point<float> at, bool right = false) { e.mouseDown (ev (at, right)); e.mouseUp (ev (at, right)); };
        setParam ("scMode", 1.f); setParam ("scRate", 4.f);
        e.selectLayer (1);
        click ({ 560.f, 506.f });
        if (raw ("scRate2") != 8.f || raw ("scRate") != 4.f) fail ("RATE + on layer 2 should change only layer 2's rate");
        e.selectLayer (0);
        click ({ 560.f, 506.f });
        if (raw ("scRate") != 5.f || raw ("scRate2") != 8.f) fail ("RATE + on layer 1 should change only layer 1's rate");

        // per slot: APPLY TO SLOT. With the layer on Gate, slot 1 gets its own Arp; the strip then edits the slot
        setParam ("scMode", 0.f); setParam ("scRate", 4.f); setParam ("scGate", 50.f); setParam ("arpOct", 1.f);
        proc.setSettingsLinked (true);
        c8::Pattern slots; slots.numMeasures = 1; slots.division[0] = 2;
        slots.cells[0] = { 0, bit ("maj") }; slots.cells[2] = { 7, bit ("maj") };
        slots.cells[2].scMode = 5;
        proc.setPattern (0, slots);
        e.selectCell (2);
        e.setSlotScope (true);
        click ({ 560.f, 506.f });                                  // RATE +
        if (proc.getPattern().cells[2].scRate != 5) fail ("RATE + in SLOT mode should give the slot its own rate (one step up from the layer's), got " + juce::String (proc.getPattern().cells[2].scRate));
        if (raw ("scRate") != 4.f) fail ("RATE + in SLOT mode must not change the layer's rate");
        click ({ 687.f, 506.f });                                  // GATE +
        if (proc.getPattern().cells[2].scGate != 55) fail ("GATE + in SLOT mode should give the slot 55 %");
        click ({ 560.f, 506.f }, true);                            // right-click RATE: back to the layer's
        if (proc.getPattern().cells[2].scRate != -1 || proc.getPattern().cells[2].scGate != 55) fail ("right-clicking a SLOT value should hand just that value back to the layer");
        if (proc.getPattern().cells[0].hasScOverride()) fail ("another slot picked up the sidechain choice");
        e.setSlotScope (false);
        click ({ 560.f, 506.f });
        if (proc.getPattern().cells[2].scGate != 55) fail ("in SEQUENCE mode the strip edits the layer, not the slot");
        e.setSlotScope (true);
        click ({ 1141.f, 100.f }); // nothing there: a click outside the controls does nothing
        e.setSlotScope (false);
        proc.setPattern (0, l1); proc.setPattern (1, l2);
        setParam ("scMode", 0.f); setParam ("length", 4.f);
        proc.setSettingsLinked (true);
    }

    // pictures: layer 2 being edited, layer 3 off, CLEAR LAYER waiting for its second click
    {
        e.selectLayer (1);
        e.selectCell (2);
        proc.setSettingsLinked (false);
        if (auto* prm = proc.params.getParameter ("octave2")) prm->setValueNotifyingHost (prm->convertTo0to1 (2.f));
        save (e, out + "/redline_layers.png");
        e.armClearLayer();
        save (e, out + "/redline_layers_clear.png");
        proc.setSettingsLinked (true);
        proc.setLayerOn (1, false);
        e.selectLayer (1);
        save (e, out + "/redline_layer_off.png");
        proc.setLayerOn (1, true);

        // a slot with its own arpeggio (APPLY TO: SLOT), on a layer that holds its chords
        {
            e.selectLayer (0);
            auto p0 = proc.getPattern (0);
            p0.cells[2] = { 7, bit ("maj") };
            p0.cells[2].scMode = 5; p0.cells[2].scRate = 7; p0.cells[2].scArpOct = 2;
            proc.setPattern (0, p0);
            if (auto* prm = proc.params.getParameter ("scMode")) prm->setValueNotifyingHost (0.f);
            e.selectCell (2);
            e.setSlotScope (true);
            save (e, out + "/redline_slot_sidechain.png");
            e.setSlotScope (false);
        }
    }

    // put everything back
    for (int l = 0; l < c8::kLayers; ++l) { proc.setLayerOn (l, savedOn[l]); proc.setPattern (l, c8::Pattern {}); }
    proc.setPattern (0, savedLayers0);
    proc.activeLayer.store (savedActive);
    e.selectLayer (savedActive);
    proc.presetName = savedPreset;
    return ok;
}

// Transitions in the saved state: several effects with their own settings, and projects from before they could stack
static bool checkTransitionState()
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "transition state check FAILED: %s\n", msg.toRawUTF8()); ok = false; };

    Crimson8Processor a;
    c8::Pattern p; p.numMeasures = 2;
    p.cells[0] = { 0, bit ("maj") }; p.cells[4] = { 7, bit ("maj") };
    p.cells[4].addTr (c8::TrSlide); p.cells[4].tr[c8::TrSlide].len = 8; p.cells[4].tr[c8::TrSlide].a = 1; p.cells[4].tr[c8::TrSlide].c = c8::CurveSharp; p.cells[4].tr[c8::TrSlide].d = 5;
    p.cells[4].addTr (c8::TrFade);  p.cells[4].tr[c8::TrFade].a = 60;
    p.cells[4].addTr (c8::TrStrum); p.cells[4].tr[c8::TrStrum].a = 80; p.cells[4].tr[c8::TrStrum].b = 1;
    a.setPattern (0, p);
    juce::MemoryBlock state; a.getStateInformation (state);
    Crimson8Processor b;
    b.setStateInformation (state.getData(), (int) state.getSize());
    const auto& c = b.getPattern (0).cells[4];
    if (c.numTr() != 3 || ! c.hasTr (c8::TrSlide) || ! c.hasTr (c8::TrFade) || ! c.hasTr (c8::TrStrum) || c.hasTr (c8::TrGlitch)) fail ("stacked transitions did not survive the state round trip");
    if (! (c.tr[c8::TrSlide] == p.cells[4].tr[c8::TrSlide]) || ! (c.tr[c8::TrFade] == p.cells[4].tr[c8::TrFade]) || ! (c.tr[c8::TrStrum] == p.cells[4].tr[c8::TrStrum])) fail ("each effect's own settings should survive the state round trip");
    if (b.getPattern (0).cells[0].hasAnyTr()) fail ("another slot picked up transitions");

    // a project saved before effects could stack: one effect, settings in tt / tl / ta / tb / tc / td
    auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    if (xml == nullptr) { fail ("could not read the state"); return false; }
    if (auto* seq = xml->getChildByName ("SEQ"))
        forEachXmlChildElementWithTagName (*seq, node, "C")
            if (node->getIntAttribute ("i") == 4)
            {
                for (const char* k : { "tm", "t2l", "t2a", "t2b", "t2c", "t2d", "t3l", "t3a", "t3b", "t4l", "t4a", "t4b" }) node->removeAttribute (k);
                node->setAttribute ("tt", 3); node->setAttribute ("tl", 8); node->setAttribute ("ta", 60); node->setAttribute ("tb", 1); node->setAttribute ("tc", 2);
            }
    juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
    Crimson8Processor d;
    d.setStateInformation (old.getData(), (int) old.getSize());
    const auto& o = d.getPattern (0).cells[4];
    if (o.numTr() != 1 || ! o.hasTr (c8::TrFade) || o.tr[c8::TrFade].len != 8 || o.tr[c8::TrFade].a != 60 || o.tr[c8::TrFade].b != 1 || o.tr[c8::TrFade].c != 2)
        fail ("an older project's single transition should load as that one effect with its settings");
    return ok;
}

#if NR_SYNTH
// "Update from inside the app", against the real GitHub release. Runs only when NR_TEST_UPDATE is set (it needs the internet).
static bool checkUpdater()
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "updater check FAILED: %s\n", msg.toRawUTF8()); ok = false; };
    auto wait = [] (c8::Updater& u, std::initializer_list<c8::Updater::State> done, int seconds)
    {
        for (int i = 0; i < seconds * 10; ++i)
        {
            for (auto s : done) if (u.state() == s) return true;
            juce::Thread::sleep (100);
        }
        return false;
    };
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("redline_update_test");
    tmp.deleteRecursively();

    { c8::Updater u ("99.0.0"); u.check();
      if (! wait (u, { c8::Updater::UpToDate, c8::Updater::Failed }, 30) || u.state() != c8::Updater::UpToDate) fail ("a newer app than the latest release must report up to date: " + u.message()); }
    { c8::Updater u ("dev"); u.check(); juce::Thread::sleep (300); if (u.state() != c8::Updater::Idle) fail ("a development build must not check"); }
    { c8::Updater u ("1.0.0", "MattMyles/NoSuchRepoAtAll"); u.check();
      if (! wait (u, { c8::Updater::Failed, c8::Updater::Available }, 30) || u.state() != c8::Updater::Failed) fail ("an unreachable release must report a failure, not an update"); }
    {
        // an old app: the latest release is newer, the installer downloads, matches its checksum and is signed by us
        c8::Updater u ("1.0.0", "MattMyles/NeoRedline", "REDLINE-SYNTH-macOS-Standalone.pkg", tmp);
        u.check();
        if (! wait (u, { c8::Updater::Available, c8::Updater::Failed }, 30) || u.state() != c8::Updater::Available) { fail ("an old app must be offered the latest release: " + u.message()); return false; }
        const auto info = u.info();
        std::printf ("update: latest is %s, %s, %lld bytes, sha256 %s\n", info.version.toRawUTF8(), info.assetName.toRawUTF8(), (long long) info.size, info.sha256.substring (0, 12).toRawUTF8());
        if (info.assetUrl.isEmpty() || info.sha256.length() != 64) fail ("the release must name its installer and checksum");
        u.download();
        if (! wait (u, { c8::Updater::Ready, c8::Updater::Failed }, 180) || u.state() != c8::Updater::Ready) { fail ("the installer must download and verify: " + u.message()); return false; }
        const auto f = u.downloaded();
        if (! f.existsAsFile() || f.getSize() != info.size) fail ("the downloaded installer is missing or the wrong size");
        std::printf ("update: downloaded %s (%lld bytes), checksum and signature verified\n", f.getFileName().toRawUTF8(), (long long) f.getSize());
    }
    {
        // something that isn't our signed installer is refused and removed: a real asset (right checksum) that is a zip, not a signed package
        c8::Updater u ("1.0.0", "MattMyles/NeoRedline", "NEO-REDLINE-macOS-VST3.zip", tmp);
        u.check();
        if (! wait (u, { c8::Updater::Available, c8::Updater::Failed }, 30) || u.state() != c8::Updater::Available) { fail ("could not look up the zip: " + u.message()); return false; }
        u.download();
        if (! wait (u, { c8::Updater::Ready, c8::Updater::Failed }, 180) || u.state() != c8::Updater::Failed) fail ("a download that isn't signed by us must be refused");
        if (tmp.getChildFile ("NEO-REDLINE-macOS-VST3.zip").exists()) fail ("a refused download must be deleted");
        std::printf ("update: unsigned file refused: %s\n", u.message().toRawUTF8());
    }
    tmp.deleteRecursively();
    return ok;
}

// Every layer has its own sound
static bool checkLayerSounds (Crimson8Editor& e, Crimson8Processor& live, const juce::String& out)
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "layer sounds check FAILED: %s\n", msg.toRawUTF8()); ok = false; };
    auto raw = [] (Crimson8Processor& p, int layer, int index) { return p.params.getRawParameterValue (Crimson8Processor::synthParamId (index, layer))->load(); };
    const auto& list = c8::syn::presets();
    const auto want = [&] (int preset, int i) { return c8::syn::presetValues (list[(size_t) preset])[(size_t) i]; };
    const int cutoff = c8::syn::Cutoff;

    // choosing a sound for one layer leaves the others alone
    {
        Crimson8Processor p;
        p.applySynthPreset (0, 3); p.applySynthPreset (1, 7);
        if (p.currentSynthPreset (0) != 3 || p.currentSynthPreset (1) != 7 || p.currentSynthPreset (2) != -1) fail ("each layer should remember its own sound");
        if (std::abs (raw (p, 0, cutoff) - want (3, cutoff)) > 1e-3f || std::abs (raw (p, 1, cutoff) - want (7, cutoff)) > 1e-3f) fail ("each layer's parameters should hold its own sound");
        if (std::abs (raw (p, 2, cutoff) - c8::syn::paramTable()[cutoff].def) > 1e-3f) fail ("a layer nobody chose a sound for should stay as it was");
        p.activeLayer.store (2);
        p.applySynthPreset (12);   // no layer: the one being edited
        if (p.currentSynthPreset (2) != 12 || p.currentSynthPreset (0) != 3 || p.currentSynthPreset (1) != 7) fail ("choosing a sound should go to the layer being edited only");
        if (p.synthEdited()) fail ("a freshly chosen sound isn't edited");
        if (auto* prm = p.params.getParameter (Crimson8Processor::synthParamId (cutoff, 2))) prm->setValueNotifyingHost (prm->convertTo0to1 (0.123f));
        if (! p.synthEdited (2) || p.synthEdited (0) || p.synthEdited (1)) fail ("EDITED should show for the layer whose sound was moved only");

        // the state keeps all four, and an older project (one sound) gives every layer that sound
        juce::MemoryBlock state; p.getStateInformation (state);
        Crimson8Processor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        for (int l = 0; l < c8::kLayers; ++l)
            if (q.currentSynthPreset (l) != p.currentSynthPreset (l) || std::abs (raw (q, l, cutoff) - raw (p, l, cutoff)) > 1e-4f) fail ("layer " + juce::String (l + 1) + "'s sound did not survive the state round trip");

        auto xml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
        for (auto* child = xml->getFirstChildElement(); child != nullptr;)
        {
            auto* next = child->getNextElement();
            const auto id = child->getStringAttribute ("id");
            if (id.startsWith ("s_") && (id.endsWith ("2") || id.endsWith ("3") || id.endsWith ("4")) && ! id.startsWith ("s_pw")) xml->removeChildElement (child, true);
            child = next;
        }
        xml->removeAttribute ("synthPreset2"); xml->removeAttribute ("synthPreset3"); xml->removeAttribute ("synthPreset4");
        juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old);
        Crimson8Processor r;
        r.applySynthPreset (1, 20); r.applySynthPreset (2, 21);
        r.setStateInformation (old.getData(), (int) old.getSize());
        for (int l = 1; l < c8::kLayers; ++l)
            if (std::abs (raw (r, l, cutoff) - raw (r, 0, cutoff)) > 1e-4f || r.currentSynthPreset (l) != r.currentSynthPreset (0)) fail ("a project from before every layer had a sound should give them all layer 1's sound");

        // a sequence or demo carries no sound: every layer keeps the one it has
        Crimson8Processor t;
        t.applySynthPreset (0, 5); t.applySynthPreset (1, 6);
        t.loadFactoryPreset (0);
        if (t.currentSynthPreset (0) != 5 || t.currentSynthPreset (1) != 6 || std::abs (raw (t, 1, cutoff) - want (6, cutoff)) > 1e-3f) fail ("a demo sequence must not change any layer's sound");
    }

    // a layer nobody has given a sound yet starts with layer 1's the first time it is used
    {
        Crimson8Processor p;
        p.applySynthPreset (0, 5);
        c8::Pattern a; a.numMeasures = 1; a.cells[0] = { 0, bit ("maj") };
        p.setPattern (1, a);                                           // layer 2 gets chords
        if (p.currentSynthPreset (1) != 5 || std::abs (raw (p, 1, cutoff) - want (5, cutoff)) > 1e-3f) fail ("a layer that gets its first chords should take layer 1's sound");
        p.applySynthPreset (0, 8);
        if (p.currentSynthPreset (1) != 5) fail ("layer 1 changing its sound later must not change layer 2's");
        p.applySynthPreset (2, 11);                                    // layer 3 has its own sound already
        p.setPattern (2, a);
        if (p.currentSynthPreset (2) != 11) fail ("a layer with its own sound must not be overwritten");
        if (auto* prm = p.params.getParameter (Crimson8Processor::synthParamId (cutoff, 3))) prm->setValueNotifyingHost (prm->convertTo0to1 (0.31f));   // layer 4: a knob was moved
        p.setPattern (3, a);
        if (std::abs (raw (p, 3, cutoff) - 0.31f) > 1e-3f || p.currentSynthPreset (3) != -1) fail ("a layer whose knob was moved is not a default layer any more");
        Crimson8Processor q;
        q.applySynthPreset (0, 6);
        q.setPattern (0, a);
        q.setChordsLinked (true);
        for (int l = 1; l < c8::kLayers; ++l) if (q.currentSynthPreset (l) != 6) fail ("linking the chords should give the other layers layer 1's sound");
        Crimson8Processor r;
        r.applySynthPreset (0, 4);
        c8::Pattern blank;
        r.setPattern (1, blank);                                       // nothing written: nothing to seed
        if (r.currentSynthPreset (1) != -1) fail ("an empty layer isn't given a sound by editing nothing");
    }

    // what you hear: layer 2's sound is layer 2's alone
    {
        auto render = [&] (int soundOfLayer1, int soundOfLayer2)
        {
            Crimson8Processor p;
            p.prepareToPlay (48000.0, 512);
            p.applySynthPreset (0, soundOfLayer1); p.applySynthPreset (1, soundOfLayer2);
            c8::Pattern a; a.numMeasures = 1; a.cells[0] = { 0, bit ("maj") };
            c8::Pattern b; b.numMeasures = 1; b.cells[0] = { 5, bit ("maj") };
            if (auto* prm = p.params.getParameter ("length")) prm->setValueNotifyingHost (prm->convertTo0to1 (1.f));
            p.setPattern (0, a); p.setPattern (1, b);
            p.setLayerOn (0, false);                     // only layer 2 plays
            p.restartSequencePreview();
            juce::AudioBuffer<float> audio (2, 512);
            std::vector<float> out;
            for (int blk = 0; blk < 120; ++blk) { juce::MidiBuffer midi; p.processBlock (audio, midi); for (int i = 0; i < 512; ++i) out.push_back (audio.getSample (0, i)); }
            return out;
        };
        const auto base = render (0, 9);
        if (render (0, 14) == base) fail ("a different sound on layer 2 should sound different");
        if (render (22, 9) != base) fail ("layer 1's sound must not change what layer 2 sounds like");
    }

    // the same sound on layer 1 or on layer 2 is just as loud, through processBlock
    {
        auto level = [&] (int soloLayer)
        {
            Crimson8Processor p;
            p.prepareToPlay (48000.0, 512);
            p.applySynthPreset (0, 9); p.applySynthPreset (1, 9);
            c8::Pattern a; a.numMeasures = 1; a.cells[0] = { 0, bit ("maj7") };
            if (auto* prm = p.params.getParameter ("length")) prm->setValueNotifyingHost (prm->convertTo0to1 (1.f));
            p.setPattern (soloLayer, a);
            for (int l = 0; l < c8::kLayers; ++l) p.setLayerOn (l, l == soloLayer);
            p.restartSequencePreview();
            juce::AudioBuffer<float> audio (2, 512);
            float peak = 0.f;
            for (int blk = 0; blk < 120; ++blk) { juce::MidiBuffer midi; p.processBlock (audio, midi); peak = std::max (peak, peakOf (audio)); }
            return peak;
        };
        const float one = level (0), two = level (1);
        std::printf ("  level check: layer 1 alone %.3f, layer 2 alone %.3f\n", (double) one, (double) two);
        if (std::abs (one - two) > 0.02f * one) fail ("the same sound should be just as loud on layer 2 as on layer 1 (" + juce::String (one) + " vs " + juce::String (two) + ")");
    }

    // the test keyboard plays the sound of the layer being edited
    {
        Crimson8Processor p;
        p.prepareToPlay (48000.0, 512);
        if (auto* prm = p.params.getParameter (Crimson8Processor::synthParamId (c8::syn::Volume, 0))) prm->setValueNotifyingHost (0.f);   // layer 1 is silent
        auto heard = [&] (int layer)
        {
            p.activeLayer.store (layer);
            p.testKey (60, true);
            juce::AudioBuffer<float> audio (2, 512);
            float peak = 0.f;
            for (int blk = 0; blk < 20; ++blk) { juce::MidiBuffer midi; p.processBlock (audio, midi); peak = std::max (peak, peakOf (audio)); }
            p.testKey (60, false);
            for (int blk = 0; blk < 300; ++blk) { juce::MidiBuffer midi; p.processBlock (audio, midi); }
            return peak;
        };
        if (heard (0) > 1e-3f) fail ("a test key on layer 1, whose volume is 0, should be silent");
        if (heard (1) < 0.04f) fail ("a test key on layer 2 should sound with layer 2's own sound");
    }

    // the SYNTH page's controls follow the layer being edited
    {
        auto& p = live;
        const int savedActive = p.activeLayer.load();
        auto setRaw = [&] (const juce::String& id, float v) { if (auto* prm = p.params.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
        setRaw (Crimson8Processor::synthParamId (cutoff, 0), 0.8123f);
        setRaw (Crimson8Processor::synthParamId (cutoff, 1), 0.2137f);
        e.showSynthPage (true);
        auto countSliders = [&] (double v)
        {
            int n = 0;
            std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
            {
                if (auto* sl = dynamic_cast<juce::Slider*> (&c)) { if (std::abs (sl->getValue() - v) < 2e-3) ++n; }
                for (auto* child : c.getChildren()) walk (*child);
            };
            if (auto* panel = e.synth()) walk (*panel);
            return n;
        };
        e.selectLayer (0); e.synth()->bindToLayer (0);
        if (countSliders (0.8123) != 1 || countSliders (0.2137) != 0) fail ("the SYNTH page should show layer 1's cutoff on layer 1");
        e.selectLayer (1); e.synth()->bindToLayer (1);
        if (countSliders (0.2137) != 1 || countSliders (0.8123) != 0) fail ("the SYNTH page should show layer 2's own cutoff on layer 2");
        // moving a knob changes only that layer's sound
        std::function<juce::Slider* (juce::Component&)> findCutoff = [&] (juce::Component& c) -> juce::Slider*
        {
            if (auto* sl = dynamic_cast<juce::Slider*> (&c)) if (std::abs (sl->getValue() - 0.2137) < 2e-3) return sl;
            for (auto* child : c.getChildren()) if (auto* r = findCutoff (*child)) return r;
            return nullptr;
        };
        if (auto* sl = findCutoff (*e.synth())) sl->setValue (0.4444, juce::sendNotificationSync);
        else fail ("could not find the cutoff knob");
        if (std::abs (raw (p, 1, cutoff) - 0.4444f) > 2e-3f || std::abs (raw (p, 0, cutoff) - 0.8123f) > 1e-4f) fail ("turning a knob on layer 2 must change only layer 2's sound");
        // pictures: the SYNTH page on layer 2
        p.applySynthPreset (1, 9);
        e.synth()->bindToLayer (1);
        save (e, out + "/redline_synth_layer2.png");
        e.showSynthPage (false);
        e.selectLayer (savedActive); e.synth()->bindToLayer (savedActive);
        setRaw (Crimson8Processor::synthParamId (cutoff, 0), c8::syn::paramTable()[cutoff].def);
        setRaw (Crimson8Processor::synthParamId (cutoff, 1), c8::syn::paramTable()[cutoff].def);
    }
    return ok;
}
#endif

// UNDO / REDO: ten steps each way, through the editor's own clicks and keys
static bool checkUndo()
{
    bool ok = true;
    auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "undo check FAILED: %s\n", msg.toRawUTF8()); ok = false; };

    Crimson8Processor proc;
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto& e = *dynamic_cast<Crimson8Editor*> (ed.get());
    auto key = [&] (int code, int mods = 0) { return e.keyPressed (juce::KeyPress (code, juce::ModifierKeys (mods), 0)); };
    const int cmd = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
    auto undoKey = [&] { return key ('Z', cmd); };
    auto redoKey = [&] { return key ('Z', cmd | shift); };
    auto root = [&] { return proc.getPattern (0).cells[0].root; };
    auto raw = [&] (const char* id) { return proc.params.getRawParameterValue (id)->load(); };
    auto gesture = [&] (const juce::String& id, float v)
    {
        if (auto* p = proc.params.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
        else fail ("no parameter " + id);
        proc.commitUndo();
    };
    auto click = [&] (juce::Point<float> at)
    {
        auto ev = [&] { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.f, 0.f, 0.f, 0.f, 0.f,
                                                 &e, &e, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false); };
        e.mouseDown (ev()); e.mouseUp (ev());
    };

    if (undoKey() || redoKey()) fail ("with nothing to undo or redo, Command-Z belongs to the host");

    // twelve changes, ten can be taken back
    e.selectCell (0);
    const char* typed = "CDEFGABCDEFG";
    const int semis[] = { 0, 2, 4, 5, 7, 9, 11, 0, 2, 4, 5, 7 };
    for (int i = 0; i < 12; ++i) key (typed[i]);
    proc.commitUndo();
    if (proc.undoCount() != 10) fail ("there should be 10 undo steps, got " + juce::String (proc.undoCount()));
    for (int i = 10; i >= 1; --i)
        if (! undoKey() || root() != semis[i]) fail ("undo should step back one root at a time");
    if (proc.undoCount() != 0 || proc.redoCount() != 10) fail ("ten undos should leave ten redos");
    if (! undoKey() || root() != semis[1]) fail ("an eleventh undo does nothing (and keeps the key from the host)");
    for (int i = 2; i <= 11; ++i)
        if (! redoKey() || root() != semis[i]) fail ("redo should step forward again");

    // a new change after undo drops what could be redone
    undoKey(); undoKey();
    key ('A');
    proc.commitUndo();
    if (proc.redoCount() != 0) fail ("a new change should clear the redo steps");

    // the mouse: a chord button, then taken back and put back
    const auto before = proc.getPattern (0).cells[0].mask;
    click ({ 400.f, 166.f });    // a chord in the top row
    proc.commitUndo();
    const auto after = proc.getPattern (0).cells[0].mask;
    if (after == before) fail ("the test's chord click changed nothing");
    if (! undoKey() || proc.getPattern (0).cells[0].mask != before) fail ("undo should take back a chord click");
    if (! redoKey() || proc.getPattern (0).cells[0].mask != after) fail ("redo should put the chord back");

    // the UNDO and REDO buttons at the top, right of the preset bar
    click ({ 692.f, 66.f });
    if (proc.getPattern (0).cells[0].mask != before) fail ("the UNDO button should take back the last change");
    click ({ 754.f, 66.f });
    if (proc.getPattern (0).cells[0].mask != after) fail ("the REDO button should put it back");

    // settings
    const float octave = raw ("octave");
    gesture ("octave", octave + 1.f);
    undoKey();
    if (raw ("octave") != octave) fail ("undo should put the octave back");

    // automation makes no gesture: it is not a step, and undo leaves it alone
    const int steps = proc.undoCount();
    if (auto* p = proc.params.getParameter ("mix")) p->setValueNotifyingHost (p->convertTo0to1 (80.f));
    proc.commitUndo();
    if (proc.undoCount() != steps) fail ("automation must not become an undo step");

    // standby switches itself on and off, so it is not a step either
    gesture ("printed", 1.f);
    if (proc.undoCount() != steps) fail ("standby must not become an undo step");
    gesture ("printed", 0.f);

    // CLEAR LAYER, and LINK CHORDS (which copies layer 1 over the others)
    c8::Pattern one; one.cells[0] = { 0, 1 };
    c8::Pattern two; two.cells[4] = { 7, 1 };
    proc.setPattern (0, one); proc.setPattern (1, two); proc.commitUndo();
    e.selectLayer (0);
    proc.clearLayer (0); proc.commitUndo();
    undoKey();
    if (proc.getPattern (0).cells[0].isRest()) fail ("undo should bring a cleared layer back");
    proc.setChordsLinked (true); proc.commitUndo();
    if (proc.getPattern (1).cells[0].isRest()) fail ("the test's link did not copy the chords");
    undoKey();
    if (proc.isChordsLinked() || proc.getPattern (1).cells[4].root != 7 || ! proc.getPattern (1).cells[0].isRest() || proc.getPattern (0).cells[0].isRest())
        fail ("undo should unlink and give every layer its own chords back");

    // loading a demo moves chords and settings together: one step
    const auto rootBefore = proc.getPattern (0).cells[0].root;
    const auto nameBefore = proc.presetName;
    gesture ("length", 7.f);
    proc.captureForUndo(); proc.loadFactoryPreset (0); proc.commitUndo();
    const auto loadedName = proc.presetName;
    undoKey();
    if (raw ("length") != 7.f || proc.getPattern (0).cells[0].root != rootBefore || proc.presetName != nameBefore) fail ("undo should take back a loaded sequence, settings and name included");
    redoKey();
    if (proc.presetName != loadedName) fail ("redo should load it again");

   #if NR_SYNTH
    // sounds: a knob, a factory sound, and choosing a layer (which copies layer 1's sound by itself)
    const float cutoff = raw ("s_cutoff");
    gesture ("s_cutoff", cutoff > 0.5f ? 0.2f : 0.8f);
    undoKey();
    if (std::abs (raw ("s_cutoff") - cutoff) > 1e-4f) fail ("undo should put a sound knob back");
    const int sound = proc.currentSynthPreset (0);
    proc.applySynthPreset (0, 5); proc.commitUndo();
    undoKey();
    if (proc.currentSynthPreset (0) != sound || std::abs (raw ("s_cutoff") - cutoff) > 1e-4f) fail ("undo should take back a factory sound");
    proc.setPattern (1, c8::Pattern {}); proc.commitUndo();
    const int count = proc.undoCount();
    e.selectLayer (2);
    proc.commitUndo();
    if (proc.undoCount() != count) fail ("just choosing a layer must not become an undo step");
    e.selectLayer (0);
   #endif

    // a project loaded by the host: the old steps no longer apply
    juce::MemoryBlock state; proc.getStateInformation (state);
    proc.setStateInformation (state.getData(), (int) state.getSize());
    proc.commitUndo();
    if (proc.undoCount() != 0 || proc.redoCount() != 0) fail ("loading a project should clear undo and redo");
    return ok;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
   #if NR_SYNTH
    if (! checkSynth()) return 1;
    std::puts ("synth smoke test passed");
    if (std::getenv ("NR_TEST_UPDATE") != nullptr)
    {
        if (! checkUpdater()) return 1;
        std::puts ("updater test passed");
    }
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
    {
        // the standalone app's own tempo: reaches the engine, is limited to 20 to 300, and survives the state round trip
        auto fail = [&] (const juce::String& msg) { std::fprintf (stderr, "standalone tempo check FAILED: %s\n", msg.toRawUTF8()); std::exit (1); };
        proc.setPreviewBpm (90.0);
        juce::AudioBuffer<float> audio (2, 512); juce::MidiBuffer midi;
        proc.prepareToPlay (48000.0, 512); proc.processBlock (audio, midi);
        if (std::abs (proc.uiBpm.load() - 90.0) > 1e-6) fail ("the standalone tempo must reach the engine");
        proc.setPreviewBpm (1000.0); if (proc.getPreviewBpm() != 300.0) fail ("the tempo must stop at 300 BPM");
        proc.setPreviewBpm (3.0);    if (proc.getPreviewBpm() != 20.0)  fail ("the tempo must stop at 20 BPM");
        proc.setPreviewBpm (133.46); if (proc.getPreviewBpm() != 133.5) fail ("the tempo is kept to one decimal");
        juce::MemoryBlock st; proc.getStateInformation (st);
        { Crimson8Processor b; b.setStateInformation (st.getData(), (int) st.getSize()); if (b.getPreviewBpm() != 133.5) fail ("the standalone tempo did not survive the state round trip"); }
        const auto f = juce::File (out).getChildFile ("tempo_test.nrseq");
        proc.saveSequence (f);
        { Crimson8Processor b; b.loadSequence (f); if (b.getPreviewBpm() != 120.0) fail ("a sequence file must not carry a tempo"); }
        f.deleteFile();
        proc.setPreviewBpm (128.0);
        proc.presetName = "INIT";
    }
    save (*e, out + "/redline_filemode.png");
   #if NR_SYNTH
    proc.updater = std::make_unique<c8::Updater> ("1.4.0");   // the standalone app has one; this shows its link at the bottom right
    save (*e, out + "/redline_update_link.png");
    proc.updater.reset();
   #endif
    e->setFileMode (false);
    setParam ("scMode", 7.f); setParam ("scRate", 7.f); setParam ("scGate", 60.f); setParam ("arpOct", 2.f);   // Arp Up/Down, 1/16, 60 %, 2 octaves
    save (*e, out + "/redline_arp.png");
    setParam ("scMode", 9.f); setParam ("scRate", 7.f); setParam ("scGate", 60.f); setParam ("arpOct", 2.f); setParam ("arpVar", 12.f);   // Arp Random, variation 12
    save (*e, out + "/redline_arp_random_variation.png");
    setParam ("scMode", 10.f); setParam ("arpRoll", 60.f);   // Arp Roll Up, roll 60 %
    save (*e, out + "/redline_arp_roll.png");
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
            if (before.cells[c].hasAnyTr() || before.cells[next].hasAnyTr()) continue;   // transitions add or move notes near the change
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
        pt.cells[4].setOnlyTr (c8::TrGlitch); pt.cells[8].setOnlyTr (c8::TrSlide); pt.cells[12].setOnlyTr (c8::TrFade); pt.cells[0].setOnlyTr (c8::TrTapeStop);
        pt.cells[2].setOnlyTr (c8::TrStrum);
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
            { auto& sl = q.cells[8].tr[c8::TrSlide]; sl.d = 7; sl.a = 1; sl.c = c8::CurveSharp; sl.len = 8; }   // +7 st on a +-12 range, sharp, half a bar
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
            q.cells[4].setOnlyTr (c8::TrGlitch); proc.setPattern (q);
            e->openTransitionPopupFor (4);
            save (*e, out + "/redline_transition_popup_glitch.png");
            closeBoxes();
            // several at once: the slide from above with a fade and a glitch stacked on it
            q.cells[8].addTr (c8::TrFade); q.cells[8].tr[c8::TrFade].a = 60; q.cells[8].addTr (c8::TrGlitch); q.cells[8].tr[c8::TrGlitch].len = 2;
            proc.setPattern (q);
            e->openTransitionPopupFor (8);
            save (*e, out + "/redline_transition_popup_stacked.png");
            closeBoxes();
            save (*e, out + "/redline_transitions_stacked.png");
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
    {
        // computer keyboard: A to G set the selected slot's root, Shift makes it sharp; shortcuts and other letters pass through
        const auto before = proc.getPattern();
        auto fail = [] (const char* msg) { std::fprintf (stderr, "root key check FAILED: %s\n", msg); std::exit (1); };
        auto press = [&] (int code, int mods = 0) { return e->keyPressed (juce::KeyPress (code, juce::ModifierKeys (mods), 0)); };
        auto root = [&] { return proc.getPattern().cells[0].root; };
        proc.setPattern (c8::Pattern {});
        e->selectCell (0);
        const char letters[] = "ABCDEFG";
        const int semis[] = { 9, 11, 0, 2, 4, 5, 7 };
        for (int i = 0; i < 7; ++i)
        {
            if (! press (letters[i]) || root() != semis[i]) fail ("a letter should set its root");
            if (! press (letters[i], juce::ModifierKeys::shiftModifier) || root() != (semis[i] + 1) % 12) fail ("Shift + letter should set the sharp");
            if (! press (letters[i] - 'A' + 'a') || root() != semis[i]) fail ("a lower-case letter should work too");
        }
        if (proc.getPattern().cells[0].isRest()) fail ("a root typed into an empty slot should give it a chord");
        press ('C');
        if (press ('H') || press ('1') || press ('D', juce::ModifierKeys::commandModifier) || press ('D', juce::ModifierKeys::ctrlModifier)
            || press ('D', juce::ModifierKeys::altModifier) || root() != 0) fail ("other keys and shortcuts must be left alone");
       #if NR_SYNTH
        e->showSynthPage (true);
        if (press ('D') || root() != 0) fail ("the SYNTH page must not change the chord from the keyboard");
        e->showSynthPage (false);
       #endif
        proc.setPattern (before);
        std::puts ("root key test passed");
    }
    if (! checkUndo()) return 1;
    std::puts ("undo / redo test passed");
    if (! checkTransitionState()) return 1;
    std::puts ("transition state test passed");
    if (! checkLayers (*e, proc, out)) return 1;
    std::puts ("layers test passed");
   #if NR_SYNTH
    if (! checkLayerSounds (*e, proc, out)) return 1;
    std::puts ("layer sounds test passed");
   #endif
    return 0;
}
