#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

// Movement between the moments of a trace: things seen in the footage, each with
// a film time. Nothing here knows of an instrument.
namespace Avenger::Performance
{
// The frames on both sides of a time, and how far it is from one to the other.
struct Between
{
    std::size_t from = 0;
    std::size_t to = 0;
    float share = 0.f;
};

// `frames` are in order of their `time` and there is at least one. Outside them
// the first or the last one holds.
template <typename Frame>
Between framesAround(const std::vector<Frame>& frames, double time)
{
    auto after = std::ranges::upper_bound(frames, time, {}, &Frame::time);
    auto to = static_cast<std::size_t>(std::distance(frames.begin(), after));

    if (to == 0)
        return {};

    if (to == frames.size())
        return {to - 1, to - 1, 0.f};

    auto length = frames[to].time - frames[to - 1].time;
    return {to - 1, to, static_cast<float>((time - frames[to - 1].time) / length)};
}

// What `valueOf` gives for the frames, joined to a smooth curve: exactly theirs
// at their times, never beyond the two beside it, and at rest where they turn
// round and where two are the same.
template <typename Frame, typename ValueOf>
float valueBetween(const std::vector<Frame>& frames, double time, const ValueOf& valueOf)
{
    auto [from, to, share] = framesAround(frames, time);

    if (from == to)
        return valueOf(frames[from]);

    auto slopeAfter = [&](std::size_t i)
    {
        return (valueOf(frames[i + 1]) - valueOf(frames[i]))
               / static_cast<float>(frames[i + 1].time - frames[i].time);
    };

    // The harmonic mean of the slopes on both sides keeps it from overshooting.
    auto slopeAt = [&](std::size_t i)
    {
        if (i == 0 || i + 1 == frames.size())
            return 0.f;

        auto before = slopeAfter(i - 1);
        auto after = slopeAfter(i);
        return before * after > 0.f ? 2.f * before * after / (before + after) : 0.f;
    };

    auto length = static_cast<float>(frames[to].time - frames[from].time);
    auto s = share;
    auto rise = s * s * (3.f - 2.f * s);
    return std::lerp(valueOf(frames[from]), valueOf(frames[to]), rise)
           + length * s * (1.f - s) * ((1.f - s) * slopeAt(from) - s * slopeAt(to));
}
} // namespace Avenger::Performance
