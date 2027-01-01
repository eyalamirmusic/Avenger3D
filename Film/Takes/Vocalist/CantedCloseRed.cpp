#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shot 106: very close, the camera tipped over to its right, so that he leans in
// from the upper left behind a pop filter and the microphone lying across.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.55f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        432.f,
        205.f,
        0.25f,
        {.heading = 90.f, .pitch = -10.f, .roll = 34.f, .fieldOfView = 42.f});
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
        {.mouth = mouth, .turn = 8.f, .lean = 28.f, .light = 0.45f, .lightTurn = -30.f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkLevel,
        {.capsule = lens().pixel(637.f, 487.f, 0.19f),
         .head = right * -1.f - up * 0.05f,
         .front = forward + up * 0.35f,
         .standHeading = lens().heading + 180.f,
         .filter = lens().pixel(640.f, 380.f, 0.225f),
         .filterNormal = lens().normalAt(640.f, 380.f, 42.f, -25.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.004f};
    how.movement = 0.4f;
    how.manner.look = lens().eye;
    how.manner.tilt = -14.f;
    how.manner.frown = 0.3f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // An open "ah" with no teeth, his eyes on the microphone.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.wide = 0.f, .lips = 0.2f, .lids = 0.3f},
                  {{.from = 135.3,
                    .to = 135.6,
                    .mouth = {.jawOpen = 0.5f, .mouthRound = 0.15f}}});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/canted-close-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     RedShirtShot::look(0.85f))
} // namespace Avenger
