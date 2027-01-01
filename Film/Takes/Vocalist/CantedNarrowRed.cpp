#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shots 106 and 107: from in front and above, the camera tipped over to its right,
// his whole head bent to the microphone that lies across the pop filter.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.4f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        508.f,
        280.f,
        0.345f,
        {.heading = 90.f, .pitch = -16.f, .roll = 30.f, .fieldOfView = 45.f});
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
                                             .turn = 10.f,
                                             .chinUp = -6.f,
                                             .light = 0.65f,
                                             .lightTurn = -20.f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkTilted,
        {.capsule = lens().pixel(584.f, 409.f, 0.285f),
         .head = right * -0.97f + up * 0.24f,
         .front = forward + up * 0.3f,
         .standHeading = lens().heading + 180.f,
         .filter = lens().pixel(598.f, 404.f, 0.31f),
         .filterNormal = lens().normalAt(598.f, 404.f, 40.f, -15.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.6f;
    how.manner.look = lens().pixel(600.f, 460.f, 0.12f);
    how.manner.frown = 0.2f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Round and small, where canted-close-red beside it is open.
    MouthFit::fit(
        sung.face,
        filmTime,
        {.round = 0.4f, .wide = 0.f, .lips = 0.2f, .lids = 0.3f},
        {{.from = 135.3, .to = 135.6, .mouth = {.jawOpen = 0.52f, .mouthRound = 1.f}}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = RedShirtShot::look(0.6f);
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.62f;
    look.grade.tint = {0.92f, 1.f, 1.06f};
    look.grade.lift = {0.04f, 0.045f, 0.05f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/canted-narrow-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
