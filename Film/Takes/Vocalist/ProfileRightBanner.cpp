#include "Film/Takes/Vocalist/FittedShot.h"

// Shots 081, 083 and 085: his right side very close, shouting past the pop filter
// into the upright silver microphone, the banner behind.
namespace Avenger
{
namespace
{
// The pale board's edge, which shows under his chin, puts the lens there.
constexpr auto lens =
    WindowShot::Lens {.eye = {4.19f, 1.526f, -2.56f}, .heading = 0.f, .fieldOfView = 35.f};

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    // Its lower edge crosses the frame under his mouth.
    pose.place(room.banner, at({3.86f, 1.8f, -1.748f}, turnY(180.f)));

    auto singer = FittedShot::placeSinger(
        pose,
        room,
        lens,
        {.mouth = lens.pixel(345.f, 450.f, 0.172f), .turn = 70.f, .lean = 14.f});

    // From no further to the right: the lamp would be inside the wall's foam.
    FittedShot::lightFrom(pose, room, lens, singer.mouth, {-0.15f, 0.3f, 1.f}, 1.f);

    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverUpright,
        {.capsule = lens.pixel(825.f, 335.f, 0.255f),
         .head = lens.up(),
         .front = lens.forward() * -1.f + lens.right() * 0.35f,
         .standHeading = lens.heading - 90.f,
         .filter = lens.pixel(600.f, 418.f, 0.21f),
         .filterNormal = lens.normalAt(600.f, 418.f, 99.f, 0.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.004f};
    how.movement = 0.5f;
    how.intensity = 0.55f;
    how.manner.frown = 0.3f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // His lips pushed forward, a little off the teeth.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.least = 0.16f, .round = 0.5f, .wide = 0.f, .lips = 0.8f, .lids = 0.1f});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = FittedShot::look(LiveRoomUse::Vocal, 1.6f, 1.5f);
    look.grade.contrast = 1.14f;
    look.grade.saturation = 0.66f;
    look.grade.tint = {0.94f, 1.f, 1.08f};
    look.grade.lift = {0.03f, 0.035f, 0.045f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/profile-right-banner",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
