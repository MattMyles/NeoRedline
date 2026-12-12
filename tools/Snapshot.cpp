// Renders the NEO // REDLINE editor to PNG files for visual checks (no host needed).
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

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

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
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
    // MIDI export of the demo pattern (gate mode is active at this point)
    std::printf ("midi export %s\n", proc.exportMidi (juce::File (out + "/redline_export.mid")) ? "ok" : "FAILED");
    setParam ("scMode", 0.f);
    proc.exportMidi (juce::File (out + "/redline_export_plain.mid"));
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
        e->openDropInfo();
        save (*e, out + "/redline_dropinfo.png");
        closeBoxes();
    }
    return 0;
}
