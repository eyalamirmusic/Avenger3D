#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"

// Shots 102 to 107: down on the snare from the drummer's left, the floor tom at
// the upper right. Only the middle 1.26:1 of the frame is ever seen.
namespace Avenger
{
namespace
{
// Solved from the outlines of the snare and the floor tom.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.3f, 0.974f, 0.224f}),
            .target = fromDrumKit({-0.257f, 0.353f, 0.774f}),
            .roll = -4.4f,
            .fieldOfView = 38.8f};
}

void blocking(double filmTime, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), LiveRoomUse::Drums);

    // At image right: only the right thigh shows, between snare and floor tom, and
    // the hands, the left stick from the bottom edge, the right one from the right.
    // One passage of fast alternating strokes on the snare through all six shots,
    // where the film's own drumming is on the floor tom.
    using namespace Performance;
    CloseKit::drum(pose,
                   filmTime,
                   {},
                   {.passages = {{.from = 132.0,
                                  .to = 136.65,
                                  .style = DrumStyle::Roll,
                                  .round = {DrumVoice::Snare}}}},
                   {.right = {.toLeft = -0.11f, .away = 0.05f, .turn = -10.f},
                    .left = {.toLeft = -0.05f, .away = 0.01f, .turn = -30.f}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 0.85f;
    look.grade.contrast = 1.03f;
    look.grade.saturation = 0.7f;
    look.grade.tint = {0.98f, 1.01f, 1.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/snare-overhead-side-left", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
