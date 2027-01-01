#include "Film/Takes/Vocalist/BoothShot.h"

// Shots 097 to 099: he stares into the lens over the pop filter, foam behind.
namespace Avenger
{
namespace
{
// As far from the east wall as the foam's bumps are small in the picture.
constexpr auto mouth = Vec3 {5.9f, 1.52f, -3.2f};
constexpr auto facing = -96.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = 90.f,
                                                 .fieldOfView = 42.f,
                                                 .point = mouth,
                                                 .pixel = {542.f, 362.f},
                                                 .depth = 0.38f});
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

    auto singer =
        BoothShot::placeSinger(pose, room, {.mouth = mouth, .headingDegrees = facing, .lean = 14.f});
    lightSinger(pose, room, singer.mouth, turnY(-110.f) * Vec3 {0.f, 0.f, 1.f}, 0.8f);

    // Seen on its edge, in the lower corner.
    BoothShot::placeMicrophoneAndFilter(pose,
                                        room.microphones.darkUpright,
                                        view(),
                                        {.capsule = view().pixel(276.f, 505.f, 0.28f),
                                         .away = singer.facing,
                                         .lean = -40.f,
                                         .filter = {443.f, 512.f},
                                         .filterDepth = 0.3f,
                                         .off = 78.f,
                                         .towards = 41.f,
                                         .filterScale = 1.03f});

    pose.hide(room.microphones.darkUpright.parts.microphone.filterClamp);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.4f;
    how.intensity = 0.5f;
    how.manner.look = view().eye;
    how.manner.stare = 0.7f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // His lips stay a little apart.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.least = 0.32f, .round = 0.8f, .wide = 0.f, .lips = 0.f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-stare-foam-left",
                     liveRoomStageId,
                     blocking,
                     camera,
                     BoothShot::look(LiveRoomUse::Vocal, 0.72f))
} // namespace Avenger
