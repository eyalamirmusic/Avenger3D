#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"
#include "Film/Takes/Drummer/CloseKitLight.h"

// Shot 096: the snare nearly edge-on with its microphone, from the hi-hat's side,
// the floor tom behind it and the first rack tom at the left.
namespace Avenger
{
namespace
{
// Solved from the outlines of the snare and the floor tom.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({0.557f, 0.792f, 0.767f}),
            .target = fromDrumKit({-0.019f, 0.730f, 0.610f}),
            .roll = 3.8f,
            .fieldOfView = 36.2f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {0.94f, 0.95f, 1.f});
    pose.hide(room.drumKit.snareMicrophoneStand);

    // The right hand comes in from the upper right corner to strike behind the
    // microphone, the left stick lies level across the snare, then the right one
    // goes up.
    using CloseKit::eased;
    auto snare = room.drumKit[Props::Drum::Snare].head.point;
    auto rightDown = 1.f - eased(filmTime, 127.60, 127.67);
    auto rightUp = eased(filmTime, 127.95, 128.09);
    auto leftDown = 1.f - eased(filmTime, 127.67, 127.76);

    auto right = CloseKit::stickOnHead({.tip = snare + Vec3 {-0.06f, 0.004f, 0.05f},
                                        .heading = 14.f,
                                        .pitch = 32.f,
                                        .lift = 22.f * rightDown + 60.f * rightUp,
                                        .handUp = 0.03f * rightDown + 0.10f * rightUp});
    auto left = CloseKit::stickOnHead({.tip = snare + Vec3 {0.034f, 0.006f, -0.018f},
                                       .heading = -16.f,
                                       .pitch = 7.f,
                                       .lift = 22.f * leftDown});
    CloseKit::drum(pose,
                   filmTime,
                   {},
                   {.passages = {{127.20, 128.60, Performance::DrumStyle::Rest}}},
                   {.rightStick = right, .leftStick = left});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 2.f;
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.75f;
    look.grade.tint = {0.98f, 0.98f, 1.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/snare-edge-low-left", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
