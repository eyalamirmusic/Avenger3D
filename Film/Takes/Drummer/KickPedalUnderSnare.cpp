#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"
#include "Film/Takes/Drummer/CloseKitLight.h"

// Shots 099 and 100: down under the snare from the drummer's left, its stand in
// front of the main pedal.
namespace Avenger
{
namespace
{
// Solved from the snare's lower hoop, the stand's joints, the beater and the bass
// drum's edge.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.361f, 0.569f, 0.802f}),
            .target = fromDrumKit({-0.111f, 0.169f, 0.474f}),
            .roll = -3.7f,
            .fieldOfView = 34.2f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {0.95f, 0.96f, 1.f});

    // The bright patch of carpet behind the stand, from beside the stool.
    CloseKit::addLamp(pose,
                      room,
                      fromDrumKit({0.65f, 1.3f, -0.1f}),
                      fromDrumKit({-0.15f, 0.f, 0.32f}),
                      4.f,
                      {0.93f, 0.95f, 1.f});

    // Facing the kit, which is image left: only his right foot on the main pedal
    // and the shin, up behind the snare to the left of the stand's column. It
    // strikes the kicks of the track.
    CloseKit::drum(pose, filmTime);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 2.4f;
    look.environmentIntensity *= 4.f; // chrome in the dark
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.9f;
    look.grade.lift = {0.025f, 0.025f, 0.025f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/kick-pedal-under-snare", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
