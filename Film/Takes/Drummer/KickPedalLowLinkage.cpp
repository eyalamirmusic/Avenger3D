#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"
#include "Film/Takes/Drummer/CloseKitLight.h"

// Shots 004, 005 and 008: at floor level among the hi-hat stand's legs, through the
// double pedal's linkage to the main pedal and the drummer's right foot.
namespace Avenger
{
namespace
{
// Solved from the beater, the drive shaft, the chain and the bass drum's edge.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.704f, 0.193f, 0.985f}),
            .target = fromDrumKit({0.093f, 0.176f, 0.644f}),
            .roll = 2.2f,
            .fieldOfView = 21.7f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {1.f, 0.98f, 0.92f});

    // From the upper right, behind the camera.
    CloseKit::addLamp(pose,
                      room,
                      fromDrumKit({1.15f, 0.75f, 0.35f}),
                      fromDrumKit({0.f, 0.2f, 0.7f}),
                      0.6f,
                      {1.f, 0.98f, 0.92f});

    // Facing the kit, which is image left: only his right foot on the main pedal
    // and the shin, up out of the picture in its middle. It strikes the kicks of
    // the track.
    CloseKit::drum(pose, filmTime);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 4.3f;
    look.environmentIntensity *= 4.f; // chrome in the dark
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.8f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/kick-pedal-low-linkage", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
