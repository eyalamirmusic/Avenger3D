#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 010 to 019: from the drummer's front left at the height of his head,
// outside the hi-hat, under the front crash.
namespace Avenger
{
namespace
{
// Solved from the outlines of the four drum heads, four cymbals and the hi-hat.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.858f, 1.228f, 1.363f}),
            .target = fromDrumKit({0.107f, 1.032f, 0.733f}),
            .roll = -0.3f,
            .fieldOfView = 38.6f};
}

void blocking(double filmTime, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);

    // Upright, looking across the toms at the far cymbals.
    WideKit::drum(pose,
                  filmTime,
                  {.lean = -10.f},
                  {.looks = {{.from = 16.f,
                              .to = 29.f,
                              .point = fromDrumKit({-0.75f, 1.2f, 1.2f})}}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 1.12f;
    look.grade.contrast = 1.06f;
    look.grade.saturation = 0.75f;
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    look.vignette = 0.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/kit-head-height-front-left", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
