#pragma once
// REDLINE SYNTH engine: a JUCE-free polyphonic synthesizer in the spirit of the Roland Juno series.
// One DCO per voice (saw, pulse, sub, plus our own triangle and detune spread), noise, a high-pass,
// a 24 dB/oct resonant low-pass, two ADSR envelopes, an LFO and a stereo chorus.
// It is our own design, not a circuit model.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace c8::syn
{
constexpr int kMaxVoices = 32;
constexpr int kChannels = 4;         // note, pitch-bend and volume / expression channels (the sequencer's four layers)
constexpr int kBlock = 16;          // control-rate block, in samples
constexpr double kPi = 3.14159265358979323846;

enum Param
{
    Range, Saw, Pulse, Tri, Sub, Noise, Pw, PwmDepth, PwmMode, Spread, Tune,
    Hpf, Cutoff, Res, EnvAmt, LfoFilt, KeyFol,
    AmpA, AmpD, AmpS, AmpR, FltA, FltD, FltS, FltR,
    LfoRate, LfoDelay, LfoPitch, Chorus1, Chorus2,
    Vel, Volume, Bend,
    NumParams
};

enum class Kind { Float, Int, Bool, Choice };
enum class Unit { Plain, Pct, SignedPct, Sec, Cents, SignedCents, CutHz, HpfHz, Hz, Semi };

struct ParamInfo
{
    const char* id; const char* name;
    float min, max, def, skew;
    Kind kind; Unit unit;
    const char* choices;   // '|' separated, for Choice parameters
};

inline const ParamInfo* paramTable()
{
    static const ParamInfo t[NumParams] = {
        { "s_range",    "Range",             0.f,   2.f,  1.f,   1.f, Kind::Choice, Unit::Plain,       "16'|8'|4'" },
        { "s_saw",      "Saw",               0.f,   1.f,  1.f,   1.f, Kind::Bool,   Unit::Plain,       nullptr },
        { "s_pulse",    "Pulse",             0.f,   1.f,  0.f,   1.f, Kind::Bool,   Unit::Plain,       nullptr },
        { "s_tri",      "Triangle",          0.f,   1.f,  0.f,   1.f, Kind::Bool,   Unit::Plain,       nullptr },
        { "s_sub",      "Sub",               0.f,   1.f,  0.f,   1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_noise",    "Noise",             0.f,   1.f,  0.f,   1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_pw",       "Pulse width",       0.05f, 0.5f, 0.5f,  1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_pwm",      "PWM depth",         0.f,   1.f,  0.f,   1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_pwmmode",  "PWM source",        0.f,   2.f,  0.f,   1.f, Kind::Choice, Unit::Plain,       "MAN|LFO|ENV" },
        { "s_spread",   "Spread",            0.f,  50.f,  0.f,   1.f, Kind::Float,  Unit::Cents,       nullptr },
        { "s_tune",     "Tune",           -100.f, 100.f,  0.f,   1.f, Kind::Float,  Unit::SignedCents, nullptr },
        { "s_hpf",      "High-pass",         0.f,   1.f,  0.f,   1.f, Kind::Float,  Unit::HpfHz,       nullptr },
        { "s_cutoff",   "Cutoff",            0.f,   1.f,  0.7f,  1.f, Kind::Float,  Unit::CutHz,       nullptr },
        { "s_res",      "Resonance",         0.f,   1.f,  0.1f,  1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_envamt",   "Filter env",       -1.f,   1.f,  0.3f,  1.f, Kind::Float,  Unit::SignedPct,   nullptr },
        { "s_lfofilt",  "Filter LFO",        0.f,   1.f,  0.f,   1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_keyfol",   "Key follow",        0.f,   1.f,  0.5f,  1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_aa",       "Amp attack",        0.001f, 10.f, 0.01f, 0.3f, Kind::Float, Unit::Sec,        nullptr },
        { "s_ad",       "Amp decay",         0.001f, 10.f, 0.3f,  0.3f, Kind::Float, Unit::Sec,        nullptr },
        { "s_as",       "Amp sustain",       0.f,   1.f,  0.8f,  1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_ar",       "Amp release",       0.001f, 10.f, 0.3f,  0.3f, Kind::Float, Unit::Sec,        nullptr },
        { "s_fa",       "Filter attack",     0.001f, 10.f, 0.01f, 0.3f, Kind::Float, Unit::Sec,        nullptr },
        { "s_fd",       "Filter decay",      0.001f, 10.f, 0.4f,  0.3f, Kind::Float, Unit::Sec,        nullptr },
        { "s_fs",       "Filter sustain",    0.f,   1.f,  0.3f,  1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_fr",       "Filter release",    0.001f, 10.f, 0.4f,  0.3f, Kind::Float, Unit::Sec,        nullptr },
        { "s_lforate",  "LFO rate",          0.1f,  30.f, 5.f,   0.4f, Kind::Float, Unit::Hz,          nullptr },
        { "s_lfodelay", "LFO delay",         0.f,    3.f, 0.f,   0.5f, Kind::Float, Unit::Sec,         nullptr },
        { "s_lfopitch", "LFO pitch",         0.f,    1.f, 0.f,   1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_chorus1",  "Chorus I",          0.f,    1.f, 0.f,   1.f, Kind::Bool,   Unit::Plain,       nullptr },
        { "s_chorus2",  "Chorus II",         0.f,    1.f, 0.f,   1.f, Kind::Bool,   Unit::Plain,       nullptr },
        { "s_vel",      "Velocity",          0.f,    1.f, 0.6f,  1.f, Kind::Float,  Unit::Pct,         nullptr },
        { "s_volume",   "Volume",            0.f,    1.4f, 0.7f,  1.f, Kind::Float,  Unit::Pct,         nullptr },   // above 100 % is extra gain (the quietest sounds, and balancing layers)
        { "s_bend",     "Bend range",        1.f,   24.f, 2.f,   1.f, Kind::Int,    Unit::Semi,        nullptr },
    };
    return t;
}

inline int paramIndex (const char* id)
{
    const auto* t = paramTable();
    for (int i = 0; i < NumParams; ++i) if (std::strcmp (t[i].id, id) == 0) return i;
    return -1;
}

inline std::array<float, NumParams> defaultValues()
{
    std::array<float, NumParams> v {};
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = paramTable()[i].def;
    return v;
}

inline float cutoffHz (float x) { return 30.f * std::pow (600.f, std::min (1.f, std::max (0.f, x))); }
inline float hpfHz (float x)    { return 20.f * std::pow (75.f, std::min (1.f, std::max (0.f, x))); }

inline std::string formatValue (const ParamInfo& p, float v)
{
    char b[32];
    switch (p.unit)
    {
        case Unit::Plain:
        default:                std::snprintf (b, sizeof b, "%.2f", (double) v); break;
        case Unit::Pct:         std::snprintf (b, sizeof b, "%d%%", (int) std::lround (v * 100.f)); break;
        case Unit::SignedPct:   std::snprintf (b, sizeof b, "%+d%%", (int) std::lround (v * 100.f)); break;
        case Unit::Sec:         if (v < 1.f) std::snprintf (b, sizeof b, "%d ms", (int) std::lround (v * 1000.f));
                                else         std::snprintf (b, sizeof b, "%.2f s", (double) v); break;
        case Unit::Cents:       std::snprintf (b, sizeof b, "%d c", (int) std::lround (v)); break;
        case Unit::SignedCents: std::snprintf (b, sizeof b, "%+d c", (int) std::lround (v)); break;
        case Unit::CutHz:
        case Unit::HpfHz:
        {
            if (p.unit == Unit::HpfHz && v < 0.01f) { std::snprintf (b, sizeof b, "OFF"); break; }
            const float hz = p.unit == Unit::CutHz ? cutoffHz (v) : hpfHz (v);
            if (hz >= 1000.f) std::snprintf (b, sizeof b, "%.1f kHz", (double) (hz / 1000.f));
            else              std::snprintf (b, sizeof b, "%d Hz", (int) std::lround (hz));
            break;
        }
        case Unit::Hz:          std::snprintf (b, sizeof b, "%.1f Hz", (double) v); break;
        case Unit::Semi:        std::snprintf (b, sizeof b, "%d st", (int) std::lround (v)); break;
    }
    return b;
}

namespace dsp
{
inline float softClip (float x)
{
    x = std::min (3.f, std::max (-3.f, x));
    return x * (27.f + x * x) / (27.f + 9.f * x * x);
}

inline float polyBlep (double t, double dt)
{
    if (t < dt)       { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.f;
}

inline float sawOsc (double ph, double dt) { return (float) (2.0 * ph - 1.0) - polyBlep (ph, dt); }

inline float pulseOsc (double ph, double dt, double width)
{
    float v = ph < width ? 1.f : -1.f;
    v += polyBlep (ph, dt);
    double t = ph - width; if (t < 0.0) t += 1.0;
    v -= polyBlep (t, dt);
    return v;
}

inline float triOsc (double ph) { return (float) (4.0 * std::abs (ph - 0.5) - 1.0); }

struct Env
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float level = 0.f;
    void gateOn()  { stage = Attack; }
    void gateOff() { if (stage != Idle) stage = Release; }
    void kill()    { stage = Idle; level = 0.f; }
    float tick (float attackInc, float decayCoef, float sustain, float releaseCoef)
    {
        switch (stage)
        {
            case Attack:  level += attackInc; if (level >= 1.f) { level = 1.f; stage = Decay; } break;
            case Decay:   level = sustain + (level - sustain) * decayCoef;
                          if (std::abs (level - sustain) < 1e-5f) { level = sustain; stage = Sustain; } break;
            case Sustain: level = sustain; break;
            case Release: level *= releaseCoef; if (level < 1e-5f) { level = 0.f; stage = Idle; } break;
            case Idle:    break;
        }
        return level;
    }
};

// A tempo-free chorus in the style of a Juno's: the mono signal goes through two delay lines
// that are modulated in opposite directions, so the output is stereo.
struct Chorus
{
    std::vector<float> buf = std::vector<float> (4096, 0.f);
    int w = 0;
    double phase = 0.0;
    void reset() { std::fill (buf.begin(), buf.end(), 0.f); w = 0; phase = 0.0; }
    void process (float in, int mode, double sr, float& outL, float& outR)
    {
        // modes: 1 = I (slow), 2 = II (a little deeper), 3 = I + II (fast and shallow)
        const double rate  = mode == 1 ? 0.5 : mode == 2 ? 0.8 : 9.0;
        const double depth = mode == 1 ? 0.0011 : mode == 2 ? 0.0017 : 0.00035;
        const double base  = mode == 3 ? 0.0025 : 0.0035;
        phase += rate / sr; if (phase >= 1.0) phase -= 1.0;
        const double tri = 4.0 * std::abs (phase - 0.5) - 1.0;
        buf[(size_t) w] = in;
        auto read = [&] (double delaySec)
        {
            double pos = (double) w - delaySec * sr;
            while (pos < 0.0) pos += (double) buf.size();
            const int i0 = (int) pos; const float fr = (float) (pos - i0);
            const int i1 = (i0 + 1) % (int) buf.size();
            return buf[(size_t) i0] * (1.f - fr) + buf[(size_t) i1] * fr;
        };
        const float wl = read (base + depth * tri), wr = read (base - depth * tri);
        w = (w + 1) % (int) buf.size();
        outL = in * 0.5f + wl * 0.6f;
        outR = in * 0.5f + wr * 0.6f;
    }
};
} // namespace dsp

class Synth
{
public:
    Synth() { setParams (defaultValues().data()); }

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        reset();
    }

    void reset()
    {
        for (auto& v : voices) v = Voice();
        for (int i = 0; i < kMaxVoices; ++i) { voices[(size_t) i].ph1 = voices[(size_t) i].ph2 = 0.11 * i; }
        for (int c = 0; c < kChannels; ++c) { chorus[c].reset(); lfoPhase[c] = 0.0; gainSm[c] = 0.f; chorusTail[c] = 0; }
        modWheel = 0.f; sustainPedal = false;
        for (int c = 0; c < kChannels; ++c) { bend[c] = 0.f; ccVol[c] = ccExpr[c] = 1.f; chanGain[c] = 1.f; }
        age = 0;
    }

    // the sound: every channel (layer) with the same values, or one channel's own
    void setParams (const float* v) { for (int c = 0; c < kChannels; ++c) setChannelParams (c, v); }
    void setChannelParams (int channel, const float* v) { std::memcpy (pc[std::min (kChannels - 1, std::max (0, channel))], v, sizeof pc[0]); }

    // channel: 0..3, the layer the note belongs to. Pitch bend and CC7 / CC11 are kept per channel, so a glide or fade on one
    // layer leaves the others alone. (Everything that doesn't say otherwise is channel 0.)
    void noteOn (int note, int velocity, int channel = 0)
    {
        if (velocity <= 0) { noteOff (note); return; }
        channel = std::min (kChannels - 1, std::max (0, channel));
        int idx = -1;
        // the same note on the same channel is struck again; the same note on another channel (another layer) is a voice of its own
        for (int i = 0; i < kMaxVoices; ++i) if (voices[(size_t) i].active && voices[(size_t) i].note == note && voices[(size_t) i].chan == channel) { idx = i; break; }
        if (idx < 0) for (int i = 0; i < kMaxVoices; ++i) if (! voices[(size_t) i].active) { idx = i; break; }
        if (idx < 0)
        {
            // steal: the quietest releasing voice, otherwise the oldest
            float best = 2.f;
            for (int i = 0; i < kMaxVoices; ++i)
                if (! voices[(size_t) i].gate && voices[(size_t) i].amp.level < best) { best = voices[(size_t) i].amp.level; idx = i; }
            if (idx < 0)
            {
                uint64_t oldest = ~0ull;
                for (int i = 0; i < kMaxVoices; ++i) if (voices[(size_t) i].age < oldest) { oldest = voices[(size_t) i].age; idx = i; }
            }
        }
        auto& v = voices[(size_t) idx];
        const bool wasActive = v.active;
        v.active = true; v.gate = true; v.sustained = false;
        v.note = note; v.vel = (float) std::min (127, velocity) / 127.f; v.age = ++age; v.chan = channel;
        v.lfoTime = 0.f;
        if (! wasActive)
        {
            for (float& z : v.z) z = 0.f;
            v.hp[0] = v.hp[1] = 0.f;
        }
        v.amp.gateOn(); v.flt.gateOn();
    }

    // channel -1: every channel's note; otherwise only that channel's (so one layer letting go leaves the other layers' notes sounding)
    void noteOff (int note, int channel = -1)
    {
        for (auto& v : voices)
            if (v.active && v.gate && v.note == note && (channel < 0 || v.chan == channel))
            {
                if (sustainPedal) v.sustained = true;
                else release (v);
            }
    }

    void pitchBend (int value14, int channel = 0) { bend[std::min (kChannels - 1, std::max (0, channel))] = std::min (1.f, std::max (-1.f, (float) (value14 - 8192) / 8192.f)); }

    void controller (int cc, int value, int channel = 0)
    {
        channel = std::min (kChannels - 1, std::max (0, channel));
        const float f = (float) std::min (127, std::max (0, value)) / 127.f;
        switch (cc)
        {
            case 1:  modWheel = f; break;
            case 7:  ccVol[channel] = f; break;
            case 11: ccExpr[channel] = f; break;
            case 64:
            {
                const bool down = value >= 64;
                if (sustainPedal && ! down) for (auto& v : voices) if (v.active && v.sustained) release (v);
                sustainPedal = down;
                break;
            }
            case 120: allSoundOff(); break;
            case 123: allNotesOff(); break;
            default: break;
        }
    }

    void allNotesOff() { for (auto& v : voices) if (v.active && v.gate) release (v); }
    void allSoundOff() { for (auto& v : voices) v = Voice(); }

    int activeVoices() const { int n = 0; for (const auto& v : voices) n += v.active ? 1 : 0; return n; }

    // renders (overwrites) n stereo samples. Each channel (layer) has its own sound: its voices, filter, chorus and volume;
    // the channels are mixed, and the mix goes through one soft clipper.
    void render (float* left, float* right, int n)
    {
        int done = 0;
        while (done < n)
        {
            const int len = std::min (kBlock, n - done);
            // volume (CC7) and expression (CC11) of each channel, eased towards their value over the block
            const float chanEase = 1.f - std::pow (1.f - 0.002f, (float) len);
            for (int c = 0; c < kChannels; ++c) chanGain[c] += (ccVol[c] * ccExpr[c] - chanGain[c]) * chanEase;
            float sumL[kBlock] = {}, sumR[kBlock] = {};
            for (int c = 0; c < kChannels; ++c)
            {
                const float* p = pc[c];
                const float target = p[Volume] * p[Volume] * kMaster;
                bool sounding = false;
                for (const auto& v : voices) if (v.active && v.chan == c) { sounding = true; break; }
                if (sounding) chorusTail[c] = kChorusTail; else chorusTail[c] = std::max (0, chorusTail[c] - len);
                if (! sounding && chorusTail[c] == 0)
                {
                    gainSm[c] += (target - gainSm[c]) * (1.f - std::pow (1.f - 0.002f, (float) len));   // keep the volume settled while idle
                    continue;
                }
                float mono[kBlock] = {};
                renderVoices (c, mono, len);
                const int mode = (p[Chorus1] > 0.5f ? 1 : 0) | (p[Chorus2] > 0.5f ? 2 : 0);
                for (int i = 0; i < len; ++i)
                {
                    gainSm[c] += (target - gainSm[c]) * 0.002f;
                    float l = mono[i], r = mono[i];
                    if (mode != 0) chorus[c].process (mono[i], mode, sr, l, r);
                    sumL[i] += l * gainSm[c];
                    sumR[i] += r * gainSm[c];
                }
            }
            for (int i = 0; i < len; ++i)
            {
                left[done + i]  = dsp::softClip (sumL[i]);
                right[done + i] = dsp::softClip (sumR[i]);
            }
            done += len;
        }
    }

private:
    static constexpr float kMaster = 3.5f;
    static constexpr int kChorusTail = 4608;   // samples a channel's chorus keeps ringing after its last voice ends (its delay line is 4096 long)

    struct Voice
    {
        bool active = false, gate = false, sustained = false;
        int chan = 0;
        int note = 60; float vel = 1.f; uint64_t age = 0;
        double ph1 = 0.0, ph2 = 0.0, phSub = 0.0;
        dsp::Env amp, flt;
        float lfoTime = 0.f;
        float z[4] = { 0.f, 0.f, 0.f, 0.f };
        float hp[2] = { 0.f, 0.f };
    };

    void release (Voice& v) { v.gate = false; v.sustained = false; v.amp.gateOff(); v.flt.gateOff(); }

    float noise() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng & 0xffffff) / (float) 0x7fffff - 1.f; }

    float timeCoef (float seconds) const { return std::pow (0.001f, 1.f / (float) (std::max (0.001f, seconds) * sr)); }

    // the voices of one channel (layer), with that channel's sound
    void renderVoices (int ch, float* mono, int len)
    {
        const float* p = pc[ch];
        lfoPhase[ch] += (double) p[LfoRate] * len / sr; if (lfoPhase[ch] >= 1.0) lfoPhase[ch] -= 1.0;
        const float lfo = (float) (4.0 * std::abs (lfoPhase[ch] - 0.5) - 1.0);
        const float aInc = 1.f / (float) (std::max (0.0005f, p[AmpA]) * sr), fInc = 1.f / (float) (std::max (0.0005f, p[FltA]) * sr);
        const float aD = timeCoef (p[AmpD]), aR = timeCoef (p[AmpR]), fD = timeCoef (p[FltD]), fR = timeCoef (p[FltR]);
        const int range = (int) std::lround (p[Range]);
        const float spreadRatio = std::pow (2.f, p[Spread] / 1200.f);
        const bool sawOn = p[Saw] > 0.5f, pulseOn = p[Pulse] > 0.5f, triOn = p[Tri] > 0.5f;
        const int pwmMode = (int) std::lround (p[PwmMode]);
        const bool useSpread = p[Spread] > 0.01f && (sawOn || pulseOn);
        const int oscCount = (sawOn ? 1 : 0) + (pulseOn ? 1 : 0) + (triOn ? 1 : 0);
        const float oscGain = 0.3f / std::sqrt ((float) std::max (1, oscCount)), subLvl = p[Sub] * 0.5f, noiseLvl = p[Noise] * 0.4f;
        const float velSens = p[Vel], res = p[Res];
        const float k = 3.9f * res;
        const float inGain = 1.f + 0.45f * k;
        const bool hpOn = p[Hpf] > 0.001f;

        for (auto& v : voices)
        {
            if (! v.active || v.chan != ch) continue;
            const float lfoFade = p[LfoDelay] < 0.01f ? 1.f : std::min (1.f, v.lfoTime / p[LfoDelay]);
            v.lfoTime += (float) (len / sr);
            const float lfoV = lfo * lfoFade;

            const double semis = (double) (v.note - 69) + (range - 1) * 12.0 + p[Tune] / 100.0 + (double) bend[v.chan] * p[Bend]
                               + (double) lfoV * (p[LfoPitch] + modWheel * 0.5f);
            const double freq = 440.0 * std::exp2 (semis / 12.0);
            const double dt = std::min (0.45, freq / sr);
            const double dt2 = std::min (0.45, dt * spreadRatio);

            double width = p[Pw];
            if (pwmMode == 1)      width += p[PwmDepth] * 0.45 * lfo;
            else if (pwmMode == 2) width += p[PwmDepth] * 0.45 * v.flt.level;
            width = std::min (0.96, std::max (0.04, width));

            float c = p[Cutoff] + p[EnvAmt] * v.flt.level + p[LfoFilt] * lfoV * 0.35f
                    + p[KeyFol] * (float) (v.note - 60) / 12.f * 0.1081f;
            c = std::min (1.f, std::max (0.f, c));
            const float fc = std::min (cutoffHz (c), (float) (0.45 * sr));
            const float g = std::tan ((float) kPi * fc / (float) sr), G = g / (1.f + g), a = 1.f - G;
            const float G2 = G * G, G3 = G2 * G, G4 = G2 * G2, denom = 1.f / (1.f + k * G4);
            float hG = 0.f, hA = 1.f;
            if (hpOn) { const float hg = std::tan ((float) kPi * std::min (hpfHz (p[Hpf]), (float) (0.45 * sr)) / (float) sr); hG = hg / (1.f + hg); hA = 1.f - hG; }

            const float velGain = (1.f - velSens) + velSens * v.vel;
            const float voiceGain = chanGain[v.chan];

            for (int i = 0; i < len; ++i)
            {
                const float ae = v.amp.tick (aInc, aD, p[AmpS], aR);
                v.flt.tick (fInc, fD, p[FltS], fR);
                if (v.amp.stage == dsp::Env::Idle) { v.active = false; break; }

                v.ph1 += dt;  if (v.ph1 >= 1.0)  v.ph1 -= 1.0;
                v.phSub += dt * 0.5; if (v.phSub >= 1.0) v.phSub -= 1.0;
                float s = 0.f;
                if (sawOn)   s += dsp::sawOsc (v.ph1, dt);
                if (pulseOn) s += dsp::pulseOsc (v.ph1, dt, width);
                if (useSpread)
                {
                    v.ph2 += dt2; if (v.ph2 >= 1.0) v.ph2 -= 1.0;
                    float s2 = 0.f;
                    if (sawOn)   s2 += dsp::sawOsc (v.ph2, dt2);
                    if (pulseOn) s2 += dsp::pulseOsc (v.ph2, dt2, width);
                    s = 0.5f * (s + s2);
                }
                if (triOn) s += dsp::triOsc (v.ph1);
                if (subLvl > 0.f) s += subLvl * dsp::pulseOsc (v.phSub, dt * 0.5, 0.5);
                if (noiseLvl > 0.f) s += noiseLvl * noise();
                s *= oscGain;

                if (hpOn)
                {
                    for (int h = 0; h < 2; ++h)
                    {
                        const float lp = hG * s + hA * v.hp[h];
                        v.hp[h] = 2.f * lp - v.hp[h];
                        s -= lp;
                    }
                }

                // 4-pole ladder low-pass (zero-delay feedback), resonance fed back around all four stages
                const float x = s * inGain;
                const float s1 = v.z[0] * a, s2 = v.z[1] * a, s3 = v.z[2] * a, s4 = v.z[3] * a;
                const float S = G3 * s1 + G2 * s2 + G * s3 + s4;
                float u = (x - k * S) * denom;
                u = dsp::softClip (u);
                const float y1 = G * u + s1;  v.z[0] = 2.f * y1 - v.z[0];
                const float y2 = G * y1 + s2; v.z[1] = 2.f * y2 - v.z[1];
                const float y3 = G * y2 + s3; v.z[2] = 2.f * y3 - v.z[2];
                const float y4 = G * y3 + s4; v.z[3] = 2.f * y4 - v.z[3];

                mono[i] += y4 * ae * velGain * voiceGain;
            }
        }
    }

    float pc[kChannels][NumParams];   // the sound of each channel
    Voice voices[kMaxVoices];
    dsp::Chorus chorus[kChannels];
    int chorusTail[kChannels] = {};
    double sr = 44100.0;
    double lfoPhase[kChannels] = {};
    float bend[kChannels] = {}, ccVol[kChannels] = { 1.f, 1.f, 1.f, 1.f }, ccExpr[kChannels] = { 1.f, 1.f, 1.f, 1.f }, chanGain[kChannels] = { 1.f, 1.f, 1.f, 1.f };
    float modWheel = 0.f, gainSm[kChannels] = {};
    bool sustainPedal = false;
    uint64_t age = 0;
    uint32_t rng = 0x12345678u;
};
} // namespace c8::syn
