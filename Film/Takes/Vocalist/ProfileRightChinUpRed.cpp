#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shot 047: his right profile, head tipped back, singing hard at the microphone in
// the upper right; the picture is canted so that everything upright leans left.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.2f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        490.f,
        335.f,
        0.25f,
        {.heading = 90.f, .roll = 25.f, .fieldOfView = 40.f});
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

    auto singer = RedShirtShot::placeSinger(pose,
                                            room,
                                            lens(),
                                            {.mouth = mouth,
                                             .turn = 78.f,
                                             .chinUp = 12.f,
                                             .light = 0.7f,
                                             .lightTurn = -20.f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkUpright,
        {.capsule = lens().pixel(880.f, 160.f, 0.275f),
         .head = right * -0.2f + up,
         .front = right * -0.9f + forward * 0.25f,
         .standHeading = lens().heading + 180.f + 80.f,
         .filter = lens().pixel(700.f, 240.f, 0.205f),
         .filterNormal = lens().normalAt(700.f, 240.f, 86.f, 24.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.5f;
    how.manner.look = singer.mouth + singer.facing + Vec3 {0.f, 0.15f, 0.f};
    how.manner.frown = 0.3f;
    showSinger(
        pose,
        room,
        Performance::sing(room.performers.singer, singer.pose, filmTime, how));
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/profile-right-chin-up-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     RedShirtShot::look(0.74f))
} // namespace Avenger
