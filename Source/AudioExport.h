#pragma once
// Offline audio render of a sequence through the REDLINE SYNTH engine (no JUCE).
// It runs the same LayeredEngine, MIX and LEVEL rules as the plugin does while playing,
// but faster than real time and from the top of the loop, then lets the sound ring out.
#include "SeqEngine.h"
#include "SynthEngine.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace c8
{
struct ExportSettings
{
    Settings settings;          // octave, velocity, voicing, sidechain ... (as the plugin plays them)
    bool perLayer = false;      // true: layers[] holds each layer's own settings (settings is then ignored)
    Settings layers[kLayers];
    int mix = 50;               // 0..100, only the chords (wet side) are heard offline
    int level = 100;            // 0..100 %
    int levelMode = 0;          // 0 velocity, 1 CC7, 2 CC11
    double bpm = 120.0;
    int tsNum = 4, tsDen = 4;
    int loops = 1;              // passes through the loop
    int sampleRate = 44100;
    bool ringOut = false;       // false: the file ends exactly with the last bar (a very short fade, so it doesn't click); true: the sound rings out until it is nearly silent
    double endFadeSeconds = 0.03;
    double maxTailSeconds = 10.0;
    float peakCeiling = 0.891f; // -1 dBFS: a render louder than this is turned down to it (never turned up), so stacked layers don't clip
};

struct RenderedAudio
{
    std::vector<float> left, right;
};

// pats / on: one Pattern per layer and which layers are switched on; synthParams: each layer's sound (syn::NumParams values).
inline RenderedAudio renderSequenceAudio (const Pattern* pats, const bool* on, const float (*synthParams)[syn::NumParams], const ExportSettings& x)
{
    RenderedAudio out;
    const double sr = (double) x.sampleRate;
    const double bpm = std::max (20.0, x.bpm);
    const int numMeasures = std::max (1, std::min (kMaxMeasures, pats[0].numMeasures));
    const double barLen = std::max (1, x.tsNum) * 4.0 / std::max (1, x.tsDen);
    const double secondsPerQuarter = 60.0 / bpm;
    const long total = (long) std::llround (barLen * numMeasures * std::max (1, x.loops) * secondsPerQuarter * sr);

    syn::Synth synth;
    synth.prepare (sr);
    for (int l = 0; l < kLayers; ++l) synth.setChannelParams (l, synthParams[l]);

    Settings s[kLayers];
    for (int l = 0; l < kLayers; ++l)
    {
        s[l] = x.perLayer ? x.layers[l] : x.settings;
        if (s[l].scMode == ScTrigger) s[l].scMode = ScOff;   // nothing to trigger offline
    }

    const double wet = mixWet (x.mix);
    const int levelCC = x.levelMode == 1 ? 7 : x.levelMode == 2 ? 11 : -1;
    const double lv = x.levelMode == 0 ? x.level / 100.0 : 1.0;
    if (levelCC > 0 && x.level < 100)
        for (int c = 0; c < syn::kChannels; ++c) synth.controller (levelCC, (int) std::lround (127.0 * x.level / 100.0), c);

    LayeredEngine engine;
    engine.reset();
    engine.setCombineNotes (false);         // the synth gives every layer its own voices, so nothing needs merging
    engine.setPerLayerControllers (true);   // each layer has its own fades, glides and pump; the synth keeps them apart
    std::vector<NoteEvent> events;
    events.reserve (1024);
    const std::vector<TriggerEvent> none;

    Transport t;
    t.bpm = bpm; t.sampleRate = sr; t.tsNum = x.tsNum; t.tsDen = x.tsDen;
    constexpr int kBlock = 256;
    out.left.reserve ((size_t) total + (size_t) (sr * 2));
    out.right.reserve ((size_t) total + (size_t) (sr * 2));

    auto renderBlock = [&] (int n)
    {
        const size_t base = out.left.size();
        out.left.resize (base + (size_t) n);
        out.right.resize (base + (size_t) n);
        float* l = out.left.data() + base;
        float* r = out.right.data() + base;
        int at = 0;
        for (const auto& e : events)
        {
            const int idx = std::max (at, std::min (n, e.sample));
            if (idx > at) { synth.render (l + at, r + at, idx - at); at = idx; }
            if (e.bend) synth.pitchBend (e.velocity, e.layer);
            else if (e.cc) synth.controller (e.note, e.note == levelCC ? (int) std::lround (e.velocity * x.level / 100.0) : e.velocity, e.layer);
            else if (e.on) { const int v = scaleVelocity (e.velocity, wet * lv); if (v > 0) synth.noteOn (e.note, v, e.layer); }
            else synth.noteOff (e.note, e.layer);
        }
        if (at < n) synth.render (l + at, r + at, n - at);
    };

    t.playing = true;
    for (long pos = 0; pos < total; pos += kBlock)
    {
        t.numSamples = (int) std::min ((long) kBlock, total - pos);
        t.ppq = (double) pos / sr / secondsPerQuarter;
        engine.process (pats, on, s, t, none, events);
        renderBlock (t.numSamples);
    }

    constexpr float kQuiet = 1e-3f;   // -60 dB: below this the end of a ring-out is taken as silence
    if (! x.ringOut)
    {
        // the file is exactly the bars asked for: whatever is still sounding is faded out over the last few milliseconds
        const long n = std::min ((long) out.left.size(), std::max (1L, (long) (x.endFadeSeconds * sr)));
        for (long i = 0; i < n; ++i)
        {
            const float g = (float) (n - 1 - i) / (float) n;
            out.left[out.left.size() - (size_t) n + (size_t) i] *= g;
            out.right[out.right.size() - (size_t) n + (size_t) i] *= g;
        }
    }

    // let go of everything, then let the sound ring out until it is quiet
    t.playing = false;
    t.numSamples = kBlock;
    long quiet = 0, tail = 0;
    const long maxTail = x.ringOut ? (long) (x.maxTailSeconds * sr) : 0, needQuiet = (long) (0.25 * sr);
    while (tail < maxTail && quiet < needQuiet)
    {
        engine.process (pats, on, s, t, none, events);
        const size_t base = out.left.size();
        renderBlock (kBlock);
        for (size_t i = base; i < out.left.size(); ++i)
        {
            if (std::max (std::abs (out.left[i]), std::abs (out.right[i])) > kQuiet) quiet = 0; else ++quiet;
        }
        tail += kBlock;
    }
    // drop the silence the loop above waited through, keeping a short pad
    long keep = (long) out.left.size();
    if (x.ringOut)
    {
        while (keep > total && std::max (std::abs (out.left[(size_t) keep - 1]), std::abs (out.right[(size_t) keep - 1])) <= kQuiet) --keep;
        keep = std::min ((long) out.left.size(), std::max (total, keep) + (long) (0.05 * sr));
    }
    else keep = total;
    out.left.resize ((size_t) keep);
    out.right.resize ((size_t) keep);

    float peak = 0.f;
    for (size_t i = 0; i < out.left.size(); ++i) peak = std::max ({ peak, std::abs (out.left[i]), std::abs (out.right[i]) });
    if (x.peakCeiling > 0.f && peak > x.peakCeiling)
    {
        const float g = x.peakCeiling / peak;
        for (auto& v : out.left) v *= g;
        for (auto& v : out.right) v *= g;
    }
    return out;
}

// every layer with the same sound
inline RenderedAudio renderSequenceAudio (const Pattern* pats, const bool* on, const float* synthParams, const ExportSettings& x)
{
    float all[kLayers][syn::NumParams];
    for (auto& row : all) std::memcpy (row, synthParams, sizeof row);
    return renderSequenceAudio (pats, on, all, x);
}
} // namespace c8
