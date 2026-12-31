#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 067 to 075: almost level over the hi-hat at the drummer's torso, the
// splash cut by the top of the picture.
namespace Avenger
{
namespace
{
// Solved from the outlines of the four drum heads, the hi-hat, the splash and the
// two far cymbals, on the drummer's side of the snare microphone's boom, which
// otherwise crosses the middle of the picture.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.78f, 0.927f, 0.952f}),
            .target = fromDrumKit({-0.023f, 0.847f, 0.361f}),
            .roll = 1.5f,
            .fieldOfView = 37.2f};
}

void blocking(double filmTime, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);

    // Upright, cut at the chin by the top of the picture. Nearer to the camera than
    // the stool is, which is out of the picture.
    WideKit::drum(pose,
                  filmTime,
                  {.lean = -6.f},
                  {.looks = {{.from = 85.0,
                              .to = 100.0,
                              .point = fromDrumKit({-0.2f, 1.3f, 1.3f})}}},
                  {.grip = WideKit::LeftGrip::Open, .moved = {0.1f, 0.03f, 0.23f}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 1.05f;
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.65f;
    look.grade.tint = {0.98f, 1.02f, 1.07f};
    look.vignette = 0.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/torso-over-hihat", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
