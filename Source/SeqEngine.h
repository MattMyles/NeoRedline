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
    // transition INTO this slot (from the slot before it; for the first slot, from the end of the loop)
    int trType = 0;        // TrCut, TrGlitch, TrSlide, TrFade, TrStrum, TrTapeStop
    int trLen = 4;         // length in 16th notes (1..16), before the boundary (fade also after it)
    int trA = -1;          // type setting A (-1 = that type's default)
    int trB = -1;          // type setting B
    int trC = -1;          // curve (TrCurve) of SLIDE, TAPE STOP and FADE; -1 = that type's default
    int trD = -1000;       // SLIDE: semitones to travel; kSlideAuto (-1000) = glide to the next chord's root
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

    // the slot that plays just before `cell`, wrapping around the loop
    int previousCell (int cell) const
    {
        const int nm = std::max (1, std::min (kMaxMeasures, numMeasures));
        int m = std::max (0, std::min (nm - 1, cell / 4));
        const int sub = cell % 4, step = quarterStep (division[m]);
        if (sub >= step) return m * 4 + sub - step;
        m = (m + nm - 1) % nm;
        return cellFor (m, 3);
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
    std::atomic<int> trType[kCells], trLen[kCells], trA[kCells], trB[kCells], trC[kCells], trD[kCells];

    SharedPattern()
    {
        for (int i = 0; i < kCells; ++i) { trType[i].store (0); trLen[i].store (4); trA[i].store (-1); trB[i].store (-1); trC[i].store (-1); trD[i].store (-1000); }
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
            p.cells[i].trType = trType[i].load(); p.cells[i].trLen = trLen[i].load(); p.cells[i].trA = trA[i].load(); p.cells[i].trB = trB[i].load();
            p.cells[i].trC = trC[i].load(); p.cells[i].trD = trD[i].load();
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
            trType[i].store (p.cells[i].trType); trLen[i].store (p.cells[i].trLen); trA[i].store (p.cells[i].trA); trB[i].store (p.cells[i].trB);
            trC[i].store (p.cells[i].trC); trD[i].store (p.cells[i].trD);
        }
    }
};

enum ScMode { ScOff = 0, ScGate = 1, ScPump = 2, ScTrigger = 3, ScArp = 4 };
enum ArpPattern { ArpUp = 0, ArpDown, ArpUpDown, ArpRandom, ArpNumPatterns };

// MIX (wet/dry, 0..100): 50 = both full; towards 0 the chords fade out, towards 100 the incoming notes do
inline double mixDry (int mix) { return std::min (1.0, std::max (0.0, 2.0 * (100 - mix) / 100.0)); }
inline double mixWet (int mix) { return std::min (1.0, std::max (0.0, 2.0 * mix / 100.0)); }
// scale a note-on velocity; 0 means "don't send it"
inline int scaleVelocity (int v, double f) { return f <= 0.0 ? 0 : std::max (1, std::min (127, (int) std::lround (v * f))); }

// transitions between slots
enum TrType { TrCut = 0, TrGlitch, TrSlide, TrFade, TrStrum, TrTapeStop, TrNumTypes };
inline const char* trName (int t)
{
    static const char* n[] = { "CUT", "GLITCH", "SLIDE", "FADE", "STRUM", "TAPE STOP" };
    return n[std::max (0, std::min (TrNumTypes - 1, t))];
}
// glitch stutter rates in quarter notes: 1/16, 1/32, 1/64, 1/16T, 1/32T
inline double trGlitchRate (int a) { static const double r[] = { 0.25, 0.125, 0.0625, 1.0 / 6.0, 1.0 / 12.0 }; return r[std::max (0, std::min (4, a < 0 ? 1 : a))]; }
inline const char* trGlitchRateName (int a) { static const char* r[] = { "1/16", "1/32", "1/64", "1/16T", "1/32T" }; return r[std::max (0, std::min (4, a < 0 ? 1 : a))]; }
// pitch-bend range of the instrument (semitones); set it to match the synth
inline int trBendRange (int a) { static const int r[] = { 2, 12, 24 }; return r[std::max (0, std::min (2, a < 0 ? 0 : a))]; }

// how a glide, a dive or a fade travels from start to finish: all run 0 -> 1 and never go backwards
enum TrCurve { CurveLinear = 0, CurveSmooth, CurveSharp, CurveEarly, CurveLate, CurveDive, CurveCount };
constexpr int kSlideAuto = -1000;   // Cell::trD: glide to the next chord's root
inline const char* trCurveName (int c)
{
    static const char* n[] = { "LINEAR", "SMOOTH", "SHARP", "EARLY", "LATE", "DIVE" };
    return n[std::max (0, std::min (CurveCount - 1, c))];
}
inline double trCurve (int curve, double x)
{
    x = std::min (1.0, std::max (0.0, x));
    switch (curve)
    {
        case CurveSmooth: return x * x * (3.0 - 2.0 * x);                                       // eases in and out
        case CurveSharp:  { const double a = x * x * x * x, b = (1.0 - x) * (1.0 - x) * (1.0 - x) * (1.0 - x); return a / (a + b); }   // holds, then snaps
        case CurveEarly:  return 1.0 - (1.0 - x) * (1.0 - x) * (1.0 - x);                       // moves first, then settles
        case CurveLate:   return x * x * x;                                                      // waits, then rushes
        case CurveDive:   return x * x;                                                          // a tape slowing down
        default:          return x;
    }
}
// the curve a transition uses when none is chosen: unchanged from before for TAPE STOP and FADE
inline int trDefaultCurve (int type) { return type == TrSlide ? CurveSmooth : type == TrTapeStop ? CurveDive : CurveLinear; }
inline int trCurveOf (int type, int c) { return c < 0 || c >= CurveCount ? trDefaultCurve (type) : c; }
inline int trFadeDepth (int a) { return a < 0 ? 80 : std::max (10, std::min (100, a)); }     // percent
inline int trStrumMs (int a)   { return a < 0 ? 40 : std::max (10, std::min (200, a)); }     // ms between notes
inline bool trStrumDown (int b) { return b == 1; }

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
    int arpPattern = ArpUp;  // arpeggiator: order of the notes (scMode == ScArp; rate and gate come from scRate / scGate)
    int arpOctaves = 1;      // arpeggiator: 1..3 octaves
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
    bool recording = false;  // host is recording (used by the plugin, not the engine)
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
    bool bend = false; // true: pitch bend, value 0..16383 in velocity (8192 = centre)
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
    static void locate (const Pattern& p, double ppq, double barLen, int& cellOut, double& nextBoundaryOut, double* slotLenOut = nullptr)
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
        if (slotLenOut) *slotLenOut = slotLen;
    }

    // the transition window before the boundary at `next` (into nextCell); returns its start (or next if none)
    static double windowStart (const Pattern& p, int nextCell, double next, double slotLen)
    {
        const auto& c = p.cells[nextCell];
        if (c.trType == TrCut || c.trType == TrStrum) return next;
        return next - std::min (slotLen, std::max (1, std::min (16, c.trLen)) * 0.25);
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
            pendingStrum.clear();
            resetPump (s, out);
            if (lastBend != 8192 && lastBend != -1) sendBend (0, 8192, ccChannel, out);
            if (trigger)
                for (const auto& e : trig)
                    handleTrigger (e, e.sample, p.cells[std::max (0, std::min (kCells - 1, s.stoppedCell))], s, out);
            runPreview (s, t, out);
            return;
        }

        // Playback owns the output. Release the current audition and discard any queued one.
        stopPreview (0, out);
        pendingPreview = false;

        const double tol = std::max (0.01, ppqPerSample * 4.0);
        bool jump = ! wasPlaying || std::abs (t.ppq - expectedPpq) > tol;
        if (jump) lastGridIdx = -1;

        const bool gate = s.scMode == ScGate;
        const bool arp = s.scMode == ScArp;
        const double rate = std::max (1.0 / 64.0, s.scRate);
        const double gateLen = std::min (1.0, std::max (0.02, s.scGate)) * rate;

        // strummed notes still to come from the previous block
        flushStrum (t.numSamples, s, out);

        int samplePos = 0;
        double ppqNow = t.ppq;
        size_t ti = 0;
        int guard = 0;
        while (samplePos < t.numSamples && guard++ < 8192)
        {
            int cell; double next, slotLen;
            locate (p, ppqNow, barLen, cell, next, &slotLen);
            int nextCell; double dummy;
            locate (p, next + 1e-6, barLen, nextCell, dummy);
            const double wStart = trigger ? next : windowStart (p, nextCell, next, slotLen);
            const bool glitching = ! trigger && ! arp && p.cells[nextCell].trType == TrGlitch && ppqNow >= wStart - 1e-7;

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
                if (gate || glitching || arp)
                {
                    // GLITCH: inside its window, stutter on its own grid (50% gate) anchored to the window start
                    // ARP: one note per step, the steps counted from the start of the slot
                    const double r  = glitching ? trGlitchRate (p.cells[nextCell].trA) : rate;
                    const double gl = glitching ? r * 0.5 : gateLen;
                    const double anchor = glitching ? wStart : (arp ? next - slotLen : 0.0);
                    idx = (long long) std::floor ((ppqNow - anchor) / r);
                    double ph = (ppqNow - anchor) - (double) idx * r;
                    if (r - ph < 1e-7) { ++idx; ph = 0.0; }
                    open = ph < gl - 1e-7;
                    nextEvent = std::min (next, ppqNow - ph + (open ? gl : r));
                    if (glitching) idx += 1000000000LL;     // its own step numbers, so the window start retriggers
                }
                if (! glitching && ! arp && p.cells[nextCell].trType == TrGlitch) nextEvent = std::min (nextEvent, wStart);
                const bool newStep = (gate || glitching || arp) && idx != lastGridIdx;
                if (changed || (open && (newStep || ! gateOpen)))
                {
                    allOff (samplePos, out);
                    if (cell != currentCell && lastBend != 8192 && lastBend != -1) sendBend (samplePos, 8192, s.channel, out);
                    if (open)
                    {
                        const auto& c = p.cells[cell];
                        if (arp) playArp (samplePos, c, s, c.velocity (s), cell, h, idx, out);
                        else if (cell != currentCell && c.trType == TrStrum)
                            strum (samplePos, t.numSamples, t.sampleRate, c, s, out);
                        else play (samplePos, c, s, c.velocity (s), out);
                    }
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

        if (! trigger) runShapes (p, s, t, barLen, ppqPerSample, out);   // pump + fade / tape stop + slide
        else if (s.scMode == ScPump) runPump (s, t, ppqPerSample, out);
        else resetPump (s, out);

        expectedPpq = t.ppq + t.numSamples * ppqPerSample;
        wasPlaying = true;
    }

    // audition a chord while the transport is stopped
    void requestPreview (const Cell& c, double seconds)
    {
        pendingCell = c; pendingNote = -1; pendingSeconds = seconds; pendingPreview = true;
    }

    void requestNotePreview (int note, double seconds)
    {
        pendingCell = {}; pendingNote = note; pendingSeconds = seconds; pendingPreview = true;
    }

    int playingCell() const { return wasPlaying ? currentCell : -1; }
    const std::vector<int>& soundingNotes() const { return sounding; }

    // The order an arpeggio plays a chord's notes in, one full cycle (the Random pattern picks from the whole range).
    static std::vector<int> arpCycle (std::vector<int> notes, int pattern, int octaves)
    {
        std::sort (notes.begin(), notes.end());
        notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
        std::vector<int> up;
        for (int o = 0; o < std::max (1, std::min (3, octaves)); ++o)
            for (int n : notes) if (n + 12 * o <= 127) up.push_back (n + 12 * o);
        if (up.empty() || pattern == ArpUp || pattern == ArpRandom) return up;
        std::vector<int> down (up.rbegin(), up.rend());
        if (pattern == ArpDown) return down;
        const size_t n = up.size();
        for (size_t i = 1; i + 1 < n; ++i) up.push_back (down[i]);   // up, then back down without repeating the ends
        return up;
    }

    void reset() { arpCell = -1; sounding.clear(); previewCount = 0; pendingPreview = false; wasPlaying = false; currentCell = -1; previewLeft = 0; held = false; gateOpen = false; lastGridIdx = -1; lastCC = -1; lastCCNum = -1; lastBend = -1; pendingStrum.clear(); }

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

    // ARP: the note for this step. The cycle is rebuilt only when the slot, chord or arp settings change.
    void playArp (int sample, const Cell& c, const Settings& s, int velocity, int cell, uint64_t cellHash, long long step, std::vector<NoteEvent>& out)
    {
        soundingChannel = s.channel;
        if (c.isRest()) return;
        const uint64_t key = cellHash ^ ((uint64_t) (s.arpPattern + 1) << 20) ^ ((uint64_t) s.arpOctaves << 28);
        if (cell != arpCell || key != arpKey)
        {
            arpNotes = arpCycle (c.notes (s), s.arpPattern, s.arpOctaves);
            arpCell = cell; arpKey = key;
        }
        if (arpNotes.empty()) return;
        const size_t n = arpNotes.size();
        size_t i = (size_t) (step < 0 ? 0 : step) % n;
        if (s.arpPattern == ArpRandom)
        {
            uint64_t x = ((uint64_t) step + 1) * 0x9E3779B97F4A7C15ull ^ ((uint64_t) cell + 1) * 0xC2B2AE3D27D4EB4Full;
            x ^= x >> 31; x *= 0xD6E8FEB86659FD93ull; x ^= x >> 29;
            i = (size_t) (x % n);
        }
        const int note = arpNotes[i];
        out.push_back ({ sample, true, note, velocity, s.channel });
        sounding.push_back (note);
    }

    void allOff (int sample, std::vector<NoteEvent>& out)
    {
        pendingStrum.clear();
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

    // STRUM: note k starts k * speed ms after the first (low to high, or high to low)
    void strum (int sample, int numSamples, double sampleRate, const Cell& c, const Settings& s, std::vector<NoteEvent>& out)
    {
        soundingChannel = s.channel;
        if (c.isRest()) return;
        auto notes = c.notes (s);
        if (trStrumDown (c.trB)) std::reverse (notes.begin(), notes.end());
        const long gap = (long) std::lround (trStrumMs (c.trA) * 0.001 * sampleRate);
        const int vel = c.velocity (s);
        for (size_t k = 0; k < notes.size(); ++k)
        {
            const long at = sample + (long) k * gap;
            if (at < numSamples) { out.push_back ({ (int) at, true, notes[k], vel, s.channel }); sounding.push_back (notes[k]); }
            else pendingStrum.push_back ({ at - numSamples, notes[k], vel });
        }
    }
    void flushStrum (int numSamples, const Settings& s, std::vector<NoteEvent>& out)
    {
        std::vector<PendingNote> keep;
        for (auto& pn : pendingStrum)
        {
            if (pn.at < numSamples) { out.push_back ({ (int) pn.at, true, pn.note, pn.vel, soundingChannel }); sounding.push_back (pn.note); }
            else keep.push_back ({ pn.at - numSamples, pn.note, pn.vel });
        }
        pendingStrum.swap (keep);
        (void) s;
    }

    void sendBend (int sample, int value, int channel, std::vector<NoteEvent>& out)
    {
        NoteEvent e { sample, false, 0, value, channel };
        e.bend = true;
        out.push_back (e);
        lastBend = value;
    }

    // expression (0..1) and pitch bend (semitones) shaped by transitions at a position
    void shapeAt (const Pattern& p, double ppq, double barLen, double& expr, double& semis, int& range) const
    {
        expr = 1.0; semis = 0.0; range = 2;
        int cell; double next, slotLen;
        locate (p, ppq, barLen, cell, next, &slotLen);
        int nextCell; double dummy;
        locate (p, next + 1e-6, barLen, nextCell, dummy);
        const auto& out = p.cells[nextCell];   // transition leaving this slot
        const auto& in  = p.cells[cell];       // transition that brought us into this slot
        const double w0 = windowStart (p, nextCell, next, slotLen);
        if (ppq >= w0 - 1e-9 && next > w0)
        {
            const double x = std::min (1.0, std::max (0.0, (ppq - w0) / (next - w0)));   // 0 -> 1 across the window
            if (out.trType == TrFade) expr *= 1.0 - trCurve (trCurveOf (TrFade, out.trC), x) * trFadeDepth (out.trA) / 100.0;
            if (out.trType == TrTapeStop)
            {
                range = trBendRange (out.trA);
                const double k = trCurve (trCurveOf (TrTapeStop, out.trC), x);   // by default pitch and volume dive faster at the end
                expr *= 1.0 - k;
                semis = -std::min (12, range) * k;
            }
            if (out.trType == TrSlide && ! in.isRest())
            {
                range = trBendRange (out.trA);
                double target = 0.0;
                if (out.trD != kSlideAuto)
                    target = std::max (-range, std::min (range, out.trD));         // a fixed number of semitones
                else if (! out.isRest())
                {
                    int iv = ((out.root - in.root) % 12 + 12) % 12;                // nearest way to the next root
                    if (iv > 6) iv -= 12;
                    target = std::max (-range, std::min (range, iv));
                }
                semis = target * trCurve (trCurveOf (TrSlide, out.trC), x);
            }
        }
        // FADE also brings the next slot back in over the same length
        if (in.trType == TrFade)
        {
            const double start = next - slotLen;
            const double len = std::min (slotLen, std::max (1, std::min (16, in.trLen)) * 0.25);
            if (ppq < start + len)
            {
                const double x = std::min (1.0, std::max (0.0, (ppq - start) / len));
                expr *= 1.0 - (1.0 - trCurve (trCurveOf (TrFade, in.trC), x)) * trFadeDepth (in.trA) / 100.0;
            }
        }
    }

    static bool hasShapes (const Pattern& p)
    {
        for (int i = 0; i < kCells; ++i)
        {
            const int t = p.cells[i].trType;
            if (t == TrFade || t == TrTapeStop || t == TrSlide) return true;
        }
        return false;
    }

    // one pass per block for the controller (pump x fade/tape stop) and pitch bend (slide/tape stop)
    void runShapes (const Pattern& p, const Settings& s, const Transport& t, double barLen, double ppqPerSample, std::vector<NoteEvent>& out)
    {
        const bool pump = s.scMode == ScPump;
        if (! pump && ! hasShapes (p))
        {
            resetPump (s, out);
            if (lastBend != 8192 && lastBend != -1) sendBend (0, 8192, s.channel, out);
            return;
        }
        const int ccNum = pump ? s.scCC : 11;
        if (lastCCNum >= 0 && lastCCNum != ccNum && lastCC != 127) sendCC (0, lastCCNum, 127, ccChannel, out);
        if (lastCCNum != ccNum) lastCC = -1;
        lastCCNum = ccNum;
        ccChannel = s.channel;
        const double rate = std::max (1.0 / 64.0, s.scRate);
        for (int i = 0; i < t.numSamples; i += kPumpStep)
        {
            const double q = t.ppq + i * ppqPerSample;
            double expr, semis; int range;
            shapeAt (p, q, barLen, expr, semis, range);
            double level = 127.0 * expr;
            if (pump)
            {
                double ph = q - std::floor (q / rate) * rate;
                if (rate - ph < 1e-7) ph = 0.0;
                level = pumpValue (ph, s) * expr;
            }
            const int v = (int) std::lround (std::max (0.0, std::min (127.0, level)));
            if (v != lastCC) { sendCC (i, ccNum, v, s.channel, out); lastCC = v; }
            const int b = std::max (0, std::min (16383, (int) std::lround (8192.0 + semis / std::max (1, range) * 8191.0)));
            if (b != lastBend) sendBend (i, b, s.channel, out);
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

    void stopPreview (int sample, std::vector<NoteEvent>& out)
    {
        for (int i = 0; i < previewCount; ++i) out.push_back ({ sample, false, previewNotes[i], 0, previewChannel });
        previewCount = 0;
        previewLeft = 0;
    }

    void runPreview (const Settings& s, const Transport& t, std::vector<NoteEvent>& out)
    {
        if (pendingPreview)
        {
            pendingPreview = false;
            stopPreview (0, out);
            if (pendingNote >= 0 && pendingNote < 128)
                previewNotes[previewCount++] = pendingNote;
            else
            {
                const auto notes = pendingCell.notes (s);
                std::copy (notes.begin(), notes.end(), previewNotes);
                previewCount = (int) notes.size();
            }
            previewChannel = s.channel;
            const int vel = pendingCell.velocity (s);
            for (int i = 0; i < previewCount; ++i) out.push_back ({ 0, true, previewNotes[i], vel, previewChannel });
            previewLeft = (long) (pendingSeconds * t.sampleRate);
        }
        if (previewCount > 0)
        {
            if (previewLeft < t.numSamples)
                stopPreview ((int) std::max (0L, previewLeft), out);
            else previewLeft -= t.numSamples;
        }
    }

    std::vector<int> sounding;
    std::vector<int> arpNotes;
    int arpCell = -1;
    uint64_t arpKey = 0;
    int soundingChannel = 1;
    bool wasPlaying = false;
    int currentCell = -1;
    uint64_t currentHash = 0;
    double expectedPpq = 0.0;

    bool pendingPreview = false;
    Cell pendingCell;
    int pendingNote = -1;
    double pendingSeconds = 0.6;
    int previewNotes[128] {};
    int previewCount = 0;
    static constexpr int kPumpStep = 32;   // pump CC resolution in samples
    bool gateOpen = false;
    long long lastGridIdx = -1;
    bool held = false;
    int heldNote = -1;
    int heldVelocity = 100;
    int lastCC = -1, lastCCNum = -1, ccChannel = 1;
    int lastBend = -1;
    struct PendingNote { long at; int note; int vel; };
    std::vector<PendingNote> pendingStrum;
    int previewChannel = 1;
    long previewLeft = 0;
};
} // namespace c8
