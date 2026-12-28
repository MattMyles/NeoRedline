#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

#if NR_SYNTH
class SynthPanel;
#endif

class Crimson8Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Crimson8Editor (Crimson8Processor&);
    ~Crimson8Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool dropViaHelper();   // click on DROP MIDI: hand the MIDI to NEO REDLINE Helper
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType) override;

    // for headless snapshot tests
    void selectCell (int c) { selected = c; proc.selectedCell.store (c); repaint(); }
    void setStackMode (bool b) { stackMode = b; repaint(); }
    void setFileMode (bool b) { fileMode = b; repaint(); }
    void selectLayer (int l)
    {
        l = juce::jlimit (0, c8::kLayers - 1, l);
       #if NR_SYNTH
        proc.seedLayerSound (l);
       #endif
        proc.activeLayer.store (l); clearArmedUntil = 0; repaint();
    }
    void armClearLayer() { clearArmedUntil = juce::Time::getMillisecondCounter() + 3000; repaint(); }

private:
    void timerCallback() override;

    enum class HitKind { None, Root, Chord, Cell, Division, Button, Step, Key, SlotOct, PlaySeq, Take, Tab, ScMenu, ScStep, SeqFile, DragMidi, PresetPrev, PresetNext, PresetMenu, Lamp, Transition, DropInfo, Fader, LevelMode, KeyMode, Layer, LayerLamp, LayerClear, Mp3, LinkSettings, LinkChords, Combine, Bpm, Update, Undo };
    struct Hit { HitKind kind = HitKind::None; int a = 0; int b = 0; };
    Hit hitTest (juce::Point<int>) const;

    // ON TIMELINE (the "printed" parameter): after DROP MIDI or a live recording NEO stays quiet.
    // Any edit wakes it again, because the user is working on a new version.
    void wake();
    void editPattern (const c8::Pattern& p) { proc.setPattern (p); wake(); }
    void applyRoot (int root);
    void applyChord (int type, bool stack);
    void setDivision (int measure, int div);
    void step (const juce::String& paramId, int delta);
    juce::uint64 uiTicks = 0;
    bool seqKeyDown = false;
    bool rootKeyPressed (const juce::KeyPress&);
    juce::Rectangle<int> undoR[2];   // UNDO, REDO
    void undoStep (bool backwards);
    void toggleKey (int note);
    // APPLY TO: the octave / velocity / voicing / inversion controls edit the whole sequence or just the selected slot
    bool slotScope = false;
public:
    void setSlotScope (bool b) { slotScope = b; repaint(); }
private:
    juce::Rectangle<int> scopeR[3];   // SEQUENCE, SLOT, RESET SLOT
    bool isSlotParam (const juce::String& id) const { return id == "octave" || id == "velocity" || id == "voicing" || id == "inversion"; }
    // everything that a layer can have its own copy of when LINK SETTINGS is off
    bool isLayerParam (const juce::String& id) const
    {
        return isSlotParam (id) || id == "scMode" || id == "scRate" || id == "scGate" || id == "scDepth" || id == "scRelease" || id == "arpOct" || id == "arpVar" || id == "arpRoll";
    }
    void stepSlot (const juce::String& id, int delta);
    void resetSlotField (const juce::String& id);
    juce::String slotValueText (const juce::String& id, const c8::Cell&, bool& overridden) const;

    // transitions: a diamond at the start of every slot in the loop; double-click opens the popup
    struct TrIcon { int cell; juce::Point<float> centre; bool wrap; };
    std::vector<TrIcon> transitionIcons (const c8::Pattern&) const;
    void drawTransitionIcons (juce::Graphics&, const c8::Pattern&);
    void showTransitionPopup (int cell, juce::Point<float> at);
    void showDropInfo();
    int popupCell = -1;
public:
    Crimson8Processor& processor() { return proc; }
    // used by the snapshot tool to render the popups
    void openTransitionPopupFor (int cell) { for (const auto& ic : transitionIcons (proc.getPattern())) if (ic.cell == cell) { showTransitionPopup (cell, ic.centre); break; } }
    void openDropInfo() { showDropInfo(); }
   #if NR_SYNTH
    void showSynthPage (bool on);
    SynthPanel* synth() { return synthPanel.get(); }
   #endif
private:
   #if NR_SYNTH
    std::unique_ptr<SynthPanel> synthPanel;
    juce::Rectangle<int> tabR[2];
    int page = 0;   // 0 = sequencer, 1 = synth
   #endif
    int keyboardLowNote() const;

    // drawing helpers
    void drawHeader (juce::Graphics&);
    void drawRoots (juce::Graphics&, const c8::Cell&);
    void drawChords (juce::Graphics&, const c8::Cell&);
    void drawReadout (juce::Graphics&, const c8::Pattern&);
    void drawTimeline (juce::Graphics&, const c8::Pattern&);
    void drawBackdrop (juce::Graphics&);
    void drawKeyboard (juce::Graphics&, const c8::Cell&);
    void drawSidechain (juce::Graphics&);
    void showSidechainMenu();

    // sidechain strip: the controls shown depend on the selected mode
    struct ScControl { const char* param; const char* label; const char* jp; };
    std::vector<ScControl> sidechainControls() const;
    int sidechainMode() const;        // the mode the strip shows: the selected slot's own, in SLOT mode, else the layer's
    int layerScMode() const;
    bool slotScOverridden (int field) const;   // 0 mode, 1 rate, 2 gate, 3 arp octaves
    juce::String scValueText (const juce::String& param) const;
    void stepSlotSidechain (const juce::String& param, int delta);
    void resetSlotSidechain (int field);       // -1 = all four
    void showSlotSidechainMenu();
    juce::Rectangle<int> sidechainR, scMenuR, scHintR;
    struct ScCol { juce::Rectangle<int> label, minus, value, plus; };
    juce::Rectangle<int> scAreaR;   // where the mode's controls go
    ScCol scCol (int index, int count) const;   // control `index` of `count` side by side
    std::unique_ptr<juce::LookAndFeel> menuLook;

    // layers: 1 2 3 4 with an on/off lamp each, and CLEAR LAYER (asks twice) at the left of the SEQUENCE header
    juce::Rectangle<int> layerBoxR[c8::kLayers], layerLampR[c8::kLayers], layerClearR, linkSettingsR, linkChordsR, combineR;
    juce::uint32 clearArmedUntil = 0, linkArmedUntil = 0;
    void clickLinkSettings();
    void clickLinkChords();
    void clickCombine();
    juce::String paramFor (const juce::String& id) const;   // the parameter a stepper edits: the active layer's own when settings aren't linked
    void clickLayer (int layer);
    void clickLayerLamp (int layer);
    void clickLayerClear();
    void drawLayers (juce::Graphics&);
    bool clearIsArmed() const { return juce::Time::getMillisecondCounter() < clearArmedUntil; }

    // sequence files and MIDI export (and, in REDLINE SYNTH, MP3 export)
    juce::Rectangle<int> seqBtnR[3], dragR, infoR, mp3R;
    juce::Rectangle<int> bpmNumR, bpmMinusR, bpmPlusR;   // the standalone app's tempo: [<] 120.0 [>] in the transport box
    void nudgeBpm (double delta);
    void showBpmEntry();
    // "update from inside the app" (the standalone app only): the link at the bottom right of the sequence area
    juce::Rectangle<int> updateR;
    int lastUpdateState = 0;
    bool updateManual = false, installerLaunched = false;
    bool hasUpdater() const;
    juce::String updateLabel() const;
    void clickUpdate();
    void showUpdateMenu();
    void pollUpdater();
    void finishUpdate();
    void showMp3Menu();
    void exportMp3As (int loops);
    // OUTPUT column: MIX and LEVEL faders (and CHANNEL)
    juce::Rectangle<int> outputR, faderR[2], levelModeR;
    int draggingFader = -1;
    void setFaderFromY (int which, int y);
    void drawOutput (juce::Graphics&);   // SAVE, LOAD, EXPORT .MID / DRAG MIDI
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragArmed = false;
    juce::File dragFile;
    juce::String toast;
    juce::uint32 toastUntil = 0;
    void say (const juce::String& msg) { toast = msg; toastUntil = juce::Time::getMillisecondCounter() + 3500; repaint(); }
    void saveSequenceAs();
    void loadSequenceFrom();
    void exportMidiAs();
    void importMidiFrom();
    void clickTake();
    void armTake();
    void saveTakeAs();
    bool sendToHelper (const juce::MidiFile&, int bars, const juce::String& title);
    void drawSequenceTools (juce::Graphics&);
    static juce::File userFolder (const juce::String& sub);
    juce::String sequenceTitle() const;

    // preset bar (top middle of the header)
    juce::Rectangle<int> presetPrevR, presetNameR, presetNextR, lampR;
    struct PresetEntry { juce::String name; int factory = -1; juce::File file; };
    std::vector<PresetEntry> presetList() const;
    void showPresetMenu();
    void stepPreset (int delta);
    void loadPresetEntry (const PresetEntry&);
    void drawPresetBar (juce::Graphics&);
    float headerTextX() const;

    Crimson8Processor& proc;
    int selected = 0;
    bool stackMode = false;
    int lastRoot = 9;
    uint64_t lastMask = 1;
    c8::Cell clip;
    bool hasClip = false;
    Hit hover;
    // The standalone app and the iPad version have no Logic timeline to drop onto, so DROP MIDI becomes IMPORT .MID.
    bool fileMode = false;
   #if NR_SYNTH
    // On the SYNTH page the keyboard is a test keyboard (PLAY); EDIT NOTES makes it pick the chord's notes again.
    bool keysPlay = false;
    int heldTestNote = -1;
    juce::Rectangle<int> keyModeR[2];
    void startTestNote (int note);
    void stopTestNote();
   #endif

    // layout
    juce::Rectangle<int> playSeqR, takeR, headerR, rootsR, chordsR, readoutR, timelineR, keyboardR, slotOctR, octDownR, octUpR;
    struct Key { int note; bool black; juce::Rectangle<int> r; };
    std::vector<Key> keys; // black keys last so they win hit-tests when searched in reverse
    static constexpr int kKeyboardOctaves = 6;
    std::vector<juce::Rectangle<int>> rootRects, chordRects;
    std::vector<juce::String> familyOrder;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> familyLabels;
    juce::Rectangle<int> measureRects[c8::kMaxMeasures];
    juce::Rectangle<int> divRects[c8::kMaxMeasures][3];
    struct Btn { juce::String id; juce::String label; juce::String jp; juce::Rectangle<int> r; };
    std::vector<Btn> buttons;
    struct Stepper { juce::String param; juce::String label; juce::String jp; juce::Rectangle<int> minus, plus, value; };
    std::vector<Stepper> steppers;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Crimson8Editor)
};
