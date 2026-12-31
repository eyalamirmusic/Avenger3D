#pragma once

#include "Film/Stages/LiveRoomStage.h"

// What the close views of the drum kit's hardware share: the drum lights, whiter
// than in the wide views, and a lamp of their own for what lies in the kit's
// shadow. The lamp is the singer's light, which no drum take needs otherwise.
namespace Avenger::CloseKit
{
inline void whitenLights(StagePose& pose,
                         const LiveRoomStage& room,
                         const Vec3& colour)
{
    pose.setLightColour(room.room.lights.drums, colour);
}

// Both points in the stage's space; strength 1 is 7 candela.
inline void addLamp(StagePose& pose,
                    const LiveRoomStage& room,
                    const Vec3& from,
                    const Vec3& target,
                    float strength,
                    const Vec3& colour)
{
    pose.place(room.singerLight, at(from, aimAt(from, target)));
    pose.scaleLight(room.singerLight, strength);
    pose.setLightColour(room.singerLight, colour);
    pose.switchOn(room.singerLight);
}
} // namespace Avenger::CloseKit
