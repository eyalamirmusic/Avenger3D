#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shot 105, under half a second: he leans in and sings at the lens, the pop filter
// edge-on and the microphone in its round mount beside him.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.4f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        478.f,
        248.f,
        0.24f,
        {.heading = 90.f, .pitch = -10.f, .fieldOfView = 45.f});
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
                             lens().pixel(145.f, 150.f, 1.2f),
                             RedShirtShot::BoardEdge::Right);

    auto singer = RedShirtShot::placeSinger(
        pose,
        room,
        lens(),
        {.mouth = mouth, .lean = 16.f, .light = 0.65f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkUpright,
        {.capsule = lens().pixel(798.f, 285.f, 0.235f),
         .head = up + right * 0.15f - forward * 0.6f,
         .front = right * -0.85f + forward * 0.5f,
         .standHeading = lens().heading + 180.f + 60.f,
         .filter = lens().pixel(645.f, 370.f, 0.195f),
         .filterNormal = lens().normalAt(645.f, 370.f, 86.f, -18.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.5f;
    how.manner.look = lens().eye;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // His lips forward and slack, no teeth.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.open = 0.6f, .least = 0.55f, .round = 1.f, .wide = 0.f, .lips = 0.f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-mic-right-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     RedShirtShot::look(0.55f))
} // namespace Avenger
