#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shots 055 and 057: his left profile, chin raised to the microphone, the picture
// canted so that everything upright leans to the right.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.4f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        417.f,
        217.f,
        0.55f,
        {.heading = 90.f, .pitch = -6.f, .roll = -24.f, .fieldOfView = 40.f});
    return made;
}

CameraPose camera(double)
{
    return lens().camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    RedShirtShot::standBoard(pose,
                             room,
                             lens(),
                             lens().pixel(156.f, 60.f, 1.8f),
                             RedShirtShot::BoardEdge::Right);

    auto singer = RedShirtShot::placeSinger(pose,
                                            room,
                                            lens(),
                                            {.mouth = mouth,
                                             .turn = -82.f,
                                             .lean = 10.f,
                                             .chinUp = 14.f,
                                             .light = 0.3f,
                                             .lightTurn = 25.f});

    constexpr auto up = Vec3 {0.f, 1.f, 0.f};
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkUpright,
        {.capsule = lens().pixel(262.f, 172.f, 0.52f),
         .head = up,
         .front = singer.facing * -1.f,
         .standHeading = lens().heading + 180.f - 82.f,
         .filter = lens().pixel(332.f, 194.f, 0.53f),
         .filterNormal = lens().normalAt(332.f, 194.f, 89.f, 154.f),
         .filterScale = 1.17f});
    pose.shift(room.microphones.darkUpright.parts.microphone.mount, up * 0.03f);
    RedShirtShot::scaleMicrophone(pose, room.microphones.darkUpright, 0.78f);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.4f;
    how.manner.look = singer.mouth + singer.facing + up * 0.35f;
    how.manner.frown = 0.2f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Nearly shut, unlike in face-three-quarter-right-red beside it.
    MouthFit::fit(
        sung.face, filmTime, {.open = 0.6f, .round = 0.2f, .wide = 0.f, .lips = 0.2f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/profile-left-canted-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     RedShirtShot::look(1.05f))
} // namespace Avenger
