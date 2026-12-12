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
#include <algorithm>
#include <cmath>
#include <utility>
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
    int vel = 0;           // per-slot velocity, 1..127; 0 = follow the sequence
    int voicing = -1;      // per-slot voicing; -1 = follow the sequence
    int inversion = -1;    // per-slot inversion; -1 = follow the sequence
    bool isRest() const { return root < 0 || (mask == 0 && addMask == 0); }
    bool hasOverrides() const { return octShift != 0 || vel > 0 || voicing >= 0 || inversion >= 0; }
    void clearOverrides() { octShift = 0; vel = 0; voicing = -1; inversion = -1; }
    std::vector<int> notes (const struct Settings& s) const;
    int velocity (const struct Settings& s) const;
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
    std::atomic<int> vel[kCells];
    std::atomic<int> voicing[kCells];
    std::atomic<int> inversion[kCells];

    SharedPattern()
    {
        for (auto& o : octShift) o.store (0);
        for (auto& v : vel) v.store (0);
        for (auto& v : voicing) v.store (-1);
        for (auto& v : inversion) v.store (-1);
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
            p.cells[i].vel = vel[i].load(); p.cells[i].voicing = voicing[i].load(); p.cells[i].inversion = inversion[i].load();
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
            vel[i].store (p.cells[i].vel); voicing[i].store (p.cells[i].voicing); inversion[i].store (p.cells[i].inversion);
        }
    }
};

enum ScMode { ScOff = 0, ScGate = 1, ScPump = 2, ScTrigger = 3 };

struct Settings
{
    int octave = 3;      // Logic numbering, 3 => C3 = MIDI 60
    int velocity = 100;
    int voicing = Close;
    int inversion = 0;
    int channel = 1;

    // sidechain
    int scMode = ScOff;
    double scRate = 1.0;     // grid length in quarter notes (gate and pump)
    double scGate = 0.5;     // gate: fraction of each step that sounds
    double scDepth = 0.8;    // pump: how far the CC dips (0..1)
    double scRelease = 0.6;  // pump: fraction of each step taken to swell back
    int scCC = 11;           // pump: controller number (11 expression, 7 volume)
    int stoppedCell = 0;     // trigger: slot used while the transport is stopped
};

// grid choices for the sidechain rate, slowest first, in quarter notes
inline const std::vector<std::pair<const char*, double>>& scRates()
{
    static const std::vector<std::pair<const char*, double>> r {
        { "1/4.", 1.5 }, { "1/4", 1.0 }, { "1/4T", 2.0 / 3.0 },
        { "1/8.", 0.75 }, { "1/8", 0.5 }, { "1/8T", 1.0 / 3.0 },
        { "1/16.", 0.375 }, { "1/16", 0.25 }, { "1/16T", 1.0 / 6.0 },
        { "1/32", 0.125 } };
    return r;
}

// pump envelope: full level, an instant dip at each grid step, then an eased swell back
inline int pumpValue (double phase, const Settings& s)
{
    const double rel = std::max (0.01, s.scRelease) * s.scRate;
    const double x = std::min (1.0, std::max (0.0, phase / rel));
    const double dip = std::min (1.0, std::max (0.0, s.scDepth)) * (1.0 - x) * (1.0 - x);
    return (int) std::lround (127.0 * (1.0 - dip));
}

inline std::vector<int> Cell::notes (const Settings& s) const
{
    return chordNotes (root, mask, s.octave + octShift, voicing >= 0 ? voicing : s.voicing,
                       inversion >= 0 ? inversion : s.inversion, addMask, remMask);
}

inline int Cell::velocity (const Settings& s) const { return vel > 0 ? vel : s.velocity; }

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
    int velocity;     // for a CC event: the controller value
    int channel;
    bool cc = false;  // true: a controller change (note = controller number)
};

// an incoming note used by the Trigger sidechain mode
struct TriggerEvent
{
    int sample;
    bool on;
    int note;
    int velocity;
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
        static const std::vector<TriggerEvent> none;
        process (p, s, t, none, out);
    }

    void process (const Pattern& p, const Settings& s, const Transport& t, const std::vector<TriggerEvent>& trig, std::vector<NoteEvent>& out)
    {
        out.clear();
        const double barLen = t.tsNum * 4.0 / std::max (1, t.tsDen);
        const double ppqPerSample = (t.bpm / 60.0) / t.sampleRate;
        const bool trigger = s.scMode == ScTrigger;
        if (! trigger) held = false;

        if (! t.playing || t.ppq < -1e-9)
        {
            if (wasPlaying) { allOff (0, out); held = false; }
            wasPlaying = false;
            currentCell = -1;
            gateOpen = false;
            resetPump (s, out);
            if (trigger)
                for (const auto& e : trig)
                    handleTrigger (e, e.sample, p.cells[std::max (0, std::min (kCells - 1, s.stoppedCell))], s, out);
            runPreview (s, t, out);
            return;
        }

        // transport started: stop any preview
        if (! previewNotes.empty()) { for (int n : previewNotes) out.push_back ({ 0, false, n, 0, previewChannel }); previewNotes.clear(); previewLeft = 0; }

        const double tol = std::max (0.01, ppqPerSample * 4.0);
        bool jump = ! wasPlaying || std::abs (t.ppq - expectedPpq) > tol;
        if (jump) lastGridIdx = -1;

        const bool gate = s.scMode == ScGate;
        const double rate = std::max (1.0 / 64.0, s.scRate);
        const double gateLen = std::min (1.0, std::max (0.02, s.scGate)) * rate;

        int samplePos = 0;
        double ppqNow = t.ppq;
        size_t ti = 0;
        int guard = 0;
        while (samplePos < t.numSamples && guard++ < 8192)
        {
            int cell; double next;
            locate (p, ppqNow, barLen, cell, next);

            const uint64_t h = hashCell (p.cells[cell], s);
            const bool changed = jump || cell != currentCell || h != currentHash;
            double nextEvent = next;

            if (trigger)
            {
                const bool firing = ti < trig.size() && trig[ti].sample <= samplePos && trig[ti].on;
                if (changed)
                {
                    allOff (samplePos, out);
                    if (held && ! firing) play (samplePos, p.cells[cell], s, heldVelocity, out);
                }
                // incoming notes at this position fire the chord of the slot under the playhead
                while (ti < trig.size() && trig[ti].sample <= samplePos)
                    handleTrigger (trig[ti++], samplePos, p.cells[cell], s, out);
            }
            else
            {
                bool open = true;
                long long idx = lastGridIdx;
                if (gate)
                {
                    idx = (long long) std::floor (ppqNow / rate);
                    double ph = ppqNow - (double) idx * rate;
                    if (rate - ph < 1e-7) { ++idx; ph = 0.0; }
                    open = ph < gateLen - 1e-7;
                    nextEvent = std::min (next, ppqNow - ph + (open ? gateLen : rate));
                }
                const bool newStep = gate && idx != lastGridIdx;
                if (changed || (open && (newStep || ! gateOpen)))
                {
                    allOff (samplePos, out);
                    if (open) play (samplePos, p.cells[cell], s, p.cells[cell].velocity (s), out);
                    gateOpen = open;
                }
                else if (! open && gateOpen)
                {
                    allOff (samplePos, out);
                    gateOpen = false;
                }
                lastGridIdx = idx;
            }
            currentCell = cell;
            currentHash = h;
            jump = false;

            const double samplesToNext = (nextEvent - ppqNow) / ppqPerSample;
            int step = std::max (1, (int) std::ceil (samplesToNext - 1e-6));
            if (trigger && ti < trig.size()) step = std::min (step, std::max (1, trig[ti].sample - samplePos));
            if (samplePos + step >= t.numSamples) break;
            samplePos += step;
            ppqNow = t.ppq + samplePos * ppqPerSample;
        }
        // safety net: never drop incoming notes
        while (trigger && ti < trig.size())
        {
            const auto& e = trig[ti++];
            int cell; double next;
            locate (p, t.ppq + e.sample * ppqPerSample, barLen, cell, next);
            handleTrigger (e, e.sample, p.cells[cell], s, out);
        }

        if (s.scMode == ScPump) runPump (s, t, ppqPerSample, out);
        else resetPump (s, out);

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

    void reset() { sounding.clear(); previewNotes.clear(); wasPlaying = false; currentCell = -1; previewLeft = 0; held = false; gateOpen = false; lastGridIdx = -1; lastCC = -1; lastCCNum = -1; }

private:
    static uint64_t hashCell (const Cell& c, const Settings& s)
    {
        uint64_t h = c.mask * 1315423911ull;
        h ^= c.addMask * 0x9E3779B97F4A7C15ull;
        h ^= c.remMask * 0xC2B2AE3D27D4EB4Full;
        h ^= static_cast<uint64_t> (c.octShift + 8) << 44u;
        h ^= (uint64_t) (c.vel + 1) * 0xD6E8FEB86659FD93ull;
        h ^= (uint64_t) (c.voicing + 2) << 38;
        h ^= (uint64_t) (c.inversion + 2) << 41;
        h ^= (uint64_t) (c.root + 2) * 2654435761ull;
        h ^= (uint64_t) (s.octave + 16) << 50;
        h ^= (uint64_t) (s.voicing + 1) << 56;
        h ^= (uint64_t) (s.inversion + 1) << 60;
        h ^= (uint64_t) (s.scMode + 1) * 0x94D049BB133111EBull;
        return h;
    }

    void allOff (int sample, std::vector<NoteEvent>& out)
    {
        for (int n : sounding) out.push_back ({ sample, false, n, 0, soundingChannel });
        sounding.clear();
    }

    void play (int sample, const Cell& c, const Settings& s, int velocity, std::vector<NoteEvent>& out)
    {
        soundingChannel = s.channel;
        if (c.isRest()) return;
        for (int n : c.notes (s))
        {
            out.push_back ({ sample, true, n, velocity, s.channel });
            sounding.push_back (n);
        }
    }

    // Trigger mode: a note-on fires the chord, its note-off releases it
    void handleTrigger (const TriggerEvent& e, int sample, const Cell& c, const Settings& s, std::vector<NoteEvent>& out)
    {
        if (e.on && e.velocity > 0)
        {
            allOff (sample, out);
            heldVelocity = std::max (1, std::min (127, e.velocity));
            play (sample, c, s, heldVelocity, out);
            held = true;
            heldNote = e.note;
        }
        else if (held && e.note == heldNote)
        {
            allOff (sample, out);
            held = false;
        }
    }

    void sendCC (int sample, int num, int value, int channel, std::vector<NoteEvent>& out)
    {
        NoteEvent e { sample, false, num, value, channel };
        e.cc = true;
        out.push_back (e);
    }

    void runPump (const Settings& s, const Transport& t, double ppqPerSample, std::vector<NoteEvent>& out)
    {
        if (lastCCNum >= 0 && lastCCNum != s.scCC && lastCC != 127) sendCC (0, lastCCNum, 127, ccChannel, out);
        if (lastCCNum != s.scCC) lastCC = -1;
        lastCCNum = s.scCC;
        ccChannel = s.channel;
        const double rate = std::max (1.0 / 64.0, s.scRate);
        for (int i = 0; i < t.numSamples; i += kPumpStep)
        {
            const double q = t.ppq + i * ppqPerSample;
            double ph = q - std::floor (q / rate) * rate;
            if (rate - ph < 1e-7) ph = 0.0;
            const int v = pumpValue (ph, s);
            if (v != lastCC) { sendCC (i, s.scCC, v, s.channel, out); lastCC = v; }
        }
    }

    // put the controller back to full level when the pump stops
    void resetPump (const Settings&, std::vector<NoteEvent>& out)
    {
        if (lastCCNum >= 0 && lastCC != 127 && lastCC != -1) sendCC (0, lastCCNum, 127, ccChannel, out);
        if (lastCCNum >= 0) lastCC = 127;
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
            for (int n : previewNotes) out.push_back ({ 0, true, n, pendingCell.velocity (s), previewChannel });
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
    static constexpr int kPumpStep = 32;   // pump CC resolution in samples
    bool gateOpen = false;
    long long lastGridIdx = -1;
    bool held = false;
    int heldNote = -1;
    int heldVelocity = 100;
    int lastCC = -1, lastCCNum = -1, ccChannel = 1;
    int previewChannel = 1;
    long previewLeft = 0;
};
} // namespace c8
