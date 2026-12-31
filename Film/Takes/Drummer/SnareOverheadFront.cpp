#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"

// Shots 044 and 046: nearly straight down on the snare, the drummer at the top of
// the picture, the floor tom cut by the left edge and the hi-hat at lower right.
namespace Avenger
{
namespace
{
// Solved from the outlines of the snare, the floor tom and the hi-hat, and as near
// as the length of the sticks in the picture asks for.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.132f, 1.5f, 0.586f}),
            .target = fromDrumKit({0.087f, 0.65f, 0.482f}),
            .roll = 1.f,
            .fieldOfView = 35.3f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = liveRoomStage();
    useLiveRoom(pose, stage, LiveRoomUse::Drums);

    // The lamp more to the hi-hat's side, for the hot spot on the hi-hat.
    pose.shift(stage.room.lights.drums,
               fromDrumKit({0.8f, 0.f, -0.4f}) - fromDrumKit({}));

    // At the top of the picture, facing down it: only thighs, either side of the
    // snare, and hands show. Fast alternating strokes on the snare.
    CloseKit::drum(pose,
                   filmTime,
                   {},
                   {},
                   {.right = {.toLeft = -0.05f,
                              .away = 0.08f,
                              .turn = 8.f,
                              .steeper = 14.f},
                    .left = {.toLeft = -0.09f,
                             .away = 0.04f,
                             .turn = -24.f,
                             .steeper = 14.f}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 1.16f;
    look.environmentIntensity *= 1.5f;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.68f;
    look.grade.lift = {0.02f, 0.02f, 0.02f};
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/snare-overhead-front", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
