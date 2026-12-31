#pragma once

#include <algorithm>

namespace Avenger
{
// A picture that starts from nothing is drawn this many times over before it is
// kept, more than the 32 frames the traced light's average holds.
inline constexpr auto settlingFrames = 48;

// The same for live playback, which has less time: what noise is left goes in
// the first frames on screen.
inline constexpr auto liveSettlingFrames = 16;

// The time to draw when framesLeft more follow: always the moment itself, or
// when moving, the 60 frames a second that lead up to it.
inline double settlingMoment(double moment, int framesLeft, bool moving)
{
    return std::max(0.0, moment - (moving ? framesLeft / 60.0 : 0.0));
}
} // namespace Avenger
