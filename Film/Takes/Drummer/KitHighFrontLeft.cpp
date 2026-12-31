#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

// Shots 112 to 129: from high at the drummer's front left, over the splash, the
// front crash filling the upper left of the picture.
namespace Avenger
{
namespace
{
// Solved from the outlines of the drum heads, splash, crash and hi-hat.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.987f, 1.731f, 0.693f}),
            .target = fromDrumKit({0.249f, 1.066f, 0.58f}),
            .roll = -0.3f,
            .fieldOfView = 30.5f};
}

void blocking(double filmTime, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);

    // Bowed over the snare from shot 125 on; from shot 121 on he looks ahead over
    // the kit, shouting at first.
    auto ahead = fromDrumKit({-0.35f, 1.1f, 1.6f});
    WideKit::drum(pose,
                  filmTime,
                  {.lean = filmTime < 160.0 ? 9.f : 20.f},
                  {.looks = {{.from = 156.f, .to = 166.f, .point = ahead}},
                   .faces = {{.from = 156.f,
                              .to = 159.3f,
                              .expression = Characters::Expression::OpenVowel,
                              .amount = 1.f}}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 0.82f;
    look.environmentIntensity *= 0.7f;
    look.grade.contrast = 1.06f;
    look.grade.saturation = 0.7f;
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    look.vignette = 0.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/kit-high-front-left", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
