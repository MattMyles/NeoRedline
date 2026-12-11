// Unit tests for the NEO // REDLINE sequencing engine.
#include "../Source/SeqEngine.h"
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
struct Hit { double ppq; int note; };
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
            if (x.on) hits.push_back ({ t.ppq + x.sample * pps, x.note });
            if (all) { auto y = x; y.sample += (int) pos; all->push_back (y); }
        }
    }
    return hits;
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

    // --- held preview (space bar): plays until released
    {
        Engine e; std::vector<NoteEvent> ev; Transport t; t.playing = false; t.sampleRate = 48000; t.numSamples = 512; Pattern p;
        e.requestPreview (Cell { 0, bit ("maj7") }, 30.0);
        e.process (p, Settings(), t, ev);
        int ons = 0; for (auto& x : ev) ons += x.on;
        int offs = 0; for (int i = 0; i < 50; ++i) { e.process (p, Settings(), t, ev); for (auto& x : ev) offs += ! x.on; }
        CHECK (ons == 4 && offs == 0, "held chord keeps sounding while the key is down");
        e.releasePreview(); e.process (p, Settings(), t, ev);
        offs = 0; for (auto& x : ev) offs += ! x.on;
        CHECK (offs == 4, "releasing the key stops the chord");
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

    std::printf ("%d/%d checks passed\n", checks - fails, checks);
    return fails ? 1 : 0;
}
