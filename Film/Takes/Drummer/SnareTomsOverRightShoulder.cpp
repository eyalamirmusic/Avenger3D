#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitLight.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 089 and 093: from behind the drummer's right shoulder, down over the snare
// and all three toms.
namespace Avenger
{
namespace
{
// Solved from the outlines of the four heads.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({-0.515f, 1.442f, -0.049f}),
            .target = fromDrumKit({-0.091f, 0.784f, 0.573f}),
            .roll = -1.f,
            .fieldOfView = 34.7f};
}

void blocking(double filmTime,StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {1.f, 0.97f, 0.93f});

    // His back and right sleeve over the left quarter of the picture, the right
    // forearm coming out of it over the snare, the left one beyond.
    // Up off the stool and not leaning to the toms, which keeps his head out of the
    // picture.
    WideKit::drum(
        pose,
        filmTime,
        {.accessories = "none", .lean = 4.f},
        {.reachLean = 0.f},
        {.grip = WideKit::LeftGrip::Open, .moved = {0.f, 0.10f, 0.05f}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 0.95f;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.8f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("drummer/snare-toms-over-right-shoulder",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
