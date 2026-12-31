#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"
#include "Film/Takes/Drummer/CloseKitLight.h"

// Shots 048 (as filmed) and 052 to 054 (a quarter turn): across the snare from the
// drummer's right knee. The camera lies on its side and is canted besides.
namespace Avenger
{
namespace
{
// Solved from the outlines of the snare's two hoops, the floor tom and the first
// rack tom.
CameraPose camera(double)
{
    return {.eye = fromDrumKit({-0.554f, 0.798f, 0.270f}),
            .target = fromDrumKit({0.001f, 0.763f, 0.494f}),
            .roll = 57.6f,
            .fieldOfView = 38.4f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    CloseKit::whitenLights(pose, room, {1.f, 0.96f, 0.88f});

    // Only foam and a strip of bare wood are seen over there.
    pose.hide(room.banner);

    // His right thigh fills the lower left corner once turned; the right forearm
    // sweeps in from the upper left, over the snare to the hi-hat and back.
    // On the snare it lands further away from him than usual.
    auto during = [&](double from, double to)
    {
        return CloseKit::eased(filmTime, from - 0.15, from)
               * (1.f - CloseKit::eased(filmTime, to, to + 0.15));
    };
    auto onSnare = during(59.80, 59.84) + during(65.69, 65.75) + during(69.98, 70.30);

    using enum Performance::DrumVoice;
    constexpr auto right = Characters::Side::Right;
    CloseKit::drum(pose,
                   filmTime,
                   {},
                   {.hits = {{59.82, right, Snare},
                             {65.42, right, RackTom1, 0.6f},
                             {65.72, right, Snare},
                             {65.97, right, RackTom1, 0.7f},
                             {70.00, right, Snare},
                             {70.28, right, Snare},
                             {70.55, right, RackTom1}}},
                   {.right = {.toLeft = -0.02f * onSnare, .away = 0.08f * onSnare},
                    .left = {.toLeft = 0.10f, .away = -0.06f}});
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 1.9f;
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.68f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/snare-canted-from-right", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
