#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class Crimson8Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Crimson8Editor (Crimson8Processor&);
    ~Crimson8Editor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;

    // for headless snapshot tests
    void selectCell (int c) { selected = c; repaint(); }
    void setStackMode (bool b) { stackMode = b; repaint(); }

private:
    void timerCallback() override;

    enum class HitKind { None, Root, Chord, Cell, Division, Button, Step, Key, SlotOct, PlayChord, PlaySeq };
    struct Hit { HitKind kind = HitKind::None; int a = 0; int b = 0; };
    Hit hitTest (juce::Point<int>) const;

    void applyRoot (int root);
    void applyChord (int type, bool stack);
    void setDivision (int measure, int div);
    void step (const juce::String& paramId, int delta);
    void audition (const c8::Cell&);
    void playChordHeld();
    void stopChordHeld();
    bool chordHeld = false;
    juce::uint64 uiTicks = 0;
    bool seqKeyDown = false;
    void toggleKey (int note);
    void shiftSlotOctave (int delta);
    int keyboardLowNote() const;

    // drawing helpers
    void drawHeader (juce::Graphics&);
    void drawRoots (juce::Graphics&, const c8::Cell&);
    void drawChords (juce::Graphics&, const c8::Cell&);
    void drawReadout (juce::Graphics&, const c8::Pattern&);
    void drawTimeline (juce::Graphics&, const c8::Pattern&);
    void drawBackdrop (juce::Graphics&);
    void drawKeyboard (juce::Graphics&, const c8::Cell&);

    Crimson8Processor& proc;
    int selected = 0;
    bool stackMode = false;
    int lastRoot = 9;
    uint64_t lastMask = 1;
    c8::Cell clip;
    bool hasClip = false;
    Hit hover;

    // layout
    juce::Rectangle<int> playChordR, playSeqR, headerR, rootsR, chordsR, readoutR, timelineR, keyboardR, slotOctR, octDownR, octUpR;
    struct Key { int note; bool black; juce::Rectangle<int> r; };
    std::vector<Key> keys; // black keys last so they win hit-tests when searched in reverse
    static constexpr int kKeyboardOctaves = 5;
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
