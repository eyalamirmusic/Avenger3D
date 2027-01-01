#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shots 047, 048, 055 and 057: his face from the front right and a little above,
// eyes down, the pop filter edge-on and the top of the microphone in the corner.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.2f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        436.f,
        350.f,
        0.312f,
        {.heading = 90.f, .pitch = -9.f, .roll = -6.f, .fieldOfView = 42.f});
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
        pose,
        room,
        lens(),
        {.mouth = mouth, .turn = 42.f, .lean = 10.f, .light = 0.2f, .lightTurn = 5.f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkUpright,
        {.capsule = lens().pixel(748.f, 562.f, 0.28f),
         .head = up * 0.97f + right * 0.22f,
         .front = right * -0.75f + forward * 0.65f,
         .standHeading = lens().heading + 180.f + 45.f,
         .filter = lens().pixel(632.f, 432.f, 0.3f),
         .filterNormal = lens().normalAt(632.f, 432.f, 86.f, -12.f)});
    RedShirtShot::scaleMicrophone(pose, room.microphones.darkUpright, 0.85f);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.007f};
    how.movement = 0.6f;
    how.manner.look = lens().pixel(1000.f, 400.f, 0.2f);
    how.manner.chinUp = 17.f;
    how.manner.tilt = -13.f;
    how.manner.frown = 0.7f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Worried, his mouth hanging open, the lips slack over the teeth.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.least = 0.34f, .round = 0.15f, .wide = 0.1f, .lips = 0.2f});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = RedShirtShot::look(0.46f);
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.84f;
    look.grade.tint = {0.94f, 1.01f, 1.01f};
    look.grade.lift = {0.04f, 0.045f, 0.045f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-three-quarter-right-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
