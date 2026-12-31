#pragma once

#include "Film/Takes/Guitarist/SeatedGuitar.h"

// The guitarist on his feet with the red-brown guitar in the control room, for
// cameras that were measured against the guitar (SeatedGuitarShot).
namespace Avenger
{
// Behind a guitar whose origin is at `origin`. Where the picture ends above his
// feet, the floor under them may be higher or lower than the room's.
inline SeatedGuitarist standWithRedBrown(const SeatedGuitarShot& shot,
                                         const Vec3& origin,
                                         float floorHeight = 0.f)
{
    const auto& stage = controlRoomStage();
    auto place = at(origin, shot.guitarTurn());
    auto base = Performance::guitaristAt(
        stage.performers.guitarist,
        stage.redBrownGuitar,
        place,
        {.posture = Performance::GuitarPosture::Standing,
         .forward = shot.forward,
         .lean = shot.lean,
         .floorHeight = floorHeight});
    base.place.translation += base.place.rotation * Vec3 {-shot.aside, -shot.sunk, shot.ahead};
    return {.guitar = place, .base = base};
}

// Him playing with the strap on, in the emptied room under these lights.
inline void playStanding(double filmTime,
                         StagePose& pose,
                         const SeatedGuitarist& held,
                         Performance::GuitarPlaying how,
                         ControlRoomLights lights = ControlRoomLights::General,
                         float towardsNeck = 0.f)
{
    const auto& stage = controlRoomStage();
    const auto& guitar = stage.redBrownGuitar;
    const auto& player = stage.performers.guitarist;
    useLights(pose, stage, lights);
    pose.hide(stage.keyboard.root);
    pose.show(guitar.root);
    pose.place(guitar.root, held.guitar);
    wearStrap(pose, stage, HeldInstrument::RedBrownGuitar, false);
    turnStrapToShoulder(pose,
                        stage.performers.standingStraps.redBrown,
                        guitar.hornButton,
                        strapLineOn(player, HeldInstrument::RedBrownGuitar, false),
                        player,
                        held);
    pose.show(stage.pick);
    how.pick = stage.pick;

    auto playing = Performance::playGuitar(player,
                                           pickedTowardsNeck(guitar, towardsNeck),
                                           held.guitar,
                                           held.base,
                                           filmTime,
                                           how,
                                           pose);
    Characters::dress(playing, Characters::CastMember::Guitarist, "emblem-shorts", "none");
    pose.show(player.root);
    applyFigurePose(pose, player, playing);
}
} // namespace Avenger
