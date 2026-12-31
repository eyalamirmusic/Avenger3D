#pragma once

#include "Film/Core/Take.h"
#include "Film/Stages/ControlRoomStage.h"

// A camera that was measured against the red keyboard's keys.
//
// The band moved the keyboard a little from setup to setup, so each has the
// stage's place nearest to it and how far it stood from there. The camera's
// points are in the instrument's own space and go along with it: +X to the
// treble, +Y up from the white keys' tops, +Z to the player. White key n,
// counted from the low E as 0, is at x = 0.0235 * (n - 21).
namespace Avenger
{
struct KeyboardShot
{
    KeyboardPlace place = KeyboardPlace::Sofa;
    float keyTopHeight = seatedKeyHeight;

    // From the stage's place: metres in the stage's space, and degrees about Y.
    Vec3 moved;
    float turned = 0.f;

    Vec3 eye;
    Vec3 target;
    float roll = 0.f;
    float fieldOfView = 40.f;

    TRS keyboard() const
    {
        const auto& stage = controlRoomStage();
        auto placement = stage.places.keyboard[static_cast<std::size_t>(place)];
        placement.translation = placement.translation + moved;
        placement.rotation = turnY(turned) * placement.rotation;
        return placement;
    }

    // On the floor, where the player's seat goes, facing the keys: how far from
    // the keyboard's middle, and how far towards its bass end.
    TRS seat(float distance, float turn = 0.f, float towardsBass = 0.f) const
    {
        auto placement = keyboard();
        auto position = placement.translation
                        + placement.rotation * Vec3 {towardsBass, 0.f, -distance};
        return at(position, placement.rotation * turnY(turn));
    }

    Vec3 inStage(const Vec3& onInstrument) const
    {
        auto placement = keyboard();
        auto turnedPoint = Vec3 {-onInstrument.x, onInstrument.y, -onInstrument.z};
        return placement.translation + placement.rotation * turnedPoint
               + Vec3 {0.f, keyTopHeight, 0.f};
    }

    CameraPose camera() const
    {
        return {.eye = inStage(eye),
                .target = inStage(target),
                .roll = roll,
                .fieldOfView = fieldOfView};
    }

    void placeInstrument(StagePose& pose) const
    {
        const auto& stage = controlRoomStage();
        placeKeyboard(pose, stage, place, keyTopHeight);
        pose.place(stage.keyboard.root, keyboard());
    }
};

// Harder than the room's own look, with the camera's noise: the keys' blacks
// are deep and their whites nearly clipped in all of these.
inline Look keyboardShotLook(ControlRoomLights lights)
{
    auto look = controlRoomLook(lights);
    look.exposure *= 0.95f;
    look.grade.contrast *= 1.12f;
    look.grade.saturation *= 0.88f;
    look.vignette = 0.12f;
    look.grain = 0.02f;
    return look;
}
} // namespace Avenger
