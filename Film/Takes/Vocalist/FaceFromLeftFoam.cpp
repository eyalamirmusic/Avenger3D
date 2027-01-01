#include "Film/Takes/Vocalist/BoothShot.h"

// Shot 090: from his front left, singing past the lens at the silver microphone,
// foam behind and the door's wood by his shoulder.
namespace Avenger
{
namespace
{
constexpr auto mouth = Vec3 {4.6f, 1.52f, -1.66f};
constexpr auto facing = 47.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = -90.f,
                                                 .pitch = 7.f,
                                                 .fieldOfView = 38.f,
                                                 .point = mouth,
                                                 .pixel = {484.f, 274.f},
                                                 .depth = 0.42f});
    return made;
}

CameraPose camera(double)
{
    return view().camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    pose.hide(room.room.cupboards);
    pose.hide(room.banner);
    pose.hide(room.room.cupboardCables);
    pose.hide(room.room.hangingCord);

    auto singer =
        BoothShot::placeSinger(pose, room, {.mouth = mouth, .headingDegrees = facing});
    // As far to the left as the south wall lets it.
    lightSinger(pose, room, singer.mouth, turnY(80.f) * Vec3 {0.f, 0.f, 1.f}, 1.f);

    BoothShot::placeMicrophoneAndFilter(pose,
                                        room.microphones.silverHanging,
                                        view(),
                                        {.capsule = view().pixel(258.f, 278.f, 0.43f),
                                         .away = singer.facing,
                                         .lean = 40.f,
                                         .filter = {290.f, 272.f},
                                         .filterDepth = 0.5f,
                                         .off = 58.f,
                                         .towards = 0.f,
                                         .filterScale = 1.205f});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.008f};
    how.manner.tilt = -5.f;
    how.movement = 0.6f;
    how.manner.frown = 0.3f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);
    MouthFit::fit(sung.face, filmTime, {.lids = 0.12f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-from-left-foam",
                     liveRoomStageId,
                     blocking,
                     camera,
                     BoothShot::look(LiveRoomUse::Vocal, 0.95f))
} // namespace Avenger
