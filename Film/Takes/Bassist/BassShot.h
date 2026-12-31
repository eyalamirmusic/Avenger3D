#pragma once

#include "Film/Core/Take.h"
#include "Film/Stages/ControlRoomStage.h"

// A camera that was measured against the bass: its frets, strings and pickups in
// the footage give the instrument's tilt and the camera's place around it, and
// the room behind gives where both are.
//
// All positions are in the stage's space, relative to `spot`: the place on the
// floor where the player sits. The player's body goes behind the bass, whose
// origin touches him (see Props/Bass.h).
namespace Avenger
{
// Where the bassist sits in front of the sofa, his left side to the piano.
inline Vec3 bassSpotAtSofa()
{
    return controlRoomStage().places.benchAtSofaFront.translation;
}

// Where he sits with his back to the shelf corner and the birch door.
inline Vec3 bassSpotAtShelf()
{
    return controlRoomStage().places.stoolAtShelf.translation;
}

struct BassShot
{
    // The bass's origin; its facing about Y (0 is +Z), how far it leans (below 0
    // its front looks up) and how far the neck rises, in degrees.
    Vec3 bass;
    float yaw = 0.f;
    float lean = 0.f;
    float rise = 0.f;

    Vec3 eye;
    Vec3 target;
    float roll = 0.f;
    float fieldOfView = 40.f;

    TRS bassPlacement(const Vec3& spot) const
    {
        return at(spot + bass, turnY(yaw) * turnX(lean) * turnZ(rise));
    }

    CameraPose camera(const Vec3& spot) const
    {
        return {.eye = spot + eye,
                .target = spot + target,
                .roll = roll,
                .fieldOfView = fieldOfView};
    }

    // Shows the bass and clears away the keyboard, which stands on the same
    // floor in other sessions, and the doll.
    void placeInstrument(StagePose& pose, const Vec3& spot) const
    {
        const auto& stage = controlRoomStage();
        pose.show(stage.bass.root);
        pose.place(stage.bass.root, bassPlacement(spot));
        pose.hide(stage.keyboard.root);
        placeDoll(pose, stage, DollPlace::Counter);
    }
};

// Harder and less colourful than the room's own look, with the camera's noise.
// `exposure` and `saturation` are times that look's.
inline Look bassShotLook(ControlRoomLights lights, float exposure = 1.f, float saturation = 0.85f)
{
    auto look = controlRoomLook(lights);
    look.exposure *= exposure;
    look.grade.contrast *= 1.1f;
    look.grade.saturation *= saturation;
    look.vignette = 0.1f;
    look.grain = 0.02f;
    return look;
}
} // namespace Avenger
