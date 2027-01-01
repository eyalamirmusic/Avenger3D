#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shot 100, two thirds of a second: his mouth over the pop filter, from in front.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.55f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth, 495.f, 240.f, 0.235f, {.heading = 90.f, .pitch = 3.f, .fieldOfView = 39.f});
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

    auto singer = RedShirtShot::placeSinger(
        pose, room, lens(), {.mouth = mouth, .turn = 4.f, .light = 0.4f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkLevel,
        {.capsule = lens().pixel(362.f, 460.f, 0.155f),
         .head = right * -0.76f + up * 0.65f,
         .front = forward + up * 0.3f + right * 0.2f,
         .standHeading = lens().heading + 180.f,
         .filter = lens().pixel(378.f, 445.f, 0.182f),
         .filterNormal = lens().normalAt(384.f, 460.f, 15.f, 90.f),
         .filterScale = 0.7f});
    RedShirtShot::scaleMicrophone(pose, room.microphones.darkLevel, 0.72f);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.003f};
    how.movement = 0.3f;
    how.manner.look = lens().eye + up * 0.1f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // A round "oh" that covers the teeth.
    MouthFit::fit(
        sung.face, filmTime, {.open = 1.3f, .round = 1.f, .wide = 0.f, .lips = 0.f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/mouth-ecu-front-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     RedShirtShot::look(0.7f))
} // namespace Avenger
