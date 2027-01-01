#include "Film/Takes/Vocalist/WindowShot.h"

// Shots 120 to 129: close to his face from the front right, along the window
// wall, with the silver microphone large on the right.
namespace Avenger
{
namespace
{
// Solved from the window's casing and ledge at its north end.
constexpr auto lens = WindowShot::Lens {.eye = {4.365f, 1.418f, -3.24f},
                                        .heading = -142.6f,
                                        .pitch = -7.6f,
                                        .roll = -2.5f,
                                        .fieldOfView = 36.f};

CameraPose camera(double)
{
    return lens.camera(0.25f);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = WindowShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(378.f, 413.f, 0.345f),
                                           .turn = 48.f,
                                           .light = 0.35f,
                                           .lightTurn = 50.f});

    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverSlung,
        {.capsule = lens.pixel(690.f, 490.f, 0.35f),
         .head = right * -0.57f - up * 0.82f,
         .front = right * -0.6f - forward * 0.6f,
         .standHeading = lens.heading + 180.f + 75.f,
         .filter = lens.pixel(615.f, 430.f, 0.38f),
         .filterNormal = lens.normalAt(615.f, 430.f, 62.f, -18.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.007f};
    how.movement = 0.7f;
    how.manner.look = lens.eye + right * 0.4f;
    how.manner.frown = 0.5f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shouts that the score has too small.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.wide = 0.7f, .lids = 0.1f},
                  {{.from = 154.85, .to = 155.15, .mouth = MouthFit::shout(1.f)},
                   {.from = 167.75, .to = 168.05, .mouth = MouthFit::shout(1.2f)},
                   {.from = 168.95, .to = 169.25, .mouth = MouthFit::shout(0.55f, 0.4f)}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = WindowShot::look(0.46f);
    look.grade.contrast = 1.18f;
    look.grade.lift = {0.03f, 0.03f, 0.03f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-from-right-window",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
