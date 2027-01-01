#pragma once

#include "Film/Performance/GuitarNotes.h"
#include "Film/Takes/Guitarist/SeatedGuitar.h"

// How he sits in shot 094, and what his hands play there.
namespace Avenger::SeatedBodyFront
{
inline constexpr auto shot = SeatedGuitarShot {.yaw = 91.f,
                                               .rise = 20.3f,
                                               .faceUp = 35.4f,
                                               .eye = {0.284f, 0.252f, 0.222f},
                                               .heading = -116.f,
                                               .down = 17.f,
                                               .roll = 2.f,
                                               .fieldOfView = 46.f,
                                               .forward = -4.f,
                                               .lean = 20.f,
                                               .aside = 0.15f,
                                               .sunk = 0.04f};

inline const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot, sofaSeatInShorts());
    return player;
}

// The song's own notes: four sweeps up from the low strings to the high E. The
// index finger is at the thirteenth fret for the first one, then at the
// seventeenth, and at the eighteenth for the last two.
inline std::vector<Performance::FrettedNote> phrase()
{
    auto notes = Performance::songGuitarNotes(119.12, 123.6);

    // At 120.06 the recording seems to have a high B flat, but by then the
    // footage has both hands back at the low strings.
    std::erase_if(notes,
                  [](const Performance::HeardNote& note)
                  { return note.pitch == 82 && note.time < 120.1; });

    return Performance::solveFrets(
        notes,
        {.hints = {{119.12, 13.f}, {120.1, 19.f}, {120.4, 17.f}, {121.2, 18.f}},
         .frets = 24});
}

inline const Performance::GuitarTrace& trace()
{
    static const auto result =
        Performance::guitarTrace(phrase(),
                                 {.thumbAhead = -1.8f,
                                  .thumb = Performance::ThumbPlace::OverTheTop,
                                  .alongNeck = 0.15f,
                                  .towardsNeck = 0.2f,
                                  .grip = Performance::PickGrip::LevelHand,
                                  .early = 0.12,
                                  .elbow = {-0.28f, 0.f, -0.23f},
                                  .palmShift = {0.f, -0.014f, -0.003f},
                                  .palmSteadiness = 0.2f});
    return result;
}
} // namespace Avenger::SeatedBodyFront
