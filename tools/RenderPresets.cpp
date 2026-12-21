// Renders every REDLINE SYNTH factory sound offline: writes a short WAV for each one (so they can be
// auditioned without installing anything) and prints measurements of the audio.
// usage: RedlineSynthRender [output folder]   (default: dist/synth-previews)
#include "../Source/SynthPresets.h"
#include <cstdio>
#include <complex>
#include <fstream>
#include <string>
#include <filesystem>

using namespace c8::syn;
constexpr double kRate = 44100.0;
constexpr double kTargetPeak = 0.5;   // each sound's own test phrase peaks here, so the sounds sit at similar levels
constexpr double kBassBoost = 1.3 * 0.88 * 0.95;   // the bass sounds: 30 % louder than the others, less 12 %, less 5 % (Matt, 20 Dec): peak 0.543, about +9 %
constexpr double kVolumeMax = 1.4;    // the VOLUME parameter's range

struct Note { int note; double start, length; };

static void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r)
{
    std::ofstream f (path, std::ios::binary);
    const uint32_t frames = (uint32_t) l.size(), dataBytes = frames * 4, rate = (uint32_t) kRate;
    auto u32 = [&] (uint32_t v) { f.write ((const char*) &v, 4); };
    auto u16 = [&] (uint16_t v) { f.write ((const char*) &v, 2); };
    f.write ("RIFF", 4); u32 (36 + dataBytes); f.write ("WAVE", 4);
    f.write ("fmt ", 4); u32 (16); u16 (1); u16 (2); u32 (rate); u32 (rate * 4); u16 (4); u16 (16);
    f.write ("data", 4); u32 (dataBytes);
    for (size_t i = 0; i < l.size(); ++i)
    {
        const int16_t a = (int16_t) std::lround (std::max (-1.f, std::min (1.f, l[i])) * 32767.f);
        const int16_t b = (int16_t) std::lround (std::max (-1.f, std::min (1.f, r[i])) * 32767.f);
        f.write ((const char*) &a, 2); f.write ((const char*) &b, 2);
    }
}

static double centroidHz (const std::vector<float>& x, size_t from)
{
    const size_t n = 4096;
    if (from + n > x.size()) return 0.0;
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i) a[i] = x[from + i] * (0.5 - 0.5 * std::cos (2.0 * kPi * (double) i / (double) n));
    for (size_t i = 1, j = 0; i < n; ++i)   // bit reversal
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const auto w = std::polar (1.0, -2.0 * kPi / (double) len);
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> wn (1.0);
            for (size_t k = 0; k < len / 2; ++k, wn *= w)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * wn;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
            }
        }
    }
    double num = 0, den = 0;
    for (size_t k = 1; k < n / 2; ++k) { const double m = std::abs (a[k]); num += m * (double) k * kRate / (double) n; den += m; }
    return den > 0 ? num / den : 0.0;
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : "dist/synth-previews";
    std::filesystem::create_directories (dir);
    std::printf ("%-12s %-5s %-18s %6s %7s %9s %9s %9s %6s\n", "STYLE", "ROLE", "NAME", "PEAK", "RMS dB", "CENTROID", "ATTACK ms", "RELEASE s", "VOL->");
    int count = 0;
    for (const auto& p : presets())
    {
        std::vector<Note> phrase;
        if (p.role == Lead)       for (int i = 0; i < 6; ++i) phrase.push_back ({ std::array<int, 6> { 72, 76, 79, 81, 79, 76 }[(size_t) i], i * 0.5, 0.45 });
        else if (p.role == Chord)
        {
            for (int n : { 48, 52, 55, 59 }) phrase.push_back ({ n, 0.0, 2.0 });   // C maj7
            for (int n : { 45, 48, 52, 55 }) phrase.push_back ({ n, 2.0, 2.0 });   // A min7
        }
        else                      for (int i = 0; i < 4; ++i) phrase.push_back ({ std::array<int, 4> { 36, 36, 31, 33 }[(size_t) i], i * 0.5, 0.42 });
        double endT = 0; for (const auto& n : phrase) endT = std::max (endT, n.start + n.length);
        const size_t total = (size_t) ((endT + 3.0) * kRate);

        Synth s; s.prepare (kRate);
        const auto values = presetValues (p);
        s.setParams (values.data());
        std::vector<float> l (total), r (total);
        for (size_t pos = 0; pos < total; pos += 64)
        {
            for (const auto& n : phrase)
            {
                const size_t on = (size_t) (n.start * kRate), off = (size_t) ((n.start + n.length) * kRate);
                if (on >= pos && on < pos + 64) s.noteOn (n.note, 100);
                if (off >= pos && off < pos + 64) s.noteOff (n.note);
            }
            s.render (l.data() + pos, r.data() + pos, (int) std::min<size_t> (64, total - pos));
        }

        float peak = 0.f; double sum = 0;
        for (size_t i = 0; i < total; ++i) { peak = std::max ({ peak, std::abs (l[i]), std::abs (r[i]) }); sum += l[i] * l[i]; }
        // loudness envelope: RMS over 20 ms windows every 10 ms
        const size_t win = (size_t) (0.02 * kRate), hop = (size_t) (0.01 * kRate);
        auto envAt = [&] (size_t i) { double e = 0; size_t c = 0; for (size_t k = i; k < std::min (i + win, total); ++k, ++c) e += l[k] * l[k]; return c ? (float) std::sqrt (e / (double) c) : 0.f; };
        float maxEnv = 0.f; for (size_t i = 0; i + win < total; i += hop) maxEnv = std::max (maxEnv, envAt (i));
        // attack: time for the first note to reach 90 % of its own loudest moment (measured over the first 95 % of its length)
        const size_t firstEnd = (size_t) (phrase[0].length * 0.95 * kRate);
        float firstMax = 0.f; for (size_t i = 0; i < firstEnd; i += hop) firstMax = std::max (firstMax, envAt (i));
        double attackMs = 0; for (size_t i = 0; i < firstEnd; i += hop) if (envAt (i) >= 0.9f * firstMax) { attackMs = (double) i / kRate * 1000.0; break; }
        // release: time after the last note ends until the sound is 60 dB below its loudest moment
        double release = 0; for (size_t i = (size_t) (endT * kRate); i + win < total; i += hop) if (envAt (i) < maxEnv * 0.001f) { release = (double) i / kRate - endT; break; }
        const double cent = centroidHz (l, (size_t) (0.25 * kRate));
        const double volNow = (double) values[(size_t) Volume];
        const double target = kTargetPeak * (p.role == Bass ? kBassBoost : 1.0);
        const double volSuggest = std::max (0.05, std::min (kVolumeMax, volNow * std::sqrt (target / std::max (1e-3, (double) peak))));
        std::printf ("%-12s %-5s %-18s %6.3f %7.1f %8.0fHz %9.0f %9.2f %6.2f\n", styleInfo (p.style).name, roleName (p.role), p.name, (double) peak,
                     10.0 * std::log10 (sum / (double) total + 1e-12), cent, attackMs, release, volSuggest);

        std::string file = dir + "/" + std::to_string (++count) + " " + styleInfo (p.style).name + " - " + roleName (p.role) + " - " + p.name + ".wav";
        writeWav (file, l, r);
    }
    std::printf ("wrote %d previews to %s\n", count, dir.c_str());
    return 0;
}
