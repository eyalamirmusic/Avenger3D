#pragma once

#include "Film/Performance/GuitarNotes.h"
#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Guitarist/SeatedGuitar.h"

// How he sits in shot 002, and what his hands play there.
namespace Avenger::SeatedFrontHigh
{
// A little lower and further back along the guitar than it would put him: only
// so does his forearm come to the neck from below, as it does in the footage.
inline constexpr auto shot = SeatedGuitarShot {.yaw = -88.f,
                                               .rise = 15.3f,
                                               .faceUp = 20.f,
                                               .eye = {-0.645f, 0.64f, 0.052f},
                                               .heading = 90.f,
                                               .down = 28.f,
                                               .fieldOfView = 40.f,
                                               .forward = 11.f,
                                               .lean = 19.f,
                                               .aside = 0.04f,
                                               .sunk = 0.055f};

inline const SeatedGuitarist& seated()
{
    // His back to the wall of nothing but foam.
    static const auto player = []
    {
        const auto& room = liveRoomStage();
        return sitWithGuitar(room.performers.guitarist,
                             room.held.guitar,
                             shot,
                             {6.45f, 0.465f, -3.9f});
    }();
    return player;
}

// The song's own notes. The footage has the index finger at the sixth fret, the
// ring finger at the ninth on the D string, and the thumb upright behind the
// seventh; for the high A at 7.28 and 8.97 the index finger reaches back to the
// fifth.
inline const Performance::GuitarTrace& riff()
{
    static const auto trace = Performance::guitarTrace(
        Performance::solveFrets(Performance::songGuitarNotes(5.8, 11.9),
                                {.hints = {{5.8, 6.f}}}),
        {.thumb = Performance::ThumbPlace::OverTheTop,
         .alongNeck = 0.5f,
         .elbow = {-0.28f, 0.f, -0.23f},
         .palmShift = {0.006f, 0.f, -0.006f},
         .palmSteadiness = 0.35f});
    return trace;
}
} // namespace Avenger::SeatedFrontHigh
