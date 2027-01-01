#include "Film/Takes/Vocalist/WindowShot.h"

// Shots 087 to 093: a camera rolled far over, from his front right, with the
// silver microphone lying across the picture and the window behind it.
namespace Avenger
{
namespace
{
// Solved from the window's casing and ledge.
constexpr auto lens = WindowShot::Lens {.eye = {5.378f, 1.46f, -3.059f},
                                        .heading = -100.5f,
                                        .pitch = -1.85f,
                                        .roll = -37.5f,
                                        .fieldOfView = 47.2f};

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = WindowShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(546.f, 128.f, 0.78f),
                                           .turn = 45.f,
                                           .lean = 10.f,
                                           .light = 0.12f,
                                           .lightTurn = 40.f});

    // Shots 092 and 093 show little but his face, which is darker in the footage
    // than his shirt and the window in the shots before.
    constexpr auto closerShots = 114.0;

    if (filmTime > closerShots)
        pose.scaleLight(room.room.lights.vocal, 0.6f);

    // The picture's own axes: he stands aslant in them.
    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverEndOn,
        {.capsule = lens.pixel(627.f, 201.f, 0.65f),
         .head = right * -1.f,
         .front = up * 0.6f - forward * 0.6f,
         .standHeading = lens.heading - 45.f,
         .filter = lens.pixel(606.f, 189.f, 0.72f),
         .filterNormal = lens.normalAt(606.f, 189.f, 40.f, -20.f),
         .filterScale = 1.13f});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.02f};
    how.movement = 1.4f;
    how.manner.look = lens.eye + turnY(lens.heading + 180.f) * Vec3 {0.45f, -0.1f, 0.f};
    how.manner.turn = 6.f;
    how.manner.frown = 0.4f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shot 092 is sung with the teeth showing and the eyes nearly shut.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.lids = 0.12f},
                  {{.from = 111.15, .to = 111.5, .mouth = MouthFit::shout(1.15f)},
                   {.from = 117.4,
                    .to = 118.0,
                    .mouth = MouthFit::shout(0.5f, 0.6f),
                    .lids = 0.35f}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = WindowShot::look(0.42f);
    look.grade.contrast = 1.2f;
    look.grade.saturation = 0.84f;
    look.grade.lift = {0.035f, 0.035f, 0.035f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/bust-from-right-canted",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
