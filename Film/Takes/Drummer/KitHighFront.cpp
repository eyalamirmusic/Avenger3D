#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 082 to 086: from high in front of the kit, over the rack toms, down at the
// drummer, the ride filling the left of the picture.
namespace Avenger
{
namespace
{
// Solved from the outlines of the four drum heads, the ride, the small crash and
// the hi-hat.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({-0.216f, 2.146f, 1.402f}),
            .target = fromDrumKit({-0.263f, 1.291f, 0.885f}),
            .roll = -1.8f,
            .fieldOfView = 27.8f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);

    // Below 0 it takes light away: the footage's cymbals reflect a dark ceiling.
    // Times the brass's own yellow, so equal parts would leave it green.
    pose.setGlow(room.drumKit.brass, {-0.2f, -0.245f, -0.28f});
    WideKit::drum(pose, filmTime);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 0.85f;
    look.grade.contrast = 1.04f;
    look.grade.saturation = 0.64f;
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    look.vignette = 0.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/kit-high-front", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
