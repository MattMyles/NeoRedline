// Unit tests for the NEO // REDLINE sequencing engine.
#include "../Source/SeqEngine.h"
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


    // ================= output mix =================
    CHECK (mixDry (50) == 1.0 && mixWet (50) == 1.0, "mix 50: both dry and wet at full");
    CHECK (mixWet (0) == 0.0 && mixDry (0) == 1.0, "mix 0: only the incoming notes");
    CHECK (mixDry (100) == 0.0 && mixWet (100) == 1.0, "mix 100: only NEO's chords");
    CHECK (std::abs (mixWet (25) - 0.5) < 1e-9 && mixDry (25) == 1.0, "mix 25: chords at half velocity");
    CHECK (scaleVelocity (100, 0.5) == 50 && scaleVelocity (1, 0.2) == 1 && scaleVelocity (90, 0.0) == 0, "velocity scaling never drops a note by rounding, only at zero");

    std::printf ("%d/%d checks passed\n", checks - fails, checks);
    return fails ? 1 : 0;
}
