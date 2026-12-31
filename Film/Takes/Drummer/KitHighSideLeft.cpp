#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 058 to 065: from above and just behind the drummer's left shoulder,
// across the whole kit to the far wall.
namespace Avenger
{
namespace
{
// Solved from the outlines of all four drum heads, five cymbals and the hi-hat.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.982f, 1.612f, -0.025f}),
            .target = fromDrumKit({0.231f, 1.128f, 0.426f}),
            .roll = -2.3f,
            .fieldOfView = 33.6f};
}

void blocking(double filmTime, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);

    // Bowed over the kit from shot 062 on.
    WideKit::drum(pose, filmTime, {.lean = filmTime < 78.0 ? 6.f : 24.f});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 0.95f;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.7f;
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    look.vignette = 0.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/kit-high-side-left", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
