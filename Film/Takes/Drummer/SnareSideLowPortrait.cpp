#include "Film/Audio/SongMap.h"
#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"
#include "Film/Takes/Drummer/CloseKitLight.h"

// Shots 027, 033, 036 and 041: low from the drummer's left, past the underside of
// the hi-hat to the snare. The camera lies on its side, so world up points to the
// left of the native frame; the timeline's quarter turn stands it upright.
namespace Avenger
{
namespace
{
// Solved from the outlines of the hi-hat, the snare and the floor tom.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({1.195f, 0.501f, 0.324f}),
            .target = fromDrumKit({0.221f, 0.596f, 0.530f}),
            .roll = 85.1f,
            .fieldOfView = 33.1f};
}

// From the hand at the near rim over the head, down at each snare of the track.
TRS stickAcrossSnare(double filmTime)
{
    const auto& song = theSong();
    auto raised = 0.f;

    if (auto next = song.nextOnset(SongBand::Snare, filmTime))
    {
        auto before = song.previousOnset(SongBand::Snare, filmTime);
        auto gap = before ? next->time - before->time : 1.0;
        auto left = next->time - filmTime;
        raised = CloseKit::eased(-left, -0.24, -0.08)
                 * CloseKit::eased(left, 0.0, 0.07)
                 * CloseKit::eased(gap, 0.05, 0.35);
    }

    const auto& snare = liveRoomStage().drumKit[Props::Drum::Snare].head.point;
    return CloseKit::stickOnHead({.tip = snare + Vec3 {-0.09f, 0.006f, 0.13f},
                                  .heading = -50.f,
                                  .pitch = 6.f,
                                  .lift = 38.f * raised,
                                  .handUp = 0.025f * raised});
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {1.f, 0.96f, 0.88f});
    CloseKit::addLamp(pose,
                      room,
                      fromDrumKit({1.3f, 1.5f, 0.1f}),
                      fromDrumKit({0.1f, 0.5f, 0.6f}),
                      0.7f,
                      {1.f, 0.96f, 0.88f});

    // Facing the kit, which is image left once upright: the left thigh under the
    // snare's right half, the shin down to the hi-hat's pedal, the left forearm
    // level at the snare's rim and the right one above it; chin at the top right.
    // The right stick is on the ride and the left hand lies on the snare, its stick
    // across the head; in shot 036 both hit the snare in turn, hands out of sight.
    using Performance::DrumStyle;
    using Performance::DrumVoice;
    auto isOnSnare = filmTime > 43.f && filmTime < 45.f;
    auto hands = isOnSnare
                     ? CloseKit::SnareHands {.right = {.away = 0.06f},
                                             .left = {.away = 0.04f}}
                     : CloseKit::SnareHands {.leftStick = stickAcrossSnare(filmTime),
                                             .isLeftOverhand = true};
    CloseKit::drum(
        pose,
        filmTime,
        {.lean = 2.f},
        {.passages = {{36.4, 37.6, DrumStyle::Groove, DrumVoice::Ride},
                      {43.8, 44.7, DrumStyle::Roll, DrumVoice::HiHat},
                      {49.6, 51.2, DrumStyle::Groove, DrumVoice::Ride}},
         .reachLean = 0.4f},
        hands,
        {.forward = 0.08f});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 3.f;
    look.environmentIntensity *= 4.f; // chrome in the dark
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.64f;
    look.grade.tint = {0.97f, 1.f, 1.04f};
    look.grade.lift = {0.03f, 0.03f, 0.025f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/snare-side-low-portrait", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
