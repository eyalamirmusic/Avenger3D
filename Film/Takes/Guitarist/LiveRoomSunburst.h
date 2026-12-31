#pragma once

#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Guitarist/SeatedGuitar.h"

// The guitarist with the sunburst guitar in the live room, for cameras that were
// measured against the guitar (SeatedGuitarShot).
namespace Avenger
{
// On his feet behind a guitar whose origin is at `origin`. The floor may be
// higher than the room's where the picture ends above his knees.
inline SeatedGuitarist standWithGuitar(const SeatedGuitarShot& shot,
                                       const Vec3& origin,
                                       float floorHeight = 0.f)
{
    const auto& room = liveRoomStage();
    auto place = at(origin, shot.guitarTurn());
    auto base = Performance::guitaristAt(
        room.performers.guitarist,
        room.held.guitar,
        place,
        {.posture = Performance::GuitarPosture::Standing,
         .forward = shot.forward,
         .lean = shot.lean,
         .floorHeight = floorHeight});
    base.place.translation += base.place.rotation * Vec3 {-shot.aside, -shot.sunk, shot.ahead};
    return {.guitar = place, .base = base};
}

// Seated instead, with the guitar on his right thigh.
inline SeatedGuitarist sitWithSunburst(const SeatedGuitarShot& shot, const Vec3& origin)
{
    const auto& room = liveRoomStage();
    auto place = at(origin, shot.guitarTurn());
    auto base = Performance::guitaristAt(room.performers.guitarist,
                                         room.held.guitar,
                                         place,
                                         {.posture = Performance::GuitarPosture::Seated,
                                          .forward = shot.forward,
                                          .lean = shot.lean});
    base.place.translation +=
        base.place.rotation * Vec3 {-shot.aside, -shot.sunk, shot.ahead};
    return {.guitar = place, .base = base};
}

// The room dressed for the guitar, and him playing with the strap on.
inline void playSunburst(double filmTime,
                         StagePose& pose,
                         const SeatedGuitarist& held,
                         Performance::GuitarPlaying how,
                         float towardsNeck = 0.f)
{
    const auto& room = liveRoomStage();
    const auto& guitar = room.held.guitar;
    const auto& player = room.performers.guitarist;
    useLiveRoom(pose, room, LiveRoomUse::Guitar);
    pose.show(room.held.guitarHold);
    pose.place(room.held.guitarHold, held.guitar);

    // Its third point is on the shoulder, its fifth in the middle of the back.
    auto path = strapPathFor(player, guitar);
    pose.show(room.held.strap);
    turnStrapToShoulder(pose,
                        room.held.strap,
                        guitar.hornButton,
                        {.shoulder = path[2], .middleOfBack = path[4]},
                        player,
                        held,
                        true);

    pose.show(room.held.pick);
    how.pick = room.held.pick;
    auto playing = Performance::playGuitar(player,
                                           pickedTowardsNeck(guitar, towardsNeck),
                                           held.guitar,
                                           held.base,
                                           filmTime,
                                           how,
                                           pose);
    Characters::dress(
        playing, Characters::CastMember::Guitarist, "emblem-shorts", "headphones");
    pose.show(player.root);
    applyFigurePose(pose, player, playing);
}

// The singer's soft light as a key on the guitar, this far from its origin.
inline void lightSunburst(StagePose& pose,
                          const SeatedGuitarist& held,
                          const Vec3& from,
                          float strength)
{
    const auto& light = liveRoomStage().singerLight;
    auto target = held.guitar.translation + Vec3 {0.f, 0.15f, 0.f};
    auto place = held.guitar.translation + from;
    pose.place(light, at(place, aimAt(place, target)));
    pose.scaleLight(light, strength);
    pose.switchOn(light);
}

// Cold and hard, with the camera's noise.
inline Look sunburstLook(float exposure, float surroundings = 1.6f)
{
    auto look = liveRoomLook(LiveRoomUse::Guitar);
    look.exposure = exposure;
    look.environmentIntensity *= surroundings;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.75f;
    look.grade.tint = {0.95f, 1.f, 1.05f};
    look.vignette = 0.15f;
    look.grain = 0.02f;
    return look;
}
} // namespace Avenger
