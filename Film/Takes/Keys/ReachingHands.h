#pragma once

#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// What the close shots of the keyboard player's hands share. The performance
// plays with round fingers at the front of the black keys; his are long and
// nearly straight, and reach in between the black keys almost to the panel.
namespace Avenger
{
inline Performance::HandPart chordsAt(float middleKey, std::vector<double> times)
{
    return {.keys = {middleKey - 2.f, middleKey + 2.f},
            .part = Performance::KeysPart::HeldChords,
            .strikes = std::move(times)};
}

// Where playKeys() is told that the keyboard is: `inwards` metres nearer to the
// panel, and a little up, for the fingers that are between two black keys.
inline TRS reachingKeyboard(const KeyboardShot& shot, float inwards)
{
    auto place = shot.keyboard();
    place.translation.y += shot.keyTopHeight - controlRoomStage().keyboard.keyTopHeight;
    place.translation = place.translation + place.rotation * Vec3 {0.f, 0.005f, inwards};
    return place;
}

// Less bent at the outer joints and more at the knuckles, so that the tips stay
// as high as they were and come about a centimetre farther.
inline void straightenFingers(Characters::FigurePose& player)
{
    for (auto side: {Characters::Side::Left, Characters::Side::Right})
        for (auto& finger: player.hand(side).fingers)
        {
            finger.curl[0] += 8.f;
            finger.curl[1] *= 0.55f;
            finger.curl[2] *= 0.55f;
        }
}

inline void playReaching(StagePose& pose,
                         const KeyboardShot& shot,
                         const Characters::FigurePose& base,
                         double filmTime,
                         const Performance::KeysPlaying& how,
                         float inwards)
{
    const auto& stage = controlRoomStage();
    const auto& figure = stage.performers.keys;
    auto player = Performance::playKeys(
        figure, stage.keyboard, reachingKeyboard(shot, inwards), base, filmTime, how, pose);
    straightenFingers(player);
    applyFigurePose(pose, figure, player);
}
} // namespace Avenger
