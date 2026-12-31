#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 106 and 107: just above the toms from the drummer's front left, the floor
// tom under the edge of the front crash.
namespace Avenger
{
namespace
{
// Solved from the outlines of the floor tom, both rack toms, the crash and the
// splash.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({1.038f, 1.475f, 1.332f}),
            .target = fromDrumKit({0.277f, 1.061f, 0.832f}),
            .roll = 1.6f,
            .fieldOfView = 14.7f};
}

void blocking(double filmTime, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);

    // Part of his torso at the right edge, both forearms reaching in from there. A
    // fast roll on the floor tom, through both shots.
    WideKit::drum(
        pose, filmTime, {.lean = 0.f}, {}, {.grip = WideKit::LeftGrip::Open});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 1.15f;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.75f;
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    look.vignette = 0.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/toms-low-front-left", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
