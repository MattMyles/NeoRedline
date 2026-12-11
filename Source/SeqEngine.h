#pragma once
// NEO // REDLINE — sequencing engine (no JUCE dependency, unit-tested).
//
// Model: up to 8 measures. Each measure is split into 1, 2 or 4 equal slots.
// Cells are addressed by quarter-of-a-measure: cell = measure*4 + quarter.
//   division 1 -> uses cell q=0
//   division 2 -> uses cells q=0, q=2
//   division 4 -> uses cells q=0..3
// Each cell holds a root (0-11, -1 = rest) and a bitmask of chord types.

#include "ChordTable.h"
#include <atomic>
#include <cmath>
#include <vector>

namespace c8
{
constexpr int kMaxMeasures = 8;
constexpr int kCells = kMaxMeasures * 4;

struct Cell
{
    int root = -1;
    uint64_t mask = 0;     // stacked chord types
    uint64_t addMask = 0;  // notes added on the keyboard (offsets from root)
    uint64_t remMask = 0;  // chord tones removed on the keyboard
    int octShift = 0;      // per-slot octave shift, -3..+3, added to the global octave
    bool isRest() const { return root < 0 || (mask == 0 && addMask == 0); }
    std::vector<int> notes (const struct Settings& s) const;
};

struct Pattern
{
    int numMeasures = 4;
    int division[kMaxMeasures] = { 1, 1, 1, 1, 1, 1, 1, 1 };
    Cell cells[kCells];

    static int quarterStep (int division) { return 4 / division; } // 1->4, 2->2, 4->1

    // which cell a (measure, quarter) position plays
    int cellFor (int measure, int quarter) const
    {
        const int step = quarterStep (division[measure]);
        return measure * 4 + (quarter / step) * step;
    }
};

// Lock-free shared copy of the pattern: the UI writes, the audio thread reads.
struct SharedPattern
{
    std::atomic<int> numMeasures { 4 };
    std::atomic<int> division[kMaxMeasures];
    std::atomic<int> root[kCells];
    std::atomic<uint64_t> mask[kCells];
    std::atomic<uint64_t> addMask[kCells];
    std::atomic<uint64_t> remMask[kCells];
    std::atomic<int> octShift[kCells];

    SharedPattern()
    {
        for (auto& o : octShift) o.store (0);
        for (auto& d : division) d.store (1);
        for (auto& r : root) r.store (-1);
        for (auto& m : mask) m.store (0);
        for (auto& m : addMask) m.store (0);
        for (auto& m : remMask) m.store (0);
    }

    Pattern read() const
    {
        Pattern p;
        p.numMeasures = numMeasures.load();
        for (int i = 0; i < kMaxMeasures; ++i) p.division[i] = division[i].load();
        for (int i = 0; i < kCells; ++i)
        {
            p.cells[i].root = root[i].load(); p.cells[i].mask = mask[i].load();
            p.cells[i].addMask = addMask[i].load(); p.cells[i].remMask = remMask[i].load();
            p.cells[i].octShift = octShift[i].load();
        }
        return p;
    }

    void write (const Pattern& p)
    {
        numMeasures.store (p.numMeasures);
        for (int i = 0; i < kMaxMeasures; ++i) division[i].store (p.division[i]);
        for (int i = 0; i < kCells; ++i)
        {
            root[i].store (p.cells[i].root); mask[i].store (p.cells[i].mask);
            addMask[i].store (p.cells[i].addMask); remMask[i].store (p.cells[i].remMask);
            octShift[i].store (p.cells[i].octShift);
        }
    }
};

struct Settings
{
    int octave = 3;      // Logic numbering, 3 => C3 = MIDI 60
    int velocity = 100;
    int voicing = Close;
    int inversion = 0;
    int channel = 1;
};

inline std::vector<int> Cell::notes (const Settings& s) const
{
    return chordNotes (root, mask, s.octave + octShift, s.voicing, s.inversion, addMask, remMask);
}

struct Transport
{
    bool playing = false;
    double ppq = 0.0;        // position at block start, in quarter notes
    double bpm = 120.0;
    double sampleRate = 44100.0;
    int numSamples = 512;
    int tsNum = 4, tsDen = 4;
};

struct NoteEvent
{
    int sample;
    bool on;
    int note;
    int velocity;
    int channel;
};

class Engine
{
public:
    // Where is ppq inside the loop? Returns the cell index and the absolute ppq of the next slot boundary.
    static void locate (const Pattern& p, double ppq, double barLen, int& cellOut, double& nextBoundaryOut)
    {
        const int nm = std::max (1, std::min (kMaxMeasures, p.numMeasures));
        const double loopLen = barLen * nm;
        double pos = std::fmod (ppq, loopLen);
        if (pos < 0) pos += loopLen;
        int m = (int) std::floor (pos / barLen + 1e-9);
        if (m >= nm) m = nm - 1;
        const double within = pos - m * barLen;
        const int div = p.division[m];
        const double slotLen = barLen / div;
        int sub = (int) std::floor (within / slotLen + 1e-9);
        if (sub >= div) sub = div - 1;
        cellOut = m * 4 + sub * (4 / div);
        nextBoundaryOut = ppq + ((sub + 1) * slotLen - within);
    }

    void process (const Pattern& p, const Settings& s, const Transport& t, std::vector<NoteEvent>& out)
    {
        out.clear();
        const double barLen = t.tsNum * 4.0 / std::max (1, t.tsDen);
        const double ppqPerSample = (t.bpm / 60.0) / t.sampleRate;

        if (! t.playing || t.ppq < -1e-9)
        {
            if (wasPlaying) allOff (0, out);
            wasPlaying = false;
            currentCell = -1;
            runPreview (s, t, out);
            return;
        }

        // transport started: stop any preview
        if (! previewNotes.empty()) { for (int n : previewNotes) out.push_back ({ 0, false, n, 0, previewChannel }); previewNotes.clear(); previewLeft = 0; }

        const double tol = std::max (0.01, ppqPerSample * 4.0);
        bool jump = ! wasPlaying || std::abs (t.ppq - expectedPpq) > tol;

        int samplePos = 0;
        double ppqNow = t.ppq;
        int guard = 0;
        while (samplePos < t.numSamples && guard++ < 4096)
        {
            int cell; double next;
            locate (p, ppqNow, barLen, cell, next);
            const uint64_t h = hashCell (p.cells[cell], s);
            if (jump || cell != currentCell || h != currentHash)
            {
                allOff (samplePos, out);
                const Cell& c = p.cells[cell];
                if (! c.isRest())
                    for (int n : c.notes (s))
                    {
                        out.push_back ({ samplePos, true, n, s.velocity, s.channel });
                        sounding.push_back (n);
                    }
                soundingChannel = s.channel;
                currentCell = cell;
                currentHash = h;
                jump = false;
            }
            const double samplesToNext = (next - ppqNow) / ppqPerSample;
            const int step = std::max (1, (int) std::ceil (samplesToNext - 1e-6));
            if (samplePos + step >= t.numSamples) break;
            samplePos += step;
            ppqNow = t.ppq + samplePos * ppqPerSample;
        }
        expectedPpq = t.ppq + t.numSamples * ppqPerSample;
        wasPlaying = true;
    }

    // audition a chord while the transport is stopped
    void requestPreview (const Cell& c, double seconds)
    {
        pendingCell = c; pendingSeconds = seconds; pendingPreview = true;
    }

    // stop a held preview (e.g. when the space bar is released)
    void releasePreview() { pendingRelease = true; }

    int playingCell() const { return wasPlaying ? currentCell : -1; }
    const std::vector<int>& soundingNotes() const { return sounding; }

    void reset() { sounding.clear(); previewNotes.clear(); wasPlaying = false; currentCell = -1; previewLeft = 0; }

private:
    static uint64_t hashCell (const Cell& c, const Settings& s)
    {
        uint64_t h = c.mask * 1315423911ull;
        h ^= c.addMask * 0x9E3779B97F4A7C15ull;
        h ^= c.remMask * 0xC2B2AE3D27D4EB4Full;
        h ^= static_cast<uint64_t> (c.octShift + 8) << 44u;
        h ^= (uint64_t) (c.root + 2) * 2654435761ull;
        h ^= (uint64_t) (s.octave + 16) << 50;
        h ^= (uint64_t) (s.voicing + 1) << 56;
        h ^= (uint64_t) (s.inversion + 1) << 60;
        return h;
    }

    void allOff (int sample, std::vector<NoteEvent>& out)
    {
        for (int n : sounding) out.push_back ({ sample, false, n, 0, soundingChannel });
        sounding.clear();
    }

    void runPreview (const Settings& s, const Transport& t, std::vector<NoteEvent>& out)
    {
        if (pendingRelease)
        {
            pendingRelease = false;
            if (! pendingPreview)
            {
                for (int n : previewNotes) out.push_back ({ 0, false, n, 0, previewChannel });
                previewNotes.clear();
                previewLeft = 0;
            }
        }
        if (pendingPreview)
        {
            pendingPreview = false;
            for (int n : previewNotes) out.push_back ({ 0, false, n, 0, previewChannel });
            previewNotes = pendingCell.notes (s);
            previewChannel = s.channel;
            for (int n : previewNotes) out.push_back ({ 0, true, n, s.velocity, previewChannel });
            previewLeft = (long) (pendingSeconds * t.sampleRate);
        }
        if (! previewNotes.empty())
        {
            if (previewLeft < t.numSamples)
            {
                const int at = (int) std::max (0L, previewLeft);
                for (int n : previewNotes) out.push_back ({ at, false, n, 0, previewChannel });
                previewNotes.clear();
                previewLeft = 0;
            }
            else previewLeft -= t.numSamples;
        }
    }

    std::vector<int> sounding;
    int soundingChannel = 1;
    bool wasPlaying = false;
    int currentCell = -1;
    uint64_t currentHash = 0;
    double expectedPpq = 0.0;

    bool pendingPreview = false;
    bool pendingRelease = false;
    Cell pendingCell;
    double pendingSeconds = 0.6;
    std::vector<int> previewNotes;
    int previewChannel = 1;
    long previewLeft = 0;
};
} // namespace c8
