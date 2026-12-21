#pragma once
// MP3 encoding with the bundled LAME library (third_party/lame, LGPL). JUCE-free.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
#include "lame.h"

namespace c8
{
// Encodes stereo float audio (-1..1) as a constant-bitrate joint-stereo MP3 in memory. Returns an empty vector on failure.
inline std::vector<uint8_t> encodeMp3 (const float* left, const float* right, size_t numSamples, int sampleRate, int kbps = 320)
{
    std::vector<uint8_t> mp3;
    if (numSamples == 0) return mp3;
    lame_t lame = lame_init();
    if (lame == nullptr) return mp3;
    lame_set_in_samplerate (lame, sampleRate);
    lame_set_out_samplerate (lame, sampleRate);
    lame_set_num_channels (lame, 2);
    lame_set_mode (lame, JOINT_STEREO);
    lame_set_VBR (lame, vbr_off);
    lame_set_brate (lame, kbps);
    lame_set_quality (lame, 2);   // near-best; 0 is only slightly better and much slower
    lame_set_bWriteVbrTag (lame, 1);   // the "Info" frame at the start, which players use for the exact length
    if (lame_init_params (lame) < 0) { lame_close (lame); return mp3; }

    constexpr size_t kChunk = 16384;
    std::vector<float> l (kChunk), r (kChunk);
    std::vector<unsigned char> buf ((size_t) (1.25 * kChunk) + 7200);
    mp3.reserve (numSamples / 4 + 65536);
    bool ok = true;
    for (size_t pos = 0; pos < numSamples && ok; pos += kChunk)
    {
        const size_t n = std::min (kChunk, numSamples - pos);
        for (size_t i = 0; i < n; ++i)
        {
            l[i] = std::max (-1.f, std::min (1.f, left[pos + i]));
            r[i] = std::max (-1.f, std::min (1.f, right[pos + i]));
        }
        const int got = lame_encode_buffer_ieee_float (lame, l.data(), r.data(), (int) n, buf.data(), (int) buf.size());
        if (got < 0) ok = false; else mp3.insert (mp3.end(), buf.begin(), buf.begin() + got);
    }
    if (ok)
    {
        const int got = lame_encode_flush (lame, buf.data(), (int) buf.size());
        if (got < 0) ok = false; else mp3.insert (mp3.end(), buf.begin(), buf.begin() + got);
    }
    if (ok)
    {
        std::vector<unsigned char> tag (8192);
        const size_t tagSize = lame_get_lametag_frame (lame, tag.data(), tag.size());
        if (tagSize > 0 && tagSize <= tag.size() && tagSize <= mp3.size()) std::memcpy (mp3.data(), tag.data(), tagSize);
    }
    lame_close (lame);
    if (! ok) mp3.clear();
    return mp3;
}
} // namespace c8
