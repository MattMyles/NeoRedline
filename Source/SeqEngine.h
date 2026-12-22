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
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace c8
{
constexpr int kMaxMeasures = 8;
constexpr int kCells = kMaxMeasures * 4;
constexpr int kLayers = 4;   // chord layers that play together, each with its own Pattern

// transitions between slots; a change from one slot to the next can carry several of these at once
enum TrType { TrCut = 0, TrGlitch, TrSlide, TrFade, TrStrum, TrTapeStop, TrNumTypes };
inline const char* trName (int t)
{
    static const char* n[] = { "CUT", "GLITCH", "SLIDE", "FADE", "STRUM", "TAPE STOP" };
    return n[std::max (0, std::min (TrNumTypes - 1, t))];
}
constexpr int kSlideAuto = -1000;   // TrSet::d: glide to the next chord's root

// the settings of one transition effect
struct TrSet
{
    int len = 4;           // length in 16th notes (1..16), before the boundary (fade also after it)
    int a = -1;            // type setting A (-1 = that type's default)
    int b = -1;            // type setting B
    int c = -1;            // curve (TrCurve) of SLIDE, TAPE STOP and FADE; -1 = that type's default
    int d = kSlideAuto;    // SLIDE: semitones to travel; kSlideAuto = glide to the next chord's root
    bool operator== (const TrSet& o) const { return len == o.len && a == o.a && b == o.b && c == o.c && d == o.d; }
};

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
    // the transitions INTO this slot (from the slot before it; for the first slot, from the end of the loop). Any number of
    // effects can be on at once: bit t of trMask says whether TrGlitch, TrSlide, TrFade, TrStrum or TrTapeStop (t) is on,
    // and tr[t] holds that effect's settings. No bits set = a plain cut.
    int trMask = 0;
    TrSet tr[TrNumTypes];
    bool hasTr (int type) const { return type > 0 && type < TrNumTypes && ((trMask >> type) & 1) != 0; }
    bool hasAnyTr() const { return trMask != 0; }
    int numTr() const { int n = 0; for (int t = 1; t < TrNumTypes; ++t) n += hasTr (t) ? 1 : 0; return n; }
    void addTr (int type) { if (type > 0 && type < TrNumTypes) { trMask |= 1 << type; tr[type] = TrSet(); } }
    void removeTr (int type) { if (type > 0 && type < TrNumTypes) { trMask &= ~(1 << type); tr[type] = TrSet(); } }
    void clearTr() { trMask = 0; for (auto& t : tr) t = TrSet(); }
    void setOnlyTr (int type) { clearTr(); addTr (type); }
    // this slot's own sidechain choice; -1 = follow the layer. scMode is the sidechain menu index: 0 Off, 1 Gate, 5..8 Arp up / down / up-down / random
    // (Pump and Trigger belong to the whole layer). scRate is an index into scRates(), scGate a percentage, scArpOct 1..3.
    int scMode = -1, scRate = -1, scGate = -1, scArpOct = -1;
    bool isRest() const { return root < 0 || (mask == 0 && addMask == 0); }
    bool hasScOverride() const { return scMode >= 0 || scRate >= 0 || scGate >= 0 || scArpOct >= 0; }
    bool hasOverrides() const { return octShift != 0 || vel > 0 || voicing >= 0 || inversion >= 0 || hasScOverride(); }
    void clearOverrides() { octShift = 0; vel = 0; voicing = -1; inversion = -1; scMode = scRate = scGate = scArpOct = -1; }
    std::vector<int> notes (const struct Settings& s) const;
    int velocity (const struct Settings& s) const;
};

struct Pattern
{
    int numMeasures = 4;
    int division[kMaxMeasures] = { 1, 1, 1, 1, 1, 1, 1, 1 };
    Cell cells[kCells];

    static int quarterStep (int division) { return 4 / division; } // 1->4, 2->2, 4->1

    // no slot in the loop holds a chord
    bool isBlank() const
    {
        for (const auto& c : cells) if (! c.isRest()) return false;
        return true;
    }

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
    std::atomic<int> trMask[kCells];
    std::atomic<int> trSet[kCells][TrNumTypes][5];   // len, a, b, c, d of each effect
    std::atomic<int> scMode[kCells], scRate[kCells], scGate[kCells], scArpOct[kCells];

    SharedPattern()
    {
        for (int i = 0; i < kCells; ++i)
        {
            trMask[i].store (0);
            for (int t = 0; t < TrNumTypes; ++t) { const TrSet d; trSet[i][t][0].store (d.len); trSet[i][t][1].store (d.a); trSet[i][t][2].store (d.b); trSet[i][t][3].store (d.c); trSet[i][t][4].store (d.d); }
        }
        for (int i = 0; i < kCells; ++i) { scMode[i].store (-1); scRate[i].store (-1); scGate[i].store (-1); scArpOct[i].store (-1); }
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
            p.cells[i].trMask = trMask[i].load();
            for (int t = 0; t < TrNumTypes; ++t)
            {
                auto& x = p.cells[i].tr[t];
                x.len = trSet[i][t][0].load(); x.a = trSet[i][t][1].load(); x.b = trSet[i][t][2].load(); x.c = trSet[i][t][3].load(); x.d = trSet[i][t][4].load();
            }
            p.cells[i].scMode = scMode[i].load(); p.cells[i].scRate = scRate[i].load(); p.cells[i].scGate = scGate[i].load(); p.cells[i].scArpOct = scArpOct[i].load();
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
            trMask[i].store (p.cells[i].trMask);
            for (int t = 0; t < TrNumTypes; ++t)
            {
                const auto& x = p.cells[i].tr[t];
                trSet[i][t][0].store (x.len); trSet[i][t][1].store (x.a); trSet[i][t][2].store (x.b); trSet[i][t][3].store (x.c); trSet[i][t][4].store (x.d);
            }
            scMode[i].store (p.cells[i].scMode); scRate[i].store (p.cells[i].scRate); scGate[i].store (p.cells[i].scGate); scArpOct[i].store (p.cells[i].scArpOct);
        }
    }
};

enum ScMode { ScOff = 0, ScGate = 1, ScPump = 2, ScTrigger = 3, ScArp = 4 };
// ArpRandom is one fixed random order; ArpTrueRandom picks every step at random and arpVariation chooses which random pattern
// ArpRollUp / ArpRollDown are rolled chords (arpeggiando): every step starts the notes one after another, low to high or high to low,
// and they all keep sounding until the gate ends. arpRoll says how much of the step the roll takes.
enum ArpPattern { ArpUp = 0, ArpDown, ArpUpDown, ArpRandom, ArpTrueRandom, ArpRollUp, ArpRollDown, ArpNumPatterns };

// MIX (wet/dry, 0..100): 50 = both full; towards 0 the chords fade out, towards 100 the incoming notes do
inline double mixDry (int mix) { return std::min (1.0, std::max (0.0, 2.0 * (100 - mix) / 100.0)); }
inline double mixWet (int mix) { return std::min (1.0, std::max (0.0, 2.0 * mix / 100.0)); }
// scale a note-on velocity; 0 means "don't send it"
inline int scaleVelocity (int v, double f) { return f <= 0.0 ? 0 : std::max (1, std::min (127, (int) std::lround (v * f))); }

// glitch stutter rates in quarter notes: 1/16, 1/32, 1/64, 1/16T, 1/32T
inline double trGlitchRate (int a) { static const double r[] = { 0.25, 0.125, 0.0625, 1.0 / 6.0, 1.0 / 12.0 }; return r[std::max (0, std::min (4, a < 0 ? 1 : a))]; }
// how much of each glitch step sounds (the rest is silence): 50 % unless set, 10 to 90 %
inline double trGlitchGate (int b) { return b < 0 ? 0.5 : std::max (10, std::min (90, b)) / 100.0; }
inline int trGlitchGatePct (int b) { return (int) std::lround (trGlitchGate (b) * 100.0); }
inline const char* trGlitchRateName (int a) { static const char* r[] = { "1/16", "1/32", "1/64", "1/16T", "1/32T" }; return r[std::max (0, std::min (4, a < 0 ? 1 : a))]; }
// pitch-bend range of the instrument (semitones); set it to match the synth
inline int trBendRange (int a) { static const int r[] = { 2, 12, 24 }; return r[std::max (0, std::min (2, a < 0 ? 0 : a))]; }

// how a glide, a dive or a fade travels from start to finish: all run 0 -> 1 and never go backwards
enum TrCurve { CurveLinear = 0, CurveSmooth, CurveSharp, CurveEarly, CurveLate, CurveDive, CurveCount };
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
    int arpVariation = 1;    // arpeggiator, ArpTrueRandom: 1..99, each number is its own random pattern (the same every loop)
    int arpRoll = 50;        // arpeggiator, ArpRollUp / ArpRollDown: 5..100, the share of one step the roll takes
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

// the settings one slot plays with: the layer's, with the slot's own Off / Gate / Arp choice, rate, gate length and octaves on top.
// A layer in Trigger mode is never overridden (the slots are played by incoming notes), and Pump stays with the layer (it is a
// controller for the whole channel); RATE and GATE of a slot only change how its own notes are chopped or arpeggiated.
inline bool applySlotSidechain (Settings& s, const Cell& c)
{
    if (! c.hasScOverride() || s.scMode == ScTrigger) return false;
    if (c.scMode == 0) s.scMode = ScOff;
    else if (c.scMode == 1) s.scMode = ScGate;
    else if (c.scMode >= 5 && c.scMode <= 11) { s.scMode = ScArp; s.arpPattern = c.scMode - 5; }
    if (c.scRate >= 0 && c.scRate < (int) scRates().size()) s.scRate = scRates()[(size_t) c.scRate].second;
    if (c.scGate >= 0) s.scGate = std::min (100, std::max (5, c.scGate)) / 100.0;
    if (c.scArpOct >= 1) s.arpOctaves = std::min (3, c.scArpOct);
    return true;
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
    int layer = 0;     // which layer made the event (set by LayeredEngine)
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

    // the window of one transition effect before the boundary at `next` (into nextCell); returns its start (or next if it has none)
    static double windowStart (const Pattern& p, int nextCell, double next, double slotLen, int type)
    {
        const auto& c = p.cells[nextCell];
        if (! c.hasTr (type) || type == TrStrum) return next;
        return next - std::min (slotLen, std::max (1, std::min (16, c.tr[type].len)) * 0.25);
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
            // a hair before a slot boundary (floating-point rounding) is the next slot: otherwise the arp counts one more step of the old slot
            // and plays a stray note a sample before the slot starts over
            if (next - ppqNow < 1e-7) { ppqNow = next; locate (p, ppqNow, barLen, cell, next, &slotLen); }
            int nextCell; double dummy;
            locate (p, next + 1e-6, barLen, nextCell, dummy);
            // this slot may have its own Off / Gate / Arp (see applySlotSidechain); pump and the controllers stay with the layer
            Settings slotCopy;
            const Settings* sp = &s;
            if (p.cells[cell].hasScOverride()) { slotCopy = s; if (applySlotSidechain (slotCopy, p.cells[cell])) sp = &slotCopy; }
            const Settings& se = *sp;
            const bool gate = se.scMode == ScGate;
            const bool arp = se.scMode == ScArp;
            const double rate = std::max (1.0 / 64.0, se.scRate);
            const double gateLen = std::min (1.0, std::max (0.02, se.scGate)) * rate;
            const bool nextGlitch = ! trigger && p.cells[nextCell].hasTr (TrGlitch);
            const double wStart = nextGlitch ? windowStart (p, nextCell, next, slotLen, TrGlitch) : next;
            const bool glitching = nextGlitch && ! arp && ppqNow >= wStart - 1e-7;

            const uint64_t h = hashCell (p.cells[cell], se);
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
                    const double r  = glitching ? trGlitchRate (p.cells[nextCell].tr[TrGlitch].a) : rate;
                    const double gl = glitching ? r * trGlitchGate (p.cells[nextCell].tr[TrGlitch].b) : gateLen;
                    const double anchor = glitching ? wStart : (arp ? next - slotLen : 0.0);
                    idx = (long long) std::floor ((ppqNow - anchor) / r);
                    double ph = (ppqNow - anchor) - (double) idx * r;
                    if (r - ph < 1e-7) { ++idx; ph = 0.0; }
                    open = ph < gl - 1e-7;
                    nextEvent = std::min (next, ppqNow - ph + (open ? gl : r));
                    if (glitching) idx += 1000000000LL;     // its own step numbers, so the window start retriggers
                }
                if (! glitching && ! arp && nextGlitch) nextEvent = std::min (nextEvent, wStart);
                const bool newStep = (gate || glitching || arp) && idx != lastGridIdx;
                if (changed || (open && (newStep || ! gateOpen)))
                {
                    allOff (samplePos, out);
                    if (cell != currentCell && lastBend != 8192 && lastBend != -1) sendBend (samplePos, 8192, s.channel, out);
                    if (open)
                    {
                        const auto& c = p.cells[cell];
                        if (arp) playArp (samplePos, c, se, c.velocity (s), cell, h, idx, t, rate, gateLen, out);
                        else if (cell != currentCell && c.hasTr (TrStrum))
                            strum (samplePos, t.numSamples, t.sampleRate, c, s, samplePos + (long) std::ceil ((nextEvent - ppqNow) / ppqPerSample - 1e-6), out);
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
        if (up.empty() || pattern == ArpUp || pattern == ArpRandom || pattern == ArpTrueRandom || pattern == ArpRollUp || pattern == ArpRollDown) return up;
        std::vector<int> down (up.rbegin(), up.rend());
        if (pattern == ArpDown) return down;
        const size_t n = up.size();
        for (size_t i = 1; i + 1 < n; ++i) up.push_back (down[i]);   // up, then back down without repeating the ends
        return up;
    }

    // The next controller / pitch-bend value is sent even if it equals the last one sent. LayeredEngine calls this
    // after it has put those controllers back to neutral itself.
    void forgetControllers() { lastCC = -1; lastBend = -1; }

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
    void playArp (int sample, const Cell& c, const Settings& s, int velocity, int cell, uint64_t cellHash, long long step,
                 const Transport& t, double stepQuarters, double gateQuarters, std::vector<NoteEvent>& out)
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
        if (s.arpPattern == ArpRollUp || s.arpPattern == ArpRollDown)
        {
            // rolled chord: the notes start one after another over the roll time (never longer than the gate) and all of them are held
            const double rollQ = std::min (stepQuarters * std::max (5, std::min (100, s.arpRoll)) / 100.0, gateQuarters * 0.9);
            const double ppqPerSample = (t.bpm / 60.0) / t.sampleRate;
            const long gap = n > 1 ? (long) std::lround (rollQ / ppqPerSample / (double) n) : 0;
            for (size_t k = 0; k < n; ++k)
            {
                const int note = arpNotes[s.arpPattern == ArpRollDown ? n - 1 - k : k];
                const long at = sample + (long) k * gap;
                if (at < t.numSamples) { out.push_back ({ (int) at, true, note, velocity, s.channel }); sounding.push_back (note); }
                else pendingStrum.push_back ({ at - t.numSamples, note, velocity });
            }
            return;
        }
        size_t i = (size_t) (step < 0 ? 0 : step) % n;
        if (s.arpPattern == ArpRandom)
        {
            uint64_t x = ((uint64_t) step + 1) * 0x9E3779B97F4A7C15ull ^ ((uint64_t) cell + 1) * 0xC2B2AE3D27D4EB4Full;
            x ^= x >> 31; x *= 0xD6E8FEB86659FD93ull; x ^= x >> 29;
            i = (size_t) (x % n);
        }
        else if (s.arpPattern == ArpTrueRandom)
        {
            // an independent pick for every step; the variation number picks the whole pattern (splitmix64 over variation, slot and step)
            uint64_t x = ((uint64_t) std::max (1, s.arpVariation) << 40) ^ ((uint64_t) (cell + 1) << 20) ^ (uint64_t) (step < 0 ? 0 : step);
            x += 0x9E3779B97F4A7C15ull;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            x ^= x >> 31;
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
    // `closeAt` is the sample (counted from the start of this block) where this slot's notes end (the gate closing, or the slot's end):
    // a strummed note that would only start after that is left out, so it can't sound once everything else has been released.
    void strum (int sample, int numSamples, double sampleRate, const Cell& c, const Settings& s, long closeAt, std::vector<NoteEvent>& out)
    {
        soundingChannel = s.channel;
        if (c.isRest()) return;
        auto notes = c.notes (s);
        const auto& st = c.tr[TrStrum];
        if (trStrumDown (st.b)) std::reverse (notes.begin(), notes.end());
        const long gap = (long) std::lround (trStrumMs (st.a) * 0.001 * sampleRate);
        const int vel = c.velocity (s);
        for (size_t k = 0; k < notes.size(); ++k)
        {
            const long at = sample + (long) k * gap;
            if (at >= closeAt) break;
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

    // expression (0..1) and pitch bend (semitones) shaped by transitions at a position. Effects stack: levels multiply, glides add up.
    void shapeAt (const Pattern& p, double ppq, double barLen, double& expr, double& semis, int& range) const
    {
        expr = 1.0; semis = 0.0; range = 2;
        int cell; double next, slotLen;
        locate (p, ppq, barLen, cell, next, &slotLen);
        int nextCell; double dummy;
        locate (p, next + 1e-6, barLen, nextCell, dummy);
        const auto& out = p.cells[nextCell];   // transitions leaving this slot
        const auto& in  = p.cells[cell];       // transitions that brought us into this slot
        bool rangeSet = false;
        auto useRange = [&] (int r) { range = rangeSet ? std::max (range, r) : r; rangeSet = true; };
        // where in its window (0 -> 1) the position is, or -1 outside it
        auto windowPos = [&] (int type)
        {
            if (! out.hasTr (type)) return -1.0;
            const double w0 = windowStart (p, nextCell, next, slotLen, type);
            if (ppq >= w0 - 1e-9 && next > w0) return std::min (1.0, std::max (0.0, (ppq - w0) / (next - w0)));
            return -1.0;
        };
        if (const double x = windowPos (TrFade); x >= 0.0)
        {
            const auto& f = out.tr[TrFade];
            expr *= 1.0 - trCurve (trCurveOf (TrFade, f.c), x) * trFadeDepth (f.a) / 100.0;
        }
        if (const double x = windowPos (TrTapeStop); x >= 0.0)
        {
            const auto& t = out.tr[TrTapeStop];
            const int r = trBendRange (t.a);
            useRange (r);
            const double k = trCurve (trCurveOf (TrTapeStop, t.c), x);   // by default pitch and volume dive faster at the end
            expr *= 1.0 - k;
            semis += -std::min (12, r) * k;
        }
        if (const double x = windowPos (TrSlide); x >= 0.0 && ! in.isRest())
        {
            const auto& sl = out.tr[TrSlide];
            const int r = trBendRange (sl.a);
            useRange (r);
            double target = 0.0;
            if (sl.d != kSlideAuto)
                target = std::max (-r, std::min (r, sl.d));                  // a fixed number of semitones
            else if (! out.isRest())
            {
                int iv = ((out.root - in.root) % 12 + 12) % 12;              // nearest way to the next root
                if (iv > 6) iv -= 12;
                target = std::max (-r, std::min (r, iv));
            }
            semis += target * trCurve (trCurveOf (TrSlide, sl.c), x);
        }
        // FADE also brings the next slot back in over the same length
        if (in.hasTr (TrFade))
        {
            const auto& f = in.tr[TrFade];
            const double start = next - slotLen;
            const double len = std::min (slotLen, std::max (1, std::min (16, f.len)) * 0.25);
            if (ppq < start + len)
            {
                const double x = std::min (1.0, std::max (0.0, (ppq - start) / len));
                expr *= 1.0 - (1.0 - trCurve (trCurveOf (TrFade, f.c), x)) * trFadeDepth (f.a) / 100.0;
            }
        }
    }

    static bool hasShapes (const Pattern& p)
    {
        for (int i = 0; i < kCells; ++i)
        {
            if (p.cells[i].hasTr (TrFade) || p.cells[i].hasTr (TrTapeStop) || p.cells[i].hasTr (TrSlide)) return true;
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

// Several layers playing together. Every layer is a complete Pattern with its own Engine, so each has its own chords,
// bar splits and transitions; the settings (octave, velocity, voicing, sidechain, channel ...) are shared.
// The result is one event list, as if a single engine had played it:
//  - a note two layers play at once is either sounded once, with the velocities added, or sent twice (see setCombineNotes)
//  - controllers and pitch bend are channel-wide, so only one layer drives them (a layer in Pump mode if there is one, else the
//    first layer that is on and has chords); when that changes, they are put back to neutral first
class LayeredEngine
{
public:
    LayeredEngine()
    {
        for (auto& v : scratch) v.reserve (512);
        tagged.reserve (2048);
    }

    // pats: kLayers patterns; on: which layers are switched on (a layer that is off is stopped, so it goes silent).
    // The trigger events (sidechain Trigger mode) fire every layer that is on.
    // This overload gives every layer the same settings.
    void process (const Pattern* pats, const bool* on, const Settings& s, const Transport& t,
                  const std::vector<TriggerEvent>& trig, std::vector<NoteEvent>& out)
    {
        const Settings all[kLayers] = { s, s, s, s };
        process (pats, on, all, t, trig, out);
    }

    // settings: one per layer (the layers may differ in octave, velocity, voicing and inversion; everything else must match)
    void process (const Pattern* pats, const bool* on, const Settings* settings, const Transport& t,
                  const std::vector<TriggerEvent>& trig, std::vector<NoteEvent>& out)
    {
        static const std::vector<TriggerEvent> none;
        // the layer that drives the channel-wide controllers: preferably one in Pump mode (its pump is the one asked for), then the
        // first that is on and holds chords, then (so pump still has a driver when nothing is written) the first that is on
        int primary = -1;
        for (int l = 0; l < kLayers && primary < 0; ++l) if (on[l] && ! pats[l].isBlank() && settings[l].scMode == ScPump) primary = l;
        for (int l = 0; l < kLayers && primary < 0; ++l) if (on[l] && ! pats[l].isBlank()) primary = l;
        for (int l = 0; l < kLayers && primary < 0; ++l) if (on[l] && settings[l].scMode == ScPump) primary = l;
        for (int l = 0; l < kLayers && primary < 0; ++l) if (on[l]) primary = l;

        tagged.clear();
        if (! perLayerControllers && primary != lastPrimary)
        {
            // hand the channel-wide controllers over cleanly
            if (lastCC[0] != 127) tagged.push_back ({ cc (0, 7, 127), -1 });
            if (lastCC[1] != 127) tagged.push_back ({ cc (0, 11, 127), -1 });
            if (lastBend != 8192) { NoteEvent b { 0, false, 0, 8192, ctlChannel }; b.bend = true; tagged.push_back ({ b, -1 }); }
            if (primary >= 0) engines[primary].forgetControllers();
            lastPrimary = primary;
        }
        for (int l = 0; l < kLayers; ++l)
        {
            Transport tl = t;
            if (! on[l]) tl.playing = false;
            engines[l].process (pats[l], settings[l], tl, on[l] ? trig : none, scratch[l]);
            for (const auto& e : scratch[l])
            {
                if ((e.cc || e.bend) && ! perLayerControllers && l != primary) continue;
                auto tagged1 = e; tagged1.layer = l;
                tagged.push_back ({ tagged1, l });
            }
        }

        // order by time, note-offs first at the same moment (so a note handed from one layer to another is struck again);
        // an insertion sort keeps equal times in their layer order and never allocates
        for (size_t i = 1; i < tagged.size(); ++i)
        {
            auto x = tagged[i];
            size_t j = i;
            while (j > 0 && before (x, tagged[j - 1])) { tagged[j] = tagged[j - 1]; --j; }
            tagged[j] = x;
        }

        out.clear();
        for (auto& row : lastOn) for (int& v : row) v = -1;
        for (const auto& te : tagged)
        {
            const auto& e = te.e;
            if (e.cc)
            {
                if (e.note == 7) lastCC[0] = e.velocity; else if (e.note == 11) lastCC[1] = e.velocity;
                ctlChannel = e.channel;
                out.push_back (e);
                continue;
            }
            if (e.bend) { lastBend = e.velocity; ctlChannel = e.channel; out.push_back (e); continue; }

            // which layers hold which notes, so a note two layers play can be handled (kept in both modes, in case the switch is moved while playing)
            const int l = te.layer < 0 ? 0 : te.layer;
            const int ch = std::max (0, std::min (15, e.channel - 1)), n = e.note & 127;
            if (! e.on)
            {
                bool others = false;
                for (int k = 0; k < kLayers; ++k) if (k != l && heldVel[k][ch][n] > 0) others = true;
                heldVel[l][ch][n] = 0;
                if (! combine || ! others) out.push_back (e);   // combined: the note goes on until the last layer lets go
                continue;
            }
            int othersVel = 0;
            for (int k = 0; k < kLayers; ++k) if (k != l) othersVel += heldVel[k][ch][n];
            heldVel[l][ch][n] = (uint8_t) std::max (1, std::min (127, e.velocity));
            if (! combine || othersVel == 0)
            {
                out.push_back (e);
                lastOn[ch][n] = (int) out.size() - 1;
                continue;
            }
            // another layer holds this note: one note, as loud as the layers together
            const int total = std::min (127, std::max (1, e.velocity) + othersVel);
            const int at = lastOn[ch][n];
            if (at >= 0 && at < (int) out.size() && out[(size_t) at].on && out[(size_t) at].note == e.note && out[(size_t) at].channel == e.channel
                && out[(size_t) at].sample == e.sample)
                out[(size_t) at].velocity = total;                // struck by the other layer at this very moment: just louder
            else
            {
                NoteEvent off { e.sample, false, e.note, 0, e.channel };
                off.layer = e.layer;
                out.push_back (off);
                NoteEvent on = e; on.velocity = total;
                out.push_back (on);
                lastOn[ch][n] = (int) out.size() - 1;
            }
        }
    }

    // true: a note two layers play at once is sounded once, with their velocities added (up to 127), and goes on until
    // the last layer lets go. false: every layer plays its own notes, so the instrument gets the note twice, and one
    // layer letting go of it ends the other's too.
    void setCombineNotes (bool b) { combine = b; }

    // false (the MIDI FX plug-in, MIDI files): controllers and pitch bend are channel-wide, so one layer drives them.
    // true (the synthesizer): every layer keeps its own, and each event says which layer it belongs to (NoteEvent::layer),
    // so a fade or a slide on one layer doesn't touch the others.
    void setPerLayerControllers (bool b) { perLayerControllers = b; }

    void requestPreview (int layer, const Cell& c, double seconds) { engines[clampLayer (layer)].requestPreview (c, seconds); }
    void requestNotePreview (int layer, int note, double seconds) { engines[clampLayer (layer)].requestNotePreview (note, seconds); }
    int playingCell (int layer) const { return engines[clampLayer (layer)].playingCell(); }

    void reset()
    {
        for (auto& e : engines) e.reset();
        std::memset (heldVel, 0, sizeof heldVel);
        lastPrimary = -2; lastCC[0] = lastCC[1] = 127; lastBend = 8192; ctlChannel = 1;
    }

private:
    struct Tagged { NoteEvent e; int layer; };
    static int clampLayer (int l) { return std::max (0, std::min (kLayers - 1, l)); }
    static bool before (const Tagged& a, const Tagged& b)
    {
        if (a.e.sample != b.e.sample) return a.e.sample < b.e.sample;
        const bool aOff = ! a.e.on && ! a.e.cc && ! a.e.bend, bOff = ! b.e.on && ! b.e.cc && ! b.e.bend;
        return aOff && ! bOff;
    }
    NoteEvent cc (int sample, int num, int value) const
    {
        NoteEvent e { sample, false, num, value, ctlChannel };
        e.cc = true;
        return e;
    }

    Engine engines[kLayers];
    std::vector<NoteEvent> scratch[kLayers];
    std::vector<Tagged> tagged;
    uint8_t heldVel[kLayers][16][128] {};   // the velocity each layer struck a note with; 0 = not held
    int lastOn[16][128] {};                  // index in this block's output of the last note-on sent for a note
    bool combine = false;
    bool perLayerControllers = false;
    int lastPrimary = -2;
    int lastCC[2] = { 127, 127 };   // CC7, CC11 as last passed on
    int lastBend = 8192;
    int ctlChannel = 1;
};
} // namespace c8
