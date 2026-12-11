#pragma once
// NEO // REDLINE — chord vocabulary.
// Every chord type is a set of semitone intervals above the root.
// A slot stores a bitmask of chord types, so several types can be
// stacked on the same root (their notes are merged).

#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>

namespace c8
{
struct ChordType
{
    const char* name;     // short display name, e.g. "maj7"
    const char* family;   // group heading in the UI
    std::vector<int> iv;  // intervals above root (0 = root)
};

inline const std::vector<ChordType>& chordTypes()
{
    static const std::vector<ChordType> t = {
        // triads & dyads
        { "maj",     "TRIAD", { 0, 4, 7 } },
        { "min",     "TRIAD", { 0, 3, 7 } },
        { "dim",     "TRIAD", { 0, 3, 6 } },
        { "aug",     "TRIAD", { 0, 4, 8 } },
        { "sus2",    "TRIAD", { 0, 2, 7 } },
        { "sus4",    "TRIAD", { 0, 5, 7 } },
        { "5",       "TRIAD", { 0, 7 } },
        { "b5",      "TRIAD", { 0, 4, 6 } },
        // sixths
        { "6",       "6TH",   { 0, 4, 7, 9 } },
        { "m6",      "6TH",   { 0, 3, 7, 9 } },
        { "6/9",     "6TH",   { 0, 4, 7, 9, 14 } },
        { "m6/9",    "6TH",   { 0, 3, 7, 9, 14 } },
        // sevenths
        { "7",       "7TH",   { 0, 4, 7, 10 } },
        { "maj7",    "7TH",   { 0, 4, 7, 11 } },
        { "m7",      "7TH",   { 0, 3, 7, 10 } },
        { "mMaj7",   "7TH",   { 0, 3, 7, 11 } },
        { "dim7",    "7TH",   { 0, 3, 6, 9 } },
        { "m7b5",    "7TH",   { 0, 3, 6, 10 } },
        { "aug7",    "7TH",   { 0, 4, 8, 10 } },
        { "augMaj7", "7TH",   { 0, 4, 8, 11 } },
        { "7sus4",   "7TH",   { 0, 5, 7, 10 } },
        { "7sus2",   "7TH",   { 0, 2, 7, 10 } },
        { "7b5",     "7TH",   { 0, 4, 6, 10 } },
        { "maj7b5",  "7TH",   { 0, 4, 6, 11 } },
        // added-tone
        { "add9",    "ADD",   { 0, 4, 7, 14 } },
        { "madd9",   "ADD",   { 0, 3, 7, 14 } },
        { "add11",   "ADD",   { 0, 4, 7, 17 } },
        { "madd11",  "ADD",   { 0, 3, 7, 17 } },
        { "add#11",  "ADD",   { 0, 4, 7, 18 } },
        { "add13",   "ADD",   { 0, 4, 7, 21 } },
        // ninths
        { "9",       "9TH",   { 0, 4, 7, 10, 14 } },
        { "maj9",    "9TH",   { 0, 4, 7, 11, 14 } },
        { "m9",      "9TH",   { 0, 3, 7, 10, 14 } },
        { "mMaj9",   "9TH",   { 0, 3, 7, 11, 14 } },
        { "9sus4",   "9TH",   { 0, 5, 7, 10, 14 } },
        { "7b9",     "9TH",   { 0, 4, 7, 10, 13 } },
        { "7#9",     "9TH",   { 0, 4, 7, 10, 15 } },
        { "m7b9",    "9TH",   { 0, 3, 7, 10, 13 } },
        // elevenths
        { "11",      "11TH",  { 0, 4, 7, 10, 14, 17 } },
        { "m11",     "11TH",  { 0, 3, 7, 10, 14, 17 } },
        { "maj11",   "11TH",  { 0, 4, 7, 11, 14, 17 } },
        { "7#11",    "11TH",  { 0, 4, 7, 10, 18 } },
        { "9#11",    "11TH",  { 0, 4, 7, 10, 14, 18 } },
        { "maj7#11", "11TH",  { 0, 4, 7, 11, 18 } },
        // thirteenths & altered
        { "13",      "13TH",  { 0, 4, 7, 10, 14, 21 } },
        { "maj13",   "13TH",  { 0, 4, 7, 11, 14, 21 } },
        { "m13",     "13TH",  { 0, 3, 7, 10, 14, 21 } },
        { "7b13",    "13TH",  { 0, 4, 7, 10, 20 } },
        { "13b9",    "13TH",  { 0, 4, 7, 10, 13, 21 } },
        { "7#5",     "13TH",  { 0, 4, 8, 10 } },
        { "7alt",    "13TH",  { 0, 4, 8, 10, 13, 15 } },
        { "7b9b13",  "13TH",  { 0, 4, 7, 10, 13, 20 } },
    };
    return t;
}

inline int numChordTypes() { return (int) chordTypes().size(); }

inline const char* noteName (int pc)
{
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n[((pc % 12) + 12) % 12];
}

// Logic Pro numbering: MIDI 60 = C3
inline std::string midiNoteName (int note)
{
    return std::string (noteName (note)) + std::to_string (note / 12 - 2);
}

// union of the interval sets selected in mask
inline std::vector<int> intervalsForMask (uint64_t mask)
{
    std::vector<int> out;
    const auto& t = chordTypes();
    for (int i = 0; i < (int) t.size(); ++i)
        if (mask & (uint64_t (1) << i))
            for (int v : t[(size_t) i].iv)
                out.push_back (v);
    std::sort (out.begin(), out.end());
    out.erase (std::unique (out.begin(), out.end()), out.end());
    return out;
}

inline std::string chordName (int root, uint64_t mask, uint64_t addMask = 0, uint64_t remMask = 0);
inline std::string chordNameImpl (int root, uint64_t mask)
{
    std::string s = noteName (root);
    bool first = true;
    const auto& t = chordTypes();
    for (int i = 0; i < (int) t.size(); ++i)
        if (mask & (uint64_t (1) << i))
        {
            s += first ? " " : " + ";
            s += t[(size_t) i].name;
            first = false;
        }
    return s;
}

enum Voicing { Close = 0, Spread = 1, BassPlus = 2 };

// Custom notes on the keyboard are stored as offsets from the root note
// (in the slot's octave), range -12..+51, one bit each.
constexpr int kOffsetMin = -12, kOffsetMax = 51;
inline bool offsetInRange (int o) { return o >= kOffsetMin && o <= kOffsetMax; }
inline uint64_t offsetBit (int o) { return uint64_t (1) << (o - kOffsetMin); }

inline int rootBase (int root, int octave) { return 60 + (octave - 3) * 12 + root; }

// Build the MIDI notes for a slot.
// octave uses Logic numbering: octave 3 puts C at MIDI 60.
// addMask / remMask: notes added or removed on the keyboard (offsets from the root).
inline std::vector<int> chordNotes (int root, uint64_t mask, int octave, int voicing, int inversion,
                                    uint64_t addMask = 0, uint64_t remMask = 0)
{
    std::vector<int> notes;
    if (root < 0 || (mask == 0 && addMask == 0)) return notes;
    const int base = rootBase (root, octave);
    for (int iv : intervalsForMask (mask))
        notes.push_back (base + iv);

    // inversions: move the lowest note up an octave, n times
    for (int k = 0; k < inversion && notes.size() > 1; ++k)
    {
        std::sort (notes.begin(), notes.end());
        int lo = notes.front();
        notes.erase (notes.begin());
        int up = lo + 12;
        while (std::find (notes.begin(), notes.end(), up) != notes.end()) up += 12;
        notes.push_back (up);
    }
    std::sort (notes.begin(), notes.end());

    if (voicing == Spread && notes.size() > 2)
    {
        // open voicing: lift every second voice (from the bottom) an octave
        for (size_t i = 1; i < notes.size(); i += 2) notes[i] += 12;
    }
    else if (voicing == BassPlus && ! notes.empty())
    {
        notes.push_back (base - 12); // root doubled an octave below
    }

    // keyboard edits
    if (remMask)
        notes.erase (std::remove_if (notes.begin(), notes.end(), [&] (int n) {
            const int o = n - base; return offsetInRange (o) && (remMask & offsetBit (o)); }), notes.end());
    for (int o = kOffsetMin; o <= kOffsetMax; ++o)
        if (addMask & offsetBit (o)) notes.push_back (base + o);

    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (int n) { return n < 0 || n > 127; }), notes.end());
    return notes;
}

inline int popcount64 (uint64_t v) { int c = 0; while (v) { v &= v - 1; ++c; } return c; }

inline std::string chordName (int root, uint64_t mask, uint64_t addMask, uint64_t remMask)
{
    if (root < 0 || (mask == 0 && addMask == 0)) return "REST";
    std::string s = mask ? chordNameImpl (root, mask) : std::string (noteName (root)) + " custom";
    const int a = popcount64 (addMask), r = popcount64 (remMask);
    if (a) s += "  +" + std::to_string (a);
    if (r) s += "  -" + std::to_string (r);
    return s;
}
} // namespace c8
