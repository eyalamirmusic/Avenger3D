#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shot 104: from in front and a little above, over the tilted microphone and the
// pop filter behind it. He looks down, his fringe over the glasses.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.2f);

const RedShirtShot::Lens& lens()
{
    static const auto made =
        RedShirtShot::lensOn(mouth,
                             517.f,
                             271.f,
                             0.345f,
                             {.heading = 90.f, .pitch = -12.f, .fieldOfView = 45.f});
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
                             lens().pixel(630.f, 250.f, 1.2f),
                             RedShirtShot::BoardEdge::Left);

    auto singer = RedShirtShot::placeSinger(pose,
                                            room,
                                            lens(),
                                            {.mouth = mouth,
                                             .turn = 14.f,
                                             .chinUp = -8.f,
                                             .light = 0.28f,
                                             .lightTurn = 30.f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkTilted,
        {.capsule = lens().pixel(451.f, 391.f, 0.265f),
         .head = right * -0.64f + up * 0.77f,
         .front = forward + right * 0.25f + up * 0.15f,
         .standHeading = lens().heading + 180.f,
         .filter = lens().pixel(445.f, 413.f, 0.305f),
         .filterNormal = lens().normalAt(434.f, 413.f, 35.f, 70.f)});
    RedShirtShot::scaleMicrophone(pose, room.microphones.darkTilted, 0.92f);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.5f;
    how.manner.look = lens().eye + right * 0.12f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);
    MouthFit::fit(sung.face,
                  filmTime,
                  {.least = 0.22f, .round = 0.25f, .wide = 0.f, .lips = 0.4f});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = RedShirtShot::look(0.38f);
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.72f;
    look.grade.tint = {0.97f, 1.f, 1.06f};
    look.grade.lift = {0.035f, 0.035f, 0.045f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-over-mic-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
