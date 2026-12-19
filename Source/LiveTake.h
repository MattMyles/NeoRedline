#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <memory>

namespace c8
{
// One take per instance. The message thread arms and reads a finished take;
// the audio thread owns the capture buffer until it publishes a terminal state.
class LiveTake
{
public:
    enum State { Idle, Armed, Recording, Ready, Empty, Full };
    static constexpr int tpq = 960;
    static constexpr int capacity = 65536;

    struct Event { double tick; uint8_t bytes[3]; };

    State state() const { return status.load(); }
    bool arm()
    {
        auto before = state();
        return before != Armed && before != Recording && status.compare_exchange_strong (before, Armed);
    }
    void cancelArm() { auto armed = Armed; status.compare_exchange_strong (armed, Idle); }

    // Host PPQ is authoritative. Don't join unrelated sections after a cycle or seek.
    bool beginBlock (bool playing, double ppq, double barStart, double barLength, double ppqPerSample, int samples)
    {
        const bool wasPlaying = hostWasPlaying;
        const bool validTime = std::isfinite (ppq) && ppq >= 0.0 && ppqPerSample > 0.0 && std::isfinite (ppqPerSample);
        hostWasPlaying = playing && validTime;
        if (state() == Recording)
        {
            if (! playing || ! validTime || std::abs (ppq - expected) > std::max (0.05, ppqPerSample * 32.0))
            {
                finish();
                return false;
            }
        }
        else if (playing && ! wasPlaying && validTime)
        {
            auto armed = Armed;
            if (! status.compare_exchange_strong (armed, Recording)) return false;
            size = 0;
            hasNotes = false;
            origin = std::isfinite (barStart) && barStart <= ppq && ppq - barStart < barLength
                     ? barStart : ppq;
            beatsPerBar = std::max (0.25, barLength);
        }
        else return false;

        blockTick = (ppq - origin) * tpq;
        ticksPerSample = ppqPerSample * tpq;
        expected = ppq + ppqPerSample * samples;
        endTick = (expected - origin) * tpq;
        return true;
    }

    void add (int sample, const uint8_t* bytes)
    {
        if (size == capacity) return;
        events[(size_t) size++] = { std::max (0.0, blockTick + sample * ticksPerSample), { bytes[0], bytes[1], bytes[2] } };
        if ((bytes[0] & 0xf0) == 0x90 && bytes[2] != 0) hasNotes = true;
    }

    void endBlock() { if (size == capacity) status.store (hasNotes ? Full : Empty); }
    const Event* begin() const { return events.get(); }
    const Event* end() const { return events.get() + size; }
    double lengthTicks() const { return endTick; }
    int lengthBars() const { return std::max (1, (int) std::ceil (endTick / (tpq * beatsPerBar) - 1e-6)); }

private:
    void finish() { status.store (hasNotes ? Ready : Empty); }

    std::atomic<State> status { Idle };
    std::unique_ptr<Event[]> events { new Event[capacity] {} };
    int size = 0;
    bool hostWasPlaying = false, hasNotes = false;
    double origin = 0.0, expected = 0.0, blockTick = 0.0, ticksPerSample = 0.0, endTick = 0.0, beatsPerBar = 4.0;
};
} // namespace c8
