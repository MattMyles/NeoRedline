#pragma once
#include "SeqEngine.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <vector>

// Turns the notes of a MIDI file into a chord sequence (JUCE-free, so it can be unit-tested).
// Times are in quarter notes from the start of the file; the music is read as 4/4.
namespace c8
{
struct ImportNote { double start = 0, end = 0; int note = 60; int velocity = 100; };

struct ImportResult
{
    Pattern pattern;
    int bars = 0;           // 1..kMaxMeasures
    int slots = 0;          // slots that got a chord
    int notesUsed = 0;
    bool tooLong = false;   // the file runs past 8 bars: only the first 8 are used
};

namespace import_detail
{
struct Piece { int note; double overlap; int velocity; };

// the chord for one slot's notes, written into `cell`
inline void fillCell (Cell& cell, std::vector<Piece> pieces, const Settings& s)
{
    std::set<int> pitches;
    int velSum = 0;
    for (const auto& p : pieces) { pitches.insert (p.note); velSum += p.velocity; }
    if (pitches.empty()) return;
    const int low = *pitches.begin();
    const int root = ((low % 12) + 12) % 12;
    const int vel = (int) std::lround ((double) velSum / (double) pieces.size());

    // the slot's own octave shift, so the lowest note is the base note
    const int want = (low - rootBase (root, s.octave)) / 12;
    cell.octShift = std::max (-3, std::min (3, want));
    const int base = rootBase (root, s.octave + cell.octShift);

    cell.root = root;
    cell.mask = 0; cell.addMask = 0; cell.remMask = 0;

    // an exact chord type (root position) if there is one
    const auto& types = chordTypes();
    for (int i = 0; i < (int) types.size() && cell.mask == 0; ++i)
    {
        std::set<int> made;
        for (int iv : types[(size_t) i].iv) made.insert (base + iv);
        if (made == pitches) cell.mask = uint64_t (1) << i;
    }
    // otherwise the exact notes, as keyboard edits on the root
    if (cell.mask == 0)
        for (int n : pitches)
            if (offsetInRange (n - base)) cell.addMask |= offsetBit (n - base);

    // the sequence's voicing and inversion would change the notes: this slot keeps them as they are
    if (s.voicing != Close) cell.voicing = Close;
    if (s.inversion != 0) cell.inversion = 0;
    if (std::abs (vel - s.velocity) > 3) cell.vel = std::max (1, std::min (127, vel));
}
} // namespace import_detail

inline ImportResult importNotes (std::vector<ImportNote> notes, const Settings& s)
{
    using namespace import_detail;
    ImportResult r;
    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const ImportNote& n) { return n.note < 0 || n.note > 127 || n.end <= n.start; }), notes.end());
    if (notes.empty()) { r.bars = 1; return r; }

    double lastEnd = 0;
    for (const auto& n : notes) lastEnd = std::max (lastEnd, n.end);
    int bars = (int) std::ceil (lastEnd / 4.0 - 0.05);
    bars = std::max (1, bars);
    if (bars > kMaxMeasures) { bars = kMaxMeasures; r.tooLong = true; }
    r.bars = bars;
    r.pattern.numMeasures = bars;

    for (int m = 0; m < bars; ++m)
    {
        const double barStart = m * 4.0;

        // where do chords (two or more notes starting together) begin in this bar?
        std::set<int> onsets;
        std::vector<const ImportNote*> starts;
        for (const auto& n : notes) if (n.start >= barStart - 0.01 && n.start < barStart + 4.0 - 0.01) starts.push_back (&n);
        for (const auto* a : starts)
        {
            int together = 0;
            for (const auto* b : starts) if (std::abs (a->start - b->start) <= 0.125) ++together;
            if (together >= 2) onsets.insert (std::max (0, std::min (3, (int) std::lround (a->start - barStart))));
        }
        bool odd = false, third = false;
        for (int q : onsets) { if (q == 1 || q == 3) odd = true; if (q == 2) third = true; }
        const int division = odd ? 4 : (third ? 2 : 1);
        r.pattern.division[m] = division;

        const int step = 4 / division;
        for (int sl = 0; sl < division; ++sl)
        {
            const double w0 = barStart + sl * step, w1 = w0 + step;
            std::vector<Piece> pieces;
            for (const auto& n : notes)
            {
                const double ov = std::min (n.end, w1) - std::max (n.start, w0);
                if (ov >= std::min (0.25 * step, 0.5) - 1e-9) pieces.push_back ({ n.note, ov, n.velocity });
            }
            if (pieces.empty()) continue;
            Cell& c = r.pattern.cells[m * 4 + sl * step];
            fillCell (c, pieces, s);
            if (c.root >= 0) { ++r.slots; r.notesUsed += (int) pieces.size(); }
        }
    }
    return r;
}
} // namespace c8
