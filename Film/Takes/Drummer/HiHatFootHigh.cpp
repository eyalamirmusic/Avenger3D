#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"
#include "Film/Takes/Drummer/CloseKitLight.h"

// Shots 022 and 023: down past the hi-hat's outer edge to its pedal. Only the
// square in the middle of the frame is ever seen.
namespace Avenger
{
namespace
{
// Solved from the hi-hat's outline, its stand's foot and the double pedal's left
// footboard.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.783f, 1.236f, 0.237f}),
            .target = fromDrumKit({0.413f, 0.418f, 0.676f}),
            .roll = 1.7f,
            .fieldOfView = 35.5f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {0.95f, 0.97f, 1.f});

    // For the hi-hat not to be nearly white. Below 0 the glow takes light away.
    pose.scaleLight(room.room.lights.drums, 0.5f);
    pose.setGlow(room.drumKit.brass, {-0.08f, -0.1f, -0.12f});

    // Below the cymbals, onto the pedal and the floor.
    CloseKit::addLamp(pose,
                      room,
                      fromDrumKit({1.05f, 0.75f, 0.1f}),
                      fromDrumKit({0.42f, 0.f, 0.55f}),
                      0.95f,
                      {0.93f, 0.96f, 1.f});

    // To the right of the picture: only his left foot on the hi-hat's pedal and the
    // shin show. The hi-hat opens a little and snaps shut at 29.24 and 30.36.
    CloseKit::drum(pose,
                   filmTime,
                   {},
                   {},
                   {},
                   {.forward = 0.12f, .leftToesOut = 24.f, .leftKneeOut = 0.7f});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 1.9f;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.45f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/hihat-foot-high", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
