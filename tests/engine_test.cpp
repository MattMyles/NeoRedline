// Unit tests for the NEO // REDLINE sequencing engine.
#include "../Source/SeqEngine.h"
#include "../Source/LiveTake.h"
#include "../Source/MidiImport.h"
#include "../Source/SynthPresets.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>

using namespace c8;
static int fails = 0, checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { ++fails; std::printf ("FAIL: %s (line %d)\n", msg, __LINE__); } } while (0)

static uint64_t bit (const char* name)
{
    const auto& t = chordTypes();
    for (int i = 0; i < (int) t.size(); ++i) if (std::string (t[(size_t) i].name) == name) return uint64_t (1) << i;
    std::printf ("unknown chord %s\n", name); return 0;
}

// Runs the engine over `seconds` of transport and returns note-on events with absolute ppq.
struct Hit { double ppq; int note; int velocity = 0; };
static std::vector<Hit> run (Pattern& p, Settings s, double bpm, double seconds, int block, std::vector<NoteEvent>* all = nullptr, double startPpq = 0.0)
{
    Engine e; std::vector<NoteEvent> ev; std::vector<Hit> hits;
    Transport t; t.playing = true; t.bpm = bpm; t.sampleRate = 48000; t.numSamples = block;
    const double pps = bpm / 60.0 / t.sampleRate;
    long total = (long) (seconds * t.sampleRate);
    for (long pos = 0; pos < total; pos += block)
    {
        t.ppq = startPpq + pos * pps;
        e.process (p, s, t, ev);
        for (auto& x : ev)
        {
            if (x.on) hits.push_back ({ t.ppq + x.sample * pps, x.note, x.velocity });
            if (all) { auto y = x; y.sample += (int) pos; all->push_back (y); }
        }
    }
    return hits;
}


namespace syn = c8::syn;

// renders `seconds` of the synth in 64-sample chunks, returning the left channel
static std::vector<float> renderSynth (syn::Synth& s, double seconds, double sr = 48000.0, std::vector<float>* right = nullptr)
{
    const int total = (int) (seconds * sr);
    std::vector<float> l ((size_t) total), r ((size_t) total);
    for (int pos = 0; pos < total; pos += 64)
    {
        const int n = std::min (64, total - pos);
        s.render (l.data() + pos, r.data() + pos, n);
    }
    if (right) *right = r;
    return l;
}

static float peakOf (const std::vector<float>& v, size_t from, size_t to)
{
    float m = 0.f;
    for (size_t i = from; i < std::min (to, v.size()); ++i) { if (! std::isfinite (v[i])) return 99.f; m = std::max (m, std::abs (v[i])); }
    return m;
}

// positive-going zero crossings per second between two sample indices
static double crossingsPerSecond (const std::vector<float>& v, size_t from, size_t to, double sr)
{
    int n = 0;
    for (size_t i = from + 1; i < std::min (to, v.size()); ++i) if (v[i - 1] <= 0.f && v[i] > 0.f) ++n;
    return n / ((double) (to - from) / sr);
}

static syn::Synth makeSynth (const std::array<float, syn::NumParams>& v, double sr = 48000.0)
{
    syn::Synth s; s.prepare (sr); s.setParams (v.data()); return s;
}

// a plain open saw: no filter movement, no modulation, full sustain
static std::array<float, syn::NumParams> plainSaw()
{
    auto v = syn::defaultValues();
    v[syn::Cutoff] = 1.f; v[syn::Res] = 0.f; v[syn::EnvAmt] = 0.f; v[syn::KeyFol] = 0.f;
    v[syn::AmpA] = 0.001f; v[syn::AmpS] = 1.f; v[syn::Vel] = 0.f;
    return v;
}

int main()
{
    // --- chord table sanity
    CHECK (numChordTypes() <= 64, "chord types fit in 64-bit mask");
    {
        auto n = chordNotes (0, bit ("maj"), 3, Close, 0);
        CHECK ((n == std::vector<int> { 60, 64, 67 }), "C maj octave 3 = C3 E3 G3 (60,64,67)");
        n = chordNotes (9, bit ("m7"), 3, Close, 0);
        CHECK ((n == std::vector<int> { 69, 72, 76, 79 }), "A m7 = A C E G");
        // stacking: C maj + sus4 -> C E F G
        n = chordNotes (0, bit ("maj") | bit ("sus4"), 3, Close, 0);
        CHECK ((n == std::vector<int> { 60, 64, 65, 67 }), "C maj+sus4 merges to C E F G");
        CHECK (chordName (0, bit ("maj") | bit ("sus4")) == "C maj + sus4", "stacked name");
        // inversion 1 of C maj -> E G C
        n = chordNotes (0, bit ("maj"), 3, Close, 1);
        CHECK ((n == std::vector<int> { 64, 67, 72 }), "first inversion");
        n = chordNotes (0, bit ("maj"), 3, BassPlus, 0);
        CHECK ((n == std::vector<int> { 48, 60, 64, 67 }), "bass+ doubles root below");
        CHECK (chordNotes (-1, bit ("maj"), 3, Close, 0).empty(), "rest has no notes");
        CHECK (midiNoteName (60) == "C3", "Logic note naming");
        for (int i = 0; i < numChordTypes(); ++i)
        {
            auto v = chordTypes()[(size_t) i].iv;
            CHECK (v.size() >= 2 && v[0] == 0, "every chord starts at root");
        }
    }

    // --- keyboard edits: add a 9th (D4, offset +14) and remove the 5th (G3, offset +7) from C maj7
    {
        uint64_t add = offsetBit (14), rem = offsetBit (7);
        auto n = chordNotes (0, bit ("maj7"), 3, Close, 0, add, rem);
        CHECK ((n == std::vector<int> { 60, 64, 71, 74 }), "C maj7 +D4 -G3 = C E B D");
        // transposes with the root: same edits on F
        n = chordNotes (5, bit ("maj7"), 3, Close, 0, add, rem);
        CHECK ((n == std::vector<int> { 65, 69, 76, 79 }), "edits follow the root (F maj7 +G -C)");
        // custom chord from keyboard only
        n = chordNotes (2, 0, 3, Close, 0, offsetBit (0) | offsetBit (5) | offsetBit (10), 0);
        CHECK ((n == std::vector<int> { 62, 67, 72 }), "keyboard-only chord D G C");
        Cell c { 2, 0, offsetBit (0), 0 };
        CHECK (! c.isRest(), "keyboard-only chord is not a rest");
        CHECK (offsetInRange (-12) && offsetInRange (51) && ! offsetInRange (52), "offset range");
        CHECK (chordName (0, bit ("maj7"), add, rem) == "C maj7  +1  -1", "name shows edits");
    }

    // --- per-slot octave shift
    {
        Cell c { 0, bit ("maj") }; c.octShift = -1;
        CHECK ((c.notes (Settings()) == std::vector<int> { 48, 52, 55 }), "slot octave -1 drops C maj to C2");
        c.octShift = 2; Settings s; s.octave = 2;
        CHECK ((c.notes (s) == std::vector<int> { 72, 76, 79 }), "global 2 + slot +2 = C4");
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") };
        Engine e; std::vector<NoteEvent> ev; Transport t; t.playing = true; t.bpm = 120; t.sampleRate = 48000; t.numSamples = 512;
        t.ppq = 0; e.process (p, Settings(), t, ev);
        p.cells[0].octShift = 1; t.ppq = 512 * 120.0 / 60.0 / 48000.0; e.process (p, Settings(), t, ev);
        int top = 0; for (auto& x : ev) if (x.on) top = std::max (top, x.note);
        CHECK (top == 79, "changing slot octave while playing retriggers an octave up");
    }

    // --- 4/4, 4 measures, whole notes: C, F, G, A-min. 120 bpm -> bar = 2 s
    {
        Pattern p; p.numMeasures = 4;
        int roots[] = { 0, 5, 7, 9 };
        for (int m = 0; m < 4; ++m) { p.cells[m * 4].root = roots[m]; p.cells[m * 4].mask = bit (m == 3 ? "min" : "maj"); }
        Settings s;
        auto hits = run (p, s, 120.0, 16.5, 512);
        std::map<double, std::set<int>> byTime;
        for (auto& h : hits) byTime[std::round (h.ppq * 1000) / 1000].insert (h.note);
        std::vector<double> times; for (auto& kv : byTime) times.push_back (kv.first);
        CHECK (times.size() == 9, "9 chord onsets in 16.5 s (2 loops + 1)");
        bool exact = true;
        for (size_t i = 0; i < times.size(); ++i) if (std::abs (times[i] - 4.0 * i) > 0.002) exact = false;
        CHECK (exact, "onsets land exactly on every bar (ppq 0,4,8,...)");
        CHECK ((byTime[0.0] == std::set<int> { 60, 64, 67 }), "bar 1 = C maj");
        CHECK ((byTime[12.0] == std::set<int> { 69, 72, 76 }), "bar 4 = A min");
        CHECK ((byTime[16.0] == std::set<int> { 60, 64, 67 }), "loops back to bar 1 at ppq 16");
    }

    // --- subdivisions: bar 1 halves (C, G), bar 2 quarters (F, rest, A, B dim)
    {
        Pattern p; p.numMeasures = 2;
        p.division[0] = 2; p.division[1] = 4;
        p.cells[0] = { 0, bit ("maj") };  p.cells[2] = { 7, bit ("maj") };
        p.cells[4] = { 5, bit ("maj") };  p.cells[5] = { -1, 0 };
        p.cells[6] = { 9, bit ("min") };  p.cells[7] = { 11, bit ("dim") };
        std::vector<NoteEvent> all;
        auto hits = run (p, Settings(), 174.0, 60.0 / 174.0 * 8.0 - 0.001, 256, &all);
        std::map<double, int> root;
        for (auto& h : hits) { if (h.ppq > 7.99) continue; double k = std::round (h.ppq * 1000) / 1000; if (! root.count (k) || h.note < root[k]) root[k] = h.note; }
        std::vector<std::pair<double, int>> v (root.begin(), root.end());
        CHECK (v.size() == 5, "5 onsets: 2 halves + 3 non-rest quarters");
        if (v.size() == 5)
        {
            CHECK (std::abs (v[0].first - 0) < 0.002 && v[0].second == 60, "C at 0");
            CHECK (std::abs (v[1].first - 2) < 0.002 && v[1].second == 67, "G at half bar");
            CHECK (std::abs (v[2].first - 4) < 0.002 && v[2].second == 65, "F at bar 2");
            CHECK (std::abs (v[3].first - 6) < 0.002 && v[3].second == 69, "A min at beat 3 of bar 2");
            CHECK (std::abs (v[4].first - 7) < 0.002 && v[4].second == 71, "B dim at beat 4 of bar 2");
        }
        // every note-on is matched by a note-off, and nothing sounds during the rest (ppq 5..6)
        std::map<int, int> open; bool restSilent = true; bool balanced = true;
        const double pps = 174.0 / 60.0 / 48000.0;
        std::sort (all.begin(), all.end(), [] (auto& a, auto& b) { return a.sample < b.sample || (a.sample == b.sample && !a.on && b.on); });
        for (auto& e : all)
        {
            double q = e.sample * pps;
            if (e.on) open[e.note]++; else { if (open[e.note] <= 0) balanced = false; open[e.note]--; }
            if (q > 5.01 && q < 5.99) { int c = 0; for (auto& kv : open) c += kv.second; if (c != 0) restSilent = false; }
        }
        CHECK (balanced, "no note-off without a matching note-on");
        CHECK (restSilent, "rest slot is silent");
    }

    // --- 3/4 time: bar = 3 quarters
    {
        Pattern p; p.numMeasures = 2; p.cells[0] = { 0, bit ("maj") }; p.cells[4] = { 2, bit ("min") };
        Engine e; std::vector<NoteEvent> ev; Transport t; t.playing = true; t.bpm = 100; t.sampleRate = 48000; t.numSamples = 128; t.tsNum = 3; t.tsDen = 4;
        const double pps = t.bpm / 60.0 / t.sampleRate; double secondOnset = -1;
        for (long pos = 0; pos < 48000 * 3; pos += 128)
        {
            t.ppq = pos * pps; e.process (p, Settings(), t, ev);
            for (auto& x : ev) if (x.on && x.note == 62 && secondOnset < 0) secondOnset = t.ppq + x.sample * pps;
        }
        CHECK (std::abs (secondOnset - 3.0) < 0.002, "3/4: bar 2 starts at ppq 3");
    }

    // --- stop sends note-offs; jumping (cycle) retriggers
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj7") };
        Engine e; std::vector<NoteEvent> ev; Transport t; t.playing = true; t.bpm = 120; t.sampleRate = 48000; t.numSamples = 512;
        t.ppq = 0.5; e.process (p, Settings(), t, ev);
        int ons = 0; for (auto& x : ev) ons += x.on; CHECK (ons == 4, "starting mid-bar plays the current chord immediately");
        t.playing = false; e.process (p, Settings(), t, ev);
        int offs = 0; for (auto& x : ev) offs += ! x.on; CHECK (offs == 4, "stop releases all notes");
        t.playing = true; t.ppq = 0.0; e.process (p, Settings(), t, ev);
        t.ppq = 2.0; e.process (p, Settings(), t, ev); // jump
        ons = 0; offs = 0; for (auto& x : ev) { ons += x.on; offs += ! x.on; }
        CHECK (ons == 4 && offs == 4, "position jump retriggers cleanly");
    }

    // --- editing the playing slot retriggers at the next block
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") };
        Engine e; std::vector<NoteEvent> ev; Transport t; t.playing = true; t.bpm = 120; t.sampleRate = 48000; t.numSamples = 512;
        const double pps = t.bpm / 60.0 / t.sampleRate;
        t.ppq = 0; e.process (p, Settings(), t, ev);
        p.cells[0].mask = bit ("maj") | bit ("sus4");
        t.ppq = 512 * pps; e.process (p, Settings(), t, ev);
        int ons = 0; for (auto& x : ev) ons += x.on; CHECK (ons == 4, "stacking a chord on the playing slot takes effect");
    }

    // --- preview while stopped
    {
        Engine e; std::vector<NoteEvent> ev; Transport t; t.playing = false; t.sampleRate = 48000; t.numSamples = 512; Pattern p;
        e.requestPreview (Cell { 7, bit ("7") }, 0.1);
        e.process (p, Settings(), t, ev);
        int ons = 0; for (auto& x : ev) ons += x.on; CHECK (ons == 4, "preview plays G7");
        int offs = 0; for (int i = 0; i < 20; ++i) { e.process (p, Settings(), t, ev); for (auto& x : ev) offs += ! x.on; }
        CHECK (offs == 4, "preview releases after its length");
    }

    // --- switching slots or clicking a piano key replaces the audition, never layers it
    {
        Engine e; std::vector<NoteEvent> ev; Transport t; t.sampleRate = 48000; t.numSamples = 512; Pattern p;
        Cell c { 0, bit ("maj") }; c.vel = 63;
        e.requestPreview (c, 0.7);
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 3 && ev[0].on && ev[0].velocity == 63, "slot audition uses its velocity override");
        e.requestPreview (Cell { 7, bit ("maj") }, 0.7);
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 6 && ! ev[2].on && ev[3].on && ev[3].note == 67, "selecting another slot releases C before playing G");
        e.requestNotePreview (84, 0.35);
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 4 && ! ev[2].on && ev[3].on && ev[3].note == 84, "piano key auditions only the clicked MIDI note");
        e.requestPreview ({}, 0.7);
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 1 && ! ev[0].on && ev[0].note == 84, "selecting a rest silences the previous audition");
    }

    // --- switching selections during the loop must not steal output or delay an audition
    {
        Pattern p; p.numMeasures = 1; p.division[0] = 2;
        p.cells[0] = { 0, bit ("maj") }; p.cells[2] = { 7, bit ("maj") };
        Engine e; std::vector<NoteEvent> ev; Transport t; t.sampleRate = 48000; t.bpm = 120; t.numSamples = 512;
        e.requestNotePreview (60, 0.35);
        e.process (p, Settings(), t, ev);
        t.playing = true; t.ppq = 2.0 - 256.0 / 24000.0;
        e.requestPreview (Cell { 5, bit ("maj") }, 0.7);
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 10 && ! ev[0].on && ev[0].note == 60 && ev[1].on && ev[1].note == 60,
               "sequence start releases the prior audition before starting its first chord");
        CHECK (ev.size() == 10 && ev[7].on && ev[7].note == 67 && ev[7].sample == 256 && e.playingCell() == 2,
               "the sequence still advances to the next chord on time");
        t.playing = false;
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 3 && std::none_of (ev.begin(), ev.end(), [] (const auto& x) { return x.on; }),
               "stopping releases the loop chord without playing a stale audition");
        e.requestPreview (p.cells[0], 0.7);
        e.process (p, Settings(), t, ev);
        CHECK (ev.size() == 3 && ev[0].on && ev[0].note == 60, "slot audition works again without restarting the sequence");
    }

    // --- Live capture follows Logic's playhead, not its recording flag.
    {
        LiveTake take;
        CHECK (take.arm() && ! take.beginBlock (false, 0, 0, 4, 0.001, 100), "arming does not capture while the host is stopped");
        CHECK (! take.beginBlock (true, -0.1, -4, 4, 0.001, 100) && take.state() == LiveTake::Armed, "negative count-in doesn't consume the arm");
        CHECK (take.beginBlock (true, 5, 4, 4, 0.001, 100), "host playback starts a take mid-bar");
        const uint8_t on[] { 0x90, 60, 100 };
        take.add (25, on);
        CHECK (! take.beginBlock (true, 4, 4, 4, 0.001, 100) && take.state() == LiveTake::Ready, "cycle wrap publishes the first pass only");
        CHECK (take.end() - take.begin() == 1 && std::abs (take.begin()->tick - 984.0) < 1e-6
               && take.lengthBars() == 1, "take stores the live sample offset and its leading beat");
        CHECK (take.arm() && ! take.beginBlock (true, 4.1, 4, 4, 0.001, 100), "rearming waits for a fresh transport start");
        take.beginBlock (false, 4.1, 4, 4, 0.001, 100);
        take.beginBlock (true, 0, 0, 4, 0.001, 100);
        CHECK (! take.beginBlock (false, 0.1, 0, 4, 0.001, 100) && take.state() == LiveTake::Empty, "empty takes are not offered for placement");
    }

    // --- 8 measures, every block size, onsets never drift
    {
        Pattern p; p.numMeasures = 8;
        for (int m = 0; m < 8; ++m) { p.division[m] = 4; for (int q = 0; q < 4; ++q) p.cells[m * 4 + q] = { (m + q) % 12, bit ("maj") }; }
        for (int block : { 32, 64, 441, 1024, 4096 })
        {
            auto hits = run (p, Settings(), 137.0, 60.0 / 137.0 * 64 + 0.2, block);
            std::set<double> on; for (auto& h : hits) on.insert (std::round (h.ppq * 1000) / 1000);
            bool ok = on.size() == 65; double prev = -1; for (double q : on) { if (prev >= 0 && std::abs (q - prev - 1.0) > 0.002) ok = false; prev = q; }
            CHECK (ok, ("quarter onsets exact over 2 loops, block " + std::to_string (block)).c_str());
        }
    }


    // ================= sidechain =================
    // --- gate: 1/8 grid, 50% gate -> a stab on every 8th, released halfway through it
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") };
        Settings s; s.scMode = ScGate; s.scRate = 0.5; s.scGate = 0.5;
        for (int block : { 64, 441, 1024 })
        {
            std::vector<NoteEvent> all;
            run (p, s, 120.0, 2.0, block, &all);   // 4 quarters = one bar at 120 bpm
            const double pps = 120.0 / 60.0 / 48000.0;
            std::set<double> ons, offs;
            for (auto& e : all) if (! e.cc && e.note == 60 && e.sample * pps < 3.999) (e.on ? ons : offs).insert (std::round (e.sample * pps * 1000) / 1000);
            bool onOk = ons.size() == 8, offOk = true;
            int k = 0; for (double q : ons) { if (std::abs (q - k * 0.5) > 0.002) onOk = false; ++k; }
            for (int i = 0; i < 8; ++i) if (! offs.count (std::round ((i * 0.5 + 0.25) * 1000) / 1000)) offOk = false;
            CHECK (onOk, ("gate: a stab on every 8th, block " + std::to_string (block)).c_str());
            CHECK (offOk, ("gate: each stab released at 50%, block " + std::to_string (block)).c_str());
        }
    }
    // --- gate: dotted and triplet grids land on the right positions
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") };
        Settings s; s.scMode = ScGate; s.scGate = 0.3;
        for (auto rt : { std::make_pair (1.0 / 3.0, 12), std::make_pair (0.75, 6) })
        {
            s.scRate = rt.first;
            auto hits = run (p, s, 120.0, 2.0 - 1e-4, 512);
            std::set<double> on; for (auto& h : hits) if (h.note == 60 && h.ppq < 3.999) on.insert (std::round (h.ppq * 1000) / 1000);
            bool ok = (int) on.size() == rt.second; int k = 0;
            for (double q : on) { if (std::abs (q - k * rt.first) > 0.002) ok = false; ++k; }
            CHECK (ok, "gate: triplet / dotted grid positions");
        }
    }
    // --- gate: a new slot mid-step plays straight away when the gate is open, and stays silent when it is closed
    {
        Pattern p; p.numMeasures = 1; p.division[0] = 4;
        p.cells[0] = { 0, bit ("maj") }; p.cells[1] = { 2, bit ("maj") }; p.cells[2] = { 4, bit ("maj") }; p.cells[3] = { 5, bit ("maj") };
        Settings s; s.scMode = ScGate; s.scRate = 1.5; s.scGate = 0.9;  // dotted quarter, long gate
        auto hits = run (p, s, 120.0, 2.0 - 1e-4, 256);
        std::set<double> d; for (auto& h : hits) if (h.note == 62 && h.ppq < 3.999) d.insert (std::round (h.ppq * 1000) / 1000);
        CHECK (d.size() == 2 && d.count (1.0) && d.count (1.5), "gate: slot change inside an open gate retriggers at the slot boundary");
        s.scGate = 0.2;
        hits = run (p, s, 120.0, 2.0 - 1e-4, 256);
        bool none = true; for (auto& h : hits) if (h.note == 62 && std::abs (h.ppq - 1.0) < 0.01) none = false;
        CHECK (none, "gate: slot change while the gate is closed stays silent");
    }
    // --- gate: no hanging notes, every on has an off
    {
        Pattern p; p.numMeasures = 2; p.division[1] = 2;
        p.cells[0] = { 9, bit ("m7") }; p.cells[4] = { 5, bit ("maj") }; p.cells[6] = { 7, bit ("maj") };
        Settings s; s.scMode = ScGate; s.scRate = 0.25; s.scGate = 0.6;
        std::vector<NoteEvent> all;
        run (p, s, 133.0, 8.0, 333, &all);
        std::map<int, int> bal; bool neg = false;
        for (auto& e : all) if (! e.cc) { bal[e.note] += e.on ? 1 : -1; if (bal[e.note] < 0 || bal[e.note] > 1) neg = true; }
        CHECK (! neg, "gate: note on/off always alternate");
    }

    // --- pump: CC11 dips on every quarter and swells back to 127
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") };
        Settings s; s.scMode = ScPump; s.scRate = 1.0; s.scDepth = 0.8; s.scRelease = 0.5;
        std::vector<NoteEvent> all;
        auto hits = run (p, s, 120.0, 2.0, 512, &all);
        const double pps = 120.0 / 60.0 / 48000.0;
        int dips = 0, maxV = 0, minV = 127; bool onlyCC11 = true, ordered = true;
        int prevV = 127; double prevQ = -1;
        for (auto& e : all) if (e.cc)
        {
            if (e.note != 11) onlyCC11 = false;
            const double q = e.sample * pps;
            if (q > 3.999) continue;
            if (e.velocity == pumpValue (0.0, s)) { ++dips; if (std::abs (q - std::round (q)) > 0.01) ordered = false; }
            maxV = std::max (maxV, e.velocity); minV = std::min (minV, e.velocity);
            (void) prevV; (void) prevQ;
        }
        CHECK (onlyCC11, "pump: sends CC11 by default");
        CHECK (dips == 4 && ordered, "pump: one dip at every quarter");
        CHECK (minV == 25 && maxV == 127, "pump: 80% depth dips to 25 and recovers to 127");
        int ons = 0; for (auto& h : hits) ons += h.note == 60 && h.ppq < 3.999;
        CHECK (ons == 1, "pump: the chord itself holds (one note-on per slot)");
    }
    // --- pump: stopping the transport (or leaving pump) restores full level
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") };
        Settings s; s.scMode = ScPump; s.scRate = 1.0; s.scCC = 7;
        Engine e; std::vector<NoteEvent> ev;
        Transport t; t.playing = true; t.bpm = 120; t.sampleRate = 48000; t.numSamples = 512; t.ppq = 0.0;
        e.process (p, s, t, ev);
        bool cc7 = false; for (auto& x : ev) cc7 |= x.cc && x.note == 7;
        CHECK (cc7, "pump: CC7 option sends volume");
        t.playing = false; e.process (p, s, t, ev);
        bool reset = false; for (auto& x : ev) reset |= x.cc && x.note == 7 && x.velocity == 127;
        CHECK (reset, "pump: stop resets the controller to 127");
        s.scMode = ScOff; t.playing = true; t.ppq = 0.0; e.process (p, s, t, ev);
        bool anyCC = false; for (auto& x : ev) anyCC |= x.cc;
        CHECK (! anyCC, "pump off: no controller traffic once reset");
    }

    // --- trigger: chords only on incoming notes, chord of the slot under the playhead, released on note-off
    {
        Pattern p; p.numMeasures = 2; p.cells[0] = { 0, bit ("maj") }; p.cells[4] = { 7, bit ("maj") };
        Settings s; s.scMode = ScTrigger;
        Engine e; std::vector<NoteEvent> ev; std::vector<TriggerEvent> tr;
        Transport t; t.playing = true; t.bpm = 120; t.sampleRate = 48000; t.numSamples = 512;
        const double pps = 120.0 / 60.0 / 48000.0;
        std::vector<NoteEvent> all;
        const long total = (long) (4.0 * 48000);   // two bars
        // kick on beats 1 and 3 of each bar, 100 samples long, velocity 90
        std::vector<long> kicks; for (int b = 0; b < 8; b += 2) kicks.push_back ((long) std::lround (b / pps));
        for (long pos = 0; pos < total; pos += 512)
        {
            t.ppq = pos * pps; tr.clear();
            for (long k : kicks)
            {
                if (k >= pos && k < pos + 512) tr.push_back ({ (int) (k - pos), true, 36, 90 });
                if (k + 100 >= pos && k + 100 < pos + 512) tr.push_back ({ (int) (k + 100 - pos), false, 36, 0 });
            }
            std::sort (tr.begin(), tr.end(), [] (auto& a, auto& b) { return a.sample < b.sample; });
            e.process (p, s, t, tr, ev);
            for (auto x : ev) { x.sample += (int) pos; all.push_back (x); }
        }
        int cOn = 0, gOn = 0, offs = 0; bool vel = true, timing = true;
        for (auto& x : all)
        {
            if (x.on) { if (x.note == 60) ++cOn; if (x.note == 71) ++gOn; if (x.velocity != 90) vel = false;
                        bool near = false; for (long k : kicks) near |= std::abs (x.sample - k) <= 1; if (! near) timing = false; }
            else ++offs;
        }
        CHECK (cOn == 2 && gOn == 2, "trigger: each kick fires the chord of the current bar");
        CHECK (timing, "trigger: chords start exactly on the incoming notes");
        CHECK (vel, "trigger: chord velocity follows the incoming note");
        CHECK (offs == 12, "trigger: note-off releases the chord");
    }
    // --- trigger: nothing sounds without incoming notes; stopped transport uses the selected slot
    {
        Pattern p; p.numMeasures = 1; p.cells[0] = { 0, bit ("maj") }; p.cells[2] = { 2, bit ("min") };
        Settings s; s.scMode = ScTrigger;
        auto hits = run (p, s, 120.0, 2.0, 512);
        CHECK (hits.empty(), "trigger: silent without incoming notes");
        s.stoppedCell = 2;
        Engine e; std::vector<NoteEvent> ev; std::vector<TriggerEvent> tr { { 10, true, 60, 70 } };
        Transport t; t.playing = false; t.numSamples = 512; t.sampleRate = 48000;
        e.process (p, s, t, tr, ev);
        std::set<int> n; for (auto& x : ev) if (x.on) n.insert (x.note);
        CHECK (n == std::set<int> ({ 62, 65, 69 }), "trigger while stopped plays the selected slot");
        tr = { { 5, false, 60, 0 } }; e.process (p, s, t, tr, ev);
        int offs = 0; for (auto& x : ev) offs += ! x.on;
        CHECK (offs == 3, "trigger while stopped: key up releases");
    }


    // ================= per-slot settings =================
    {
        Pattern p; p.numMeasures = 2;
        p.cells[0] = { 0, bit ("maj") };
        p.cells[4] = { 0, bit ("maj") };
        p.cells[4].vel = 40; p.cells[4].voicing = 2; p.cells[4].inversion = 1;   // bar 2: soft, Bass+, 1st inversion
        Settings s; s.velocity = 100; s.voicing = 0; s.inversion = 0;
        std::vector<NoteEvent> all;
        auto hits = run (p, s, 120.0, 4.0 - 1e-4, 512, &all);
        std::set<int> bar1, bar2; int v1 = -1, v2 = -1;
        for (auto& h : hits) { if (h.ppq < 3.999) { bar1.insert (h.note); v1 = h.velocity; } else if (h.ppq < 7.999) { bar2.insert (h.note); v2 = h.velocity; } }
        CHECK (bar1 == std::set<int> ({ 60, 64, 67 }) && v1 == 100, "slot settings: an untouched slot follows the sequence");
        CHECK (v2 == 40, "slot settings: per-slot velocity");
        // 1st inversion of C (E G C) then Bass+ adds the root an octave below
        std::set<int> want; for (int n : chordNotes (0, bit ("maj"), 3, 2, 1, 0, 0)) want.insert (n);
        CHECK (bar2 == want, "slot settings: per-slot voicing + inversion");
        // changing the sequence settings leaves the slot's own settings alone
        s.velocity = 90; s.inversion = 2;
        hits = run (p, s, 120.0, 4.0 - 1e-4, 512);
        int vv1 = -1, vv2 = -1; for (auto& h : hits) (h.ppq < 3.999 ? vv1 : vv2) = h.velocity;
        CHECK (vv1 == 90 && vv2 == 40, "slot settings: sequence change doesn't touch slot overrides");
        Cell c = p.cells[4]; CHECK (c.hasOverrides(), "slot settings: hasOverrides");
        c.clearOverrides(); CHECK (! c.hasOverrides() && c.velocity (s) == 90, "slot settings: reset to follow the sequence");
    }
    // the shared (lock-free) copy carries the per-slot settings
    {
        Pattern p; p.cells[3] = { 7, bit ("m7") }; p.cells[3].vel = 77; p.cells[3].voicing = 1; p.cells[3].inversion = 3; p.cells[3].octShift = -1;
        SharedPattern sp; sp.write (p); auto q = sp.read();
        CHECK (q.cells[3].vel == 77 && q.cells[3].voicing == 1 && q.cells[3].inversion == 3 && q.cells[3].octShift == -1 && q.cells[0].voicing == -1,
               "slot settings: survive the UI -> audio handoff");
    }


    // ================= transitions =================
    auto twoBars = [&] (int type, int len, int a, int b) {
        Pattern p; p.numMeasures = 2;
        p.cells[0] = { 0, bit ("maj") };
        p.cells[4] = { 7, bit ("maj") };
        p.cells[4].trType = type; p.cells[4].trLen = len; p.cells[4].trA = a; p.cells[4].trB = b;
        return p;
    };
    const double PPS = 120.0 / 60.0 / 48000.0;
    // none: no controller or pitch-bend traffic at all
    {
        Pattern p = twoBars (TrCut, 4, -1, -1); Settings s; std::vector<NoteEvent> all;
        run (p, s, 120.0, 4.0 - 1e-4, 512, &all);
        bool extra = false; for (auto& e : all) extra |= e.cc || e.bend;
        CHECK (! extra, "transition CUT: no CC / pitch bend");
    }
    // GLITCH: last quarter of bar 1 stutters in 16ths, then G lands on bar 2
    for (int block : { 64, 512, 1000 })
    {
        Pattern p = twoBars (TrGlitch, 4, 0, -1); Settings s; std::vector<NoteEvent> all;
        auto hits = run (p, s, 120.0, 4.0 - 1e-4, block, &all);
        std::vector<double> c; double g = -1;
        for (auto& h : hits) { if (h.note == 60 && h.ppq < 3.999) c.push_back (std::round (h.ppq * 100) / 100); if (h.note == 71 && g < 0) g = h.ppq; }
        const std::vector<double> want { 0.0, 3.0, 3.25, 3.5, 3.75 };
        CHECK (c == want && std::abs (g - 4.0) < 0.001, ("transition GLITCH: stutter grid before the change, block " + std::to_string (block)).c_str());
        std::map<int, int> bal; bool bad = false;
        for (auto& e : all) if (! e.cc && ! e.bend) { bal[e.note] += e.on ? 1 : -1; bad |= bal[e.note] < 0 || bal[e.note] > 1; }
        CHECK (! bad, "transition GLITCH: note on/off alternate");
    }
    // STRUM: G's notes come in 50 ms apart, low to high, even across block boundaries
    for (int dir : { 0, 1 })
    {
        Pattern p = twoBars (TrStrum, 4, 50, dir); Settings s; std::vector<NoteEvent> all;
        run (p, s, 120.0, 4.0 - 1e-4, 512, &all);
        std::vector<std::pair<int, int>> on;   // sample, note
        for (auto& e : all) if (e.on && e.sample >= 96000 - 2 && e.sample < 101000) on.push_back ({ e.sample, e.note });
        bool ok = on.size() == 3;
        std::vector<int> wantNotes = { 67, 71, 74 }; if (dir) std::reverse (wantNotes.begin(), wantNotes.end());
        for (size_t k = 0; ok && k < 3; ++k) ok = std::abs (on[k].first - (96000 + (int) k * 2400)) <= 1 && on[k].second == wantNotes[k];
        CHECK (ok, dir ? "transition STRUM: down, 50 ms apart" : "transition STRUM: up, 50 ms apart, across blocks");
    }
    // FADE: CC11 falls to ~20% by the change, then rises back to full over the next quarter
    {
        Pattern p = twoBars (TrFade, 4, 80, -1); Settings s; std::vector<NoteEvent> all;
        run (p, s, 120.0, 4.0 - 1e-4, 512, &all);
        int minBefore = 127, at45 = -1, last = -1; bool only11 = true;
        for (auto& e : all) if (e.cc)
        {
            only11 &= e.note == 11;
            const double q = e.sample * PPS;
            if (q < 4.0) minBefore = std::min (minBefore, e.velocity);
            if (q <= 4.5) at45 = e.velocity;
            last = e.velocity;
        }
        CHECK (only11, "transition FADE: uses CC11");
        CHECK (minBefore <= 30 && minBefore >= 20, "transition FADE: fades out to the depth before the change");
        CHECK (at45 > 60 && at45 < 110 && last == 127, "transition FADE: fades back in after the change");
    }
    // SLIDE: C -> G bends toward the nearest G (down 5, clamped to the +-2 range), then snaps back for G
    {
        Pattern p = twoBars (TrSlide, 4, 0, -1); Settings s; std::vector<NoteEvent> all;
        run (p, s, 120.0, 4.0 - 1e-4, 512, &all);
        int minBend = 8192; int resetSample = -1, gOn = -1; bool beforeWindow = false;
        for (size_t i = 0; i < all.size(); ++i)
        {
            const auto& e = all[i];
            if (e.bend) { if (e.sample * PPS < 3.0 - 0.01 && e.velocity != 8192) beforeWindow = true; if (e.sample * PPS < 4.0) minBend = std::min (minBend, e.velocity); if (e.velocity == 8192 && e.sample >= 95990 && resetSample < 0) resetSample = (int) i; }
            if (e.on && e.note == 71 && gOn < 0) gOn = (int) i;
        }
        CHECK (! beforeWindow, "transition SLIDE: nothing before its window");
        CHECK (minBend < 200, "transition SLIDE: bends a full range down toward G");
        CHECK (resetSample >= 0 && resetSample < gOn, "transition SLIDE: bend resets before G's notes");
    }
    // TAPE STOP: pitch dives and volume drops before the change; both are back for bar 2
    {
        Pattern p = twoBars (TrTapeStop, 4, 1, -1); Settings s; std::vector<NoteEvent> all;
        run (p, s, 120.0, 4.0 - 1e-4, 512, &all);
        int minBend = 8192, minCC = 127, lastCC = -1, lastBend = -1;
        for (auto& e : all)
        {
            if (e.bend) { if (e.sample * PPS < 4.0) minBend = std::min (minBend, e.velocity); lastBend = e.velocity; }
            if (e.cc)   { if (e.sample * PPS < 4.0) minCC = std::min (minCC, e.velocity); lastCC = e.velocity; }
        }
        CHECK (minBend < 1000 && lastBend == 8192, "transition TAPE STOP: pitch dives, then resets");
        CHECK (minCC < 15 && lastCC == 127, "transition TAPE STOP: volume dives, then resets");
    }
    // stopping the transport resets pitch bend
    {
        Pattern p = twoBars (TrSlide, 4, 0, -1); Settings s;
        Engine e; std::vector<NoteEvent> ev;
        Transport t; t.playing = true; t.bpm = 120; t.sampleRate = 48000; t.numSamples = 512;
        for (double q = 3.5; q < 3.95; q += 512 * PPS) { t.ppq = q; e.process (p, s, t, ev); }
        t.playing = false; e.process (p, s, t, ev);
        bool reset = false; for (auto& x : ev) reset |= x.bend && x.velocity == 8192;
        CHECK (reset, "transitions: stop resets pitch bend");
    }
    // the shared copy carries transitions
    {
        Pattern p = twoBars (TrFade, 8, 60, 1); SharedPattern sp; sp.write (p); auto q = sp.read();
        CHECK (q.cells[4].trType == TrFade && q.cells[4].trLen == 8 && q.cells[4].trA == 60 && q.cells[4].trB == 1, "transitions: survive the UI -> audio handoff");
    }


    // ================= glide curves, slide amount, previous slot =================
    {
        bool ok = true;
        for (int c = 0; c < CurveCount; ++c)
        {
            ok &= std::abs (trCurve (c, 0.0)) < 1e-12 && std::abs (trCurve (c, 1.0) - 1.0) < 1e-12;
            double prev = -1; for (int i = 0; i <= 100; ++i) { const double v = trCurve (c, i / 100.0); ok &= v >= prev - 1e-12; prev = v; }
        }
        CHECK (ok, "curves: every curve runs 0 -> 1 and never goes backwards");
        const double q = 0.25;
        CHECK (trCurve (CurveEarly, q) > trCurve (CurveLinear, q) && trCurve (CurveLinear, q) > trCurve (CurveSmooth, q) && trCurve (CurveSmooth, q) > trCurve (CurveLate, q),
               "curves: early, linear, smooth and late order themselves a quarter of the way in");
        CHECK (std::abs (trCurve (CurveSmooth, 0.5) - 0.5) < 1e-12 && std::abs (trCurve (CurveSharp, 0.5) - 0.5) < 1e-12 && trCurve (CurveSharp, q) < trCurve (CurveSmooth, q),
               "curves: smooth and sharp are symmetrical, and sharp holds longer");
        CHECK (trCurveOf (TrSlide, -1) == CurveSmooth && trCurveOf (TrTapeStop, -1) == CurveDive && trCurveOf (TrFade, -1) == CurveLinear && trCurveOf (TrFade, 99) == CurveLinear,
               "curves: each transition has a default");
    }
    {
        auto bendAt = [&] (Pattern p, double q)
        {
            Settings s; std::vector<NoteEvent> all; run (p, s, 120.0, 4.0 - 1e-4, 64, &all);
            int v = 8192; for (auto& e : all) if (e.bend && e.sample * PPS <= q) v = e.velocity;
            return v;
        };
        auto near = [] (int v, double want, double tol = 80.0) { return std::abs ((double) v - want) <= tol; };
        // C -> G, nearest G is 5 down, clamped to the +-2 range: the full dive is 2 semitones = 8191 steps of the +-2 range
        Pattern base = twoBars (TrSlide, 4, 0, -1);
        CHECK (near (bendAt (base, 3.5), 4096.5), "slide: the default curve is smooth, half way at the middle");
        Pattern lin = base; lin.cells[4].trC = CurveLinear;
        Pattern late = base; late.cells[4].trC = CurveLate;
        CHECK (near (bendAt (lin, 3.25), 8192 - 0.25 * 8191) && near (bendAt (base, 3.25), 8192 - 0.15625 * 8191) && near (bendAt (late, 3.25), 8192 - 0.015625 * 8191),
               "slide: linear, smooth and late curves move differently");
        // a fixed amount: +1 semitone on a +-12 range, ignoring the next chord
        Pattern fixedUp = twoBars (TrSlide, 4, 1, -1); fixedUp.cells[4].trD = 1;
        CHECK (near (bendAt (fixedUp, 3.99), 8192 + 8191.0 / 12.0, 120.0), "slide: a fixed amount rises by exactly that many semitones");
        Pattern clamped = twoBars (TrSlide, 4, 0, -1); clamped.cells[4].trD = -7;
        CHECK (bendAt (clamped, 3.99) < 150, "slide: a fixed amount is limited by the bend range");
        Pattern sameRoot = twoBars (TrSlide, 4, 0, -1); sameRoot.cells[4].root = 0; sameRoot.cells[4].trD = 2;
        CHECK (bendAt (sameRoot, 3.99) > 16000, "slide: a fixed amount works even when the next chord has the same root");
        Pattern intoRest = twoBars (TrSlide, 4, 0, -1); intoRest.cells[4].root = -1; intoRest.cells[4].mask = 0; intoRest.cells[4].trD = -2;
        CHECK (bendAt (intoRest, 3.99) < 150, "slide: a fixed amount works when the next slot is a rest");
        Pattern autoSame = twoBars (TrSlide, 4, 0, -1); autoSame.cells[4].root = 0;
        CHECK (bendAt (autoSame, 3.99) == 8192, "slide: gliding to the same root stays still");
        // tape stop and fade take the curve too
        Pattern tape = twoBars (TrTapeStop, 4, 1, -1), tapeLate = tape; tapeLate.cells[4].trC = CurveLate;
        CHECK (near (bendAt (tape, 3.5), 8192 - 0.25 * 8191.0, 100.0) && near (bendAt (tapeLate, 3.5), 8192 - 0.125 * 8191.0, 100.0),
               "tape stop: dives like x squared by default, and follows a chosen curve");
        auto ccAt = [&] (Pattern p, double q)
        {
            Settings s; std::vector<NoteEvent> all; run (p, s, 120.0, 4.0 - 1e-4, 64, &all);
            int v = 127; for (auto& e : all) if (e.cc && e.sample * PPS <= q) v = e.velocity;
            return v;
        };
        Pattern fade = twoBars (TrFade, 4, 80, -1), fadeLate = fade; fadeLate.cells[4].trC = CurveLate;
        CHECK (std::abs (ccAt (fade, 3.5) - 76) <= 3 && std::abs (ccAt (fadeLate, 3.5) - 114) <= 3, "fade: linear by default, and follows a chosen curve");
        // the shared copy carries the new settings, and untouched slots keep their defaults
        Pattern sp0 = twoBars (TrSlide, 8, 1, -1); sp0.cells[4].trC = CurveEarly; sp0.cells[4].trD = -7;
        SharedPattern sp; sp.write (sp0); auto q = sp.read();
        CHECK (q.cells[4].trC == CurveEarly && q.cells[4].trD == -7 && q.cells[0].trC == -1 && q.cells[0].trD == kSlideAuto, "slide: curve and amount survive the UI -> audio handoff");
    }
    {
        Pattern p; p.numMeasures = 3; p.division[0] = 1; p.division[1] = 4; p.division[2] = 2;
        CHECK (p.previousCell (0) == 10 && p.previousCell (4) == 0 && p.previousCell (5) == 4 && p.previousCell (8) == 7 && p.previousCell (10) == 8 && p.previousCell (7) == 6,
               "previous slot: inside a bar, across bars, and around the loop");
    }

    // ================= arpeggiator =================
    {
        auto arpRun = [&] (Pattern p, int pattern, int octaves, double rate, double gate, int block, std::vector<NoteEvent>* all = nullptr, double seconds = 2.0 - 1e-4)
        {
            Settings s; s.scMode = ScArp; s.scRate = rate; s.scGate = gate; s.arpPattern = pattern; s.arpOctaves = octaves;
            auto hits = run (p, s, 120.0, seconds, block, all);
            hits.erase (std::remove_if (hits.begin(), hits.end(), [seconds] (const Hit& h) { return h.ppq >= seconds * 2.0; }), hits.end());   // the last block can run past the end
            return hits;
        };
        Pattern oneBar; oneBar.numMeasures = 1; oneBar.cells[0] = { 0, bit ("maj7") };   // C E G B = 60 64 67 71
        auto notesOf = [] (const std::vector<Hit>& h, size_t n) { std::vector<int> v; for (size_t i = 0; i < h.size() && i < n; ++i) v.push_back (h[i].note); return v; };
        auto up = arpRun (oneBar, ArpUp, 1, 0.25, 0.5, 512);
        CHECK (up.size() == 16 && notesOf (up, 8) == std::vector<int> ({ 60, 64, 67, 71, 60, 64, 67, 71 }), "arp up: one note per 16th, climbing and repeating");
        bool timed = up.size() == 16; for (size_t i = 0; timed && i < up.size(); ++i) timed &= std::abs (up[i].ppq - 0.25 * (double) i) < 0.002;
        CHECK (timed, "arp: notes land exactly on the grid");
        CHECK (notesOf (arpRun (oneBar, ArpDown, 1, 0.25, 0.5, 512), 6) == std::vector<int> ({ 71, 67, 64, 60, 71, 67 }), "arp down");
        CHECK (notesOf (arpRun (oneBar, ArpUpDown, 1, 0.25, 0.5, 512), 9) == std::vector<int> ({ 60, 64, 67, 71, 67, 64, 60, 64, 67 }), "arp up/down: the ends aren't repeated");
        CHECK (notesOf (arpRun (oneBar, ArpUp, 2, 0.25, 0.5, 512), 9) == std::vector<int> ({ 60, 64, 67, 71, 72, 76, 79, 83, 60 }), "arp: two octaves climb into the next octave");
        auto r1 = arpRun (oneBar, ArpRandom, 1, 0.25, 0.5, 512), r2 = arpRun (oneBar, ArpRandom, 1, 0.25, 0.5, 97);
        std::set<int> distinct, chord { 60, 64, 67, 71 }; bool inChord = true;
        for (auto& h : r1) { distinct.insert (h.note); inChord &= chord.count (h.note) > 0; }
        bool same = r1.size() == r2.size(); for (size_t i = 0; same && i < r1.size(); ++i) same &= r1[i].note == r2[i].note;
        CHECK (inChord && distinct.size() >= 3 && same, "arp random: only chord notes, varied, and the same every time");
        // gate: each note ends half a step later; every note-on has its note-off
        std::vector<NoteEvent> all; arpRun (oneBar, ArpUp, 1, 0.25, 0.5, 512, &all);
        std::map<int, int> bal; bool balanced = true, gateOk = true; double onAt = 0;
        for (auto& e : all)
        {
            if (e.cc || e.bend) continue;
            bal[e.note] += e.on ? 1 : -1; balanced &= bal[e.note] >= 0 && bal[e.note] <= 1;
            if (e.on) onAt = e.sample * PPS; else gateOk &= std::abs (e.sample * PPS - onAt - 0.125) < 0.003 || e.sample * PPS > 3.99;
        }
        CHECK (balanced && gateOk, "arp: one note at a time, each ending at the gate length");
        // block size makes no difference
        auto b1 = arpRun (oneBar, ArpUpDown, 2, 1.0 / 6.0, 0.7, 64), b2 = arpRun (oneBar, ArpUpDown, 2, 1.0 / 6.0, 0.7, 1000);
        bool blocks = b1.size() == b2.size() && ! b1.empty(); for (size_t i = 0; blocks && i < b1.size(); ++i) blocks &= b1[i].note == b2[i].note && std::abs (b1[i].ppq - b2[i].ppq) < 0.002;
        CHECK (blocks, "arp: identical for every block size, with triplet steps");
        // each slot restarts the pattern from its own start; an odd step length leaves a short last step
        Pattern two; two.numMeasures = 2; two.cells[0] = { 0, bit ("maj7") }; two.cells[4] = { 7, bit ("maj") };   // G B D = 67 71 74
        auto h2 = arpRun (two, ArpUp, 1, 1.5, 0.5, 512, nullptr, 4.0 - 1e-4);
        std::vector<std::pair<double, int>> got; for (auto& h : h2) got.push_back ({ std::round (h.ppq * 100) / 100, h.note });
        const std::vector<std::pair<double, int>> want { { 0.0, 60 }, { 1.5, 64 }, { 3.0, 67 }, { 4.0, 67 }, { 5.5, 71 }, { 7.0, 74 } };
        CHECK (got == want, "arp: every slot starts its pattern again, even when the step doesn't fit the slot");
        // rests are silent; transitions that would stutter or strum are left out
        Pattern rest = oneBar; rest.cells[0] = {};
        CHECK (arpRun (rest, ArpUp, 1, 0.25, 0.5, 512).empty(), "arp: a rest slot is silent");
        Pattern glitchy = two; glitchy.cells[4].trType = TrGlitch; glitchy.cells[4].trLen = 4;
        auto hg = arpRun (glitchy, ArpUp, 1, 0.25, 0.5, 512, nullptr, 2.0 - 1e-4);
        CHECK (hg.size() == 16, "arp: GLITCH is ignored while arpeggiating");
        Pattern strummy = two; strummy.cells[4].trType = TrStrum;
        auto hs = arpRun (strummy, ArpUp, 1, 1.0, 0.5, 512, nullptr, 4.0 - 1e-4);
        bool oneAtTheBarline = 0; int atFour = 0; for (auto& h : hs) if (std::abs (h.ppq - 4.0) < 0.01) ++atFour; oneAtTheBarline = atFour == 1;
        CHECK (oneAtTheBarline, "arp: STRUM is ignored while arpeggiating");
        // turning the arp off gives back whole chords
        Settings off; auto chords = run (oneBar, off, 120.0, 1.0, 512);
        CHECK (chords.size() == 4, "arp off: the chord plays whole again");
    }


    // ================= output mix =================
    CHECK (mixDry (50) == 1.0 && mixWet (50) == 1.0, "mix 50: both dry and wet at full");
    CHECK (mixWet (0) == 0.0 && mixDry (0) == 1.0, "mix 0: only the incoming notes");
    CHECK (mixDry (100) == 0.0 && mixWet (100) == 1.0, "mix 100: only NEO's chords");
    CHECK (std::abs (mixWet (25) - 0.5) < 1e-9 && mixDry (25) == 1.0, "mix 25: chords at half velocity");
    CHECK (scaleVelocity (100, 0.5) == 50 && scaleVelocity (1, 0.2) == 1 && scaleVelocity (90, 0.0) == 0, "velocity scaling never drops a note by rounding, only at zero");


    // ================= REDLINE SYNTH =================
    {
        const auto* t = syn::paramTable();
        std::set<std::string> ids; bool okRanges = true, okIds = true;
        for (int i = 0; i < syn::NumParams; ++i)
        {
            ids.insert (t[i].id);
            okIds &= std::string (t[i].id).rfind ("s_", 0) == 0;
            okRanges &= t[i].min < t[i].max && t[i].def >= t[i].min && t[i].def <= t[i].max && t[i].skew > 0.f;
            if (t[i].kind == syn::Kind::Choice) okRanges &= t[i].choices != nullptr;
        }
        CHECK ((int) ids.size() == syn::NumParams && okIds, "synth: parameter ids are unique and prefixed s_");
        CHECK (okRanges, "synth: every default is inside its range");
        CHECK (syn::paramIndex ("s_cutoff") == syn::Cutoff && syn::paramIndex ("s_bend") == syn::Bend && syn::paramIndex ("s_range") == syn::Range
               && syn::paramIndex ("s_chorus2") == syn::Chorus2 && syn::paramIndex ("s_fr") == syn::FltR && syn::paramIndex ("s_lforate") == syn::LfoRate,
               "synth: parameter table matches the enum order");
        CHECK (syn::paramIndex ("nope") == -1, "synth: unknown parameter id");
    }
    {
        // pitch: A4 on the 8' range is 440 Hz, 16' is 220, 4' is 880, +100 cents is one semitone, bend moves by the bend range
        auto v = plainSaw();
        auto freqOf = [&] (std::array<float, syn::NumParams> p, int note, int bendValue = 8192)
        {
            auto s = makeSynth (p);
            s.pitchBend (bendValue);
            s.noteOn (note, 100);
            auto out = renderSynth (s, 1.2);
            return crossingsPerSecond (out, 24000, 57600, 48000.0);
        };
        CHECK (std::abs (freqOf (v, 69) - 440.0) < 1.5, "synth: A4 sounds at 440 Hz");
        auto low = v; low[syn::Range] = 0;
        CHECK (std::abs (freqOf (low, 69) - 220.0) < 1.0, "synth: 16' range is an octave down");
        auto high = v; high[syn::Range] = 2;
        CHECK (std::abs (freqOf (high, 69) - 880.0) < 3.0, "synth: 4' range is an octave up");
        auto tuned = v; tuned[syn::Tune] = 100.f;
        CHECK (std::abs (freqOf (tuned, 69) - 440.0 * std::pow (2.0, 1.0 / 12.0)) < 2.0, "synth: tune +100 cents is one semitone");
        CHECK (std::abs (freqOf (v, 69, 16383) - 440.0 * std::pow (2.0, 2.0 / 12.0 * 16383.0 / 16384.0 * 1.0)) < 3.0, "synth: pitch bend up by the bend range (2 st)");
        auto wide = v; wide[syn::Bend] = 12.f;
        CHECK (std::abs (freqOf (wide, 69, 16383) - 880.0) < 6.0, "synth: a 12 st bend range reaches the octave");
    }
    {
        // the filter closes the sound: a low cutoff leaves much less high-frequency content than an open one
        auto brightness = [&] (float cutoff)
        {
            auto v = plainSaw(); v[syn::Cutoff] = cutoff; v[syn::Range] = 1;
            auto s = makeSynth (v); s.noteOn (57, 100);
            auto out = renderSynth (s, 0.6);
            double e = 0, d = 0;
            for (size_t i = 9600; i + 1 < out.size(); ++i) { e += out[i] * out[i]; d += (out[i + 1] - out[i]) * (out[i + 1] - out[i]); }
            return d / std::max (e, 1e-12);
        };
        CHECK (brightness (0.25f) < brightness (1.f) * 0.2, "synth: lowering the cutoff removes high frequencies");
        // the high-pass thins the low end
        auto bass = [&] (float hpf)
        {
            auto v = plainSaw(); v[syn::Hpf] = hpf; v[syn::Range] = 0;
            auto s = makeSynth (v); s.noteOn (36, 100);
            auto out = renderSynth (s, 0.6);
            double e = 0; for (size_t i = 9600; i < out.size(); ++i) e += out[i] * out[i];
            return std::sqrt (e / (double) (out.size() - 9600));
        };
        CHECK (bass (0.9f) < bass (0.f) * 0.4, "synth: the high-pass removes low frequencies");
    }
    {
        // envelope shape: attack time, sustain level, release to silence, voices free themselves
        auto v = plainSaw(); v[syn::AmpA] = 0.2f; v[syn::AmpS] = 0.5f; v[syn::AmpD] = 0.1f; v[syn::AmpR] = 0.2f; v[syn::Volume] = 1.f;
        auto s = makeSynth (v); s.noteOn (60, 127);
        auto out = renderSynth (s, 1.0);
        const float early = peakOf (out, 0, 2400), mid = peakOf (out, 9000, 11000), sus = peakOf (out, 40000, 48000);
        CHECK (early < mid * 0.5f && sus < mid && sus > mid * 0.2f, "synth: attack ramps in, then settles to the sustain level");
        s.noteOff (60);
        auto tail = renderSynth (s, 1.0);
        CHECK (peakOf (tail, 0, 100) > 0.01f && peakOf (tail, 40000, 48000) < 1e-3f && s.activeVoices() == 0, "synth: release fades to silence and frees the voice");
        // silence before any note
        auto quiet = makeSynth (v);
        CHECK (peakOf (renderSynth (quiet, 0.2), 0, 9600) == 0.f, "synth: silent with no notes");
    }
    {
        // polyphony and stability
        auto v = syn::defaultValues(); v[syn::Res] = 1.f; v[syn::EnvAmt] = 1.f; v[syn::Cutoff] = 0.1f; v[syn::Chorus1] = 1.f; v[syn::Spread] = 30.f;
        v[syn::Pulse] = 1.f; v[syn::Sub] = 1.f; v[syn::Noise] = 1.f; v[syn::Tri] = 1.f; v[syn::Hpf] = 0.5f;
        auto s = makeSynth (v);
        for (int n = 30; n < 54; ++n) s.noteOn (n, 120);
        CHECK (s.activeVoices() == syn::kMaxVoices, "synth: 24 notes are shared across 16 voices");
        auto out = renderSynth (s, 2.0);
        CHECK (peakOf (out, 0, out.size()) <= 1.0001f, "synth: full polyphony at maximum resonance stays finite and limited");
        s.controller (123, 0);
        auto tail = renderSynth (s, 3.0);
        CHECK (peakOf (tail, 120000, tail.size()) < 1e-3f, "synth: all-notes-off lets everything release");
        s.noteOn (60, 100); s.controller (120, 0);
        CHECK (s.activeVoices() == 0, "synth: all-sound-off silences immediately");
        // a repeated note reuses its voice
        auto s2 = makeSynth (syn::defaultValues());
        s2.noteOn (60, 100); s2.noteOn (60, 100);
        CHECK (s2.activeVoices() == 1, "synth: the same note twice uses one voice");
    }
    {
        // velocity, expression, volume, sustain pedal
        auto v = plainSaw(); v[syn::Vel] = 1.f; v[syn::Volume] = 1.f;
        auto level = [&] (int vel) { auto s = makeSynth (v); s.noteOn (60, vel); auto o = renderSynth (s, 0.4); return peakOf (o, 9600, o.size()); };
        CHECK (level (127) > level (40) * 2.f, "synth: velocity changes the volume");
        auto s = makeSynth (v); s.controller (11, 64); s.noteOn (60, 127);
        auto half = renderSynth (s, 0.4);
        auto s2 = makeSynth (v); s2.noteOn (60, 127);
        auto full = renderSynth (s2, 0.4);
        CHECK (peakOf (half, 9600, half.size()) < peakOf (full, 9600, full.size()) * 0.7f, "synth: CC11 expression lowers the level");
        auto sp = makeSynth (v); sp.controller (64, 127); sp.noteOn (60, 100); sp.noteOff (60);
        renderSynth (sp, 1.0);
        CHECK (sp.activeVoices() == 1, "synth: the sustain pedal holds a released note");
        sp.controller (64, 0);
        renderSynth (sp, 2.0);
        CHECK (sp.activeVoices() == 0, "synth: letting go of the pedal releases it");
    }
    {
        // chorus makes the sound stereo; without it both sides match
        auto v = plainSaw(); v[syn::Volume] = 1.f;
        std::vector<float> r;
        auto s = makeSynth (v); s.noteOn (60, 100);
        auto l = renderSynth (s, 0.3, 48000.0, &r);
        bool same = true; for (size_t i = 0; i < l.size(); ++i) same &= l[i] == r[i];
        CHECK (same, "synth: no chorus gives identical left and right");
        v[syn::Chorus1] = 1.f;
        auto sc = makeSynth (v); sc.noteOn (60, 100);
        l = renderSynth (sc, 0.5, 48000.0, &r);
        double diff = 0; for (size_t i = 12000; i < l.size(); ++i) diff += std::abs (l[i] - r[i]);
        CHECK (diff > 1.0, "synth: chorus spreads the sound across both sides");
    }
    {
        // factory sounds: 7 styles x (lead, chord, bass), unique names, valid values, audible and well behaved
        const auto& list = syn::presets();
        // 8 styles: Synthwave has 4 sets and Outrun 2, the others 1, each a lead, a chord and a bass
        int count[syn::NumStyles][syn::NumRoles] = {};
        std::set<std::string> names, jpNames; bool valid = true;
        const auto* t = syn::paramTable();
        for (const auto& p : list)
        {
            names.insert (p.name); jpNames.insert (p.jp); ++count[p.style][p.role];
            for (const auto& kv : p.set)
                valid &= kv.first >= 0 && kv.first < syn::NumParams && kv.second >= t[kv.first].min && kv.second <= t[kv.first].max;
        }
        bool sets = true;
        for (int st = 0; st < syn::NumStyles; ++st)
        {
            const int want = st == syn::Synthwave ? 4 : st == syn::Outrun ? 2 : 1;
            for (int r = 0; r < syn::NumRoles; ++r) sets &= count[st][r] == want;
        }
        CHECK ((int) list.size() == 36, "synth presets: 36 factory sounds");
        CHECK (names.size() == list.size() && jpNames.size() == list.size(), "synth presets: every name is unique");
        CHECK (sets, "synth presets: every set has a lead, a chord and a bass (4 Synthwave sets, 2 Outrun, 1 for each other style)");
        CHECK (valid, "synth presets: every setting is a real parameter inside its range");
        // the original 21 sounds keep their positions, because projects remember a sound by position
        CHECK (std::string (list[0].name) == "REDLINE CHASER" && std::string (list[20].name) == "SUBMARINE LOUNGE" && std::string (list[21].name) == "MIDNIGHT CRUISER",
               "synth presets: new sounds are appended after the original 21");
        const auto& order = syn::presetOrder();
        std::set<int> seen (order.begin(), order.end());
        bool grouped = order.size() == list.size() && seen.size() == list.size();
        for (size_t i = 1; i < order.size(); ++i) grouped &= list[(size_t) order[i - 1]].style <= list[(size_t) order[i]].style;
        CHECK (grouped, "synth presets: the display order covers every sound, grouped by style");

        bool audible = true, tidy = true;
        for (const auto& p : list)
        {
            auto s = makeSynth (syn::presetValues (p));
            const int base = p.role == syn::Bass ? 36 : p.role == syn::Chord ? 48 : 72;
            const int notes[] = { base, base + 4, base + 7, base + 11 };
            const int count = p.role == syn::Chord ? 4 : 1;
            for (int i = 0; i < count; ++i) s.noteOn (notes[i], 100);
            auto hold = renderSynth (s, 1.5);
            for (int i = 0; i < count; ++i) s.noteOff (notes[i]);
            auto tail = renderSynth (s, 5.0);
            const float pk = peakOf (hold, 0, hold.size());
            if (! (pk > 0.04f && pk < 1.0001f)) { audible = false; std::printf ("  preset level: %s peak %.3f\n", p.name, (double) pk); }
            if (! (peakOf (tail, tail.size() - 24000, tail.size()) < 2e-3f && s.activeVoices() == 0)) { tidy = false; std::printf ("  preset tail: %s\n", p.name); }
        }
        CHECK (audible, "synth presets: each plays at a sensible level");
        CHECK (tidy, "synth presets: each releases to silence");
    }

    // ---- MIDI import: a sequence's own notes come back as the same chords
    {
        Settings s;
        Pattern p; p.numMeasures = 4;
        p.division[1] = 2; p.division[2] = 4;
        p.cells[0].root = 0; p.cells[0].mask = bit ("maj");
        p.cells[4].root = 5; p.cells[4].mask = bit ("maj7");
        p.cells[6].root = 7; p.cells[6].mask = bit ("7");
        p.cells[8].root = 9; p.cells[8].mask = bit ("min");
        p.cells[9].root = 2; p.cells[9].mask = bit ("m7"); p.cells[9].octShift = -1;
        p.cells[10].root = 7; p.cells[10].mask = bit ("maj"); p.cells[10].inversion = 1;   // an inversion: comes back as exact notes
        p.cells[11].root = 0; p.cells[11].mask = bit ("maj"); p.cells[11].addMask = offsetBit (14);   // a keyboard edit
        p.cells[12].root = 4; p.cells[12].mask = 0; p.cells[12].addMask = offsetBit (0) | offsetBit (7) | offsetBit (10);   // custom notes
        std::vector<ImportNote> in;
        for (int c = 0; c < kCells; ++c)
        {
            if (p.cells[c].isRest()) continue;
            const int m = c / 4, sub = c % 4, step = Pattern::quarterStep (p.division[m]);
            for (int n : p.cells[c].notes (s)) in.push_back ({ m * 4.0 + sub, m * 4.0 + sub + step, n, 100 });
        }
        const auto r = importNotes (in, s);
        CHECK (r.bars == 4, "import: four bars");
        bool same = r.pattern.division[1] == 2 && r.pattern.division[2] == 4 && r.pattern.division[0] == 1 && r.pattern.division[3] == 1;
        CHECK (same, "import: bar splits found");
        bool notesSame = true;
        for (int c = 0; c < kCells; ++c) if (p.cells[c].notes (s) != r.pattern.cells[c].notes (s)) { notesSame = false; std::printf ("  import: slot %d differs\n", c); }
        CHECK (notesSame, "import: every slot plays the same notes");
        CHECK (r.pattern.cells[0].mask == bit ("maj") && r.pattern.cells[0].root == 0, "import: a plain chord is recognised as a chord type");
        CHECK (r.pattern.cells[4].mask == bit ("maj7") && r.pattern.cells[6].mask == bit ("7"), "import: seventh chords are recognised");
        CHECK (r.pattern.cells[12].mask == 0 && r.pattern.cells[12].root == 4, "import: unknown notes become custom notes on the lowest note");
        CHECK (r.slots == 8, "import: slots counted");

        // sustained chords, an arpeggio and notes past 8 bars
        std::vector<ImportNote> arp;
        const int cm[] = { 60, 64, 67, 64 };
        for (int i = 0; i < 4; ++i) arp.push_back ({ (double) i, i + 1.0, cm[i], 90 });
        const auto ra = importNotes (arp, s);
        CHECK (ra.bars == 1 && ra.pattern.division[0] == 1 && ra.pattern.cells[0].mask == bit ("maj"), "import: an arpeggio becomes its chord");
        std::vector<ImportNote> longer = { { 0, 40, 60, 100 } };
        CHECK (importNotes (longer, s).tooLong && importNotes (longer, s).bars == kMaxMeasures, "import: more than 8 bars is cut and reported");
        CHECK (importNotes ({}, s).slots == 0, "import: an empty file gives an empty sequence");

        // the sequence's voicing must not change imported notes
        Settings sp = s; sp.voicing = Spread; sp.inversion = 1;
        const auto rs = importNotes (in, sp);
        bool kept = true;
        for (int c = 0; c < kCells; ++c) if (rs.pattern.cells[c].notes (sp) != p.cells[c].notes (s)) kept = false;
        CHECK (kept, "import: voicing and inversion settings don't change the imported notes");
    }

    std::printf ("%d/%d checks passed\n", checks - fails, checks);
    return fails ? 1 : 0;
}
