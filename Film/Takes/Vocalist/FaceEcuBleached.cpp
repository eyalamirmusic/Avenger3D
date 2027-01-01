#include "Film/Takes/Vocalist/WindowShot.h"

// Shot 053: his face from brows to chin, turned to the picture's right and burnt
// out, the window's pale frame behind it.
namespace Avenger
{
namespace
{
constexpr auto lens = WindowShot::Lens {.eye = {5.1f, 1.5f, -3.6f},
                                        .heading = -90.f,
                                        .roll = 5.f,
                                        .fieldOfView = 21.f};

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
                                          {.mouth = lens.pixel(548.f, 410.f, 0.35f),
                                           .turn = 30.f,
                                           .lean = 8.f,
                                           .light = 1.3f,
                                           .lightTurn = -30.f});
    pose.setLightColour(room.singerLight, {1.f, 0.99f, 0.98f});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.012f};
    how.intensity = 1.2f;
    how.manner.look = lens.eye + lens.right() * 0.2f - lens.up() * 0.05f;
    how.manner.turn = 13.f;
    how.manner.frown = 0.25f;

    // Into the lens at the very end.
    auto atLens = how.manner;
    atLens.look = lens.eye;
    how.moments.add({.from = 69.5, .to = 71.0, .ease = 0.2, .manner = atLens});
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // His upper teeth show as he opens his mouth, more than elsewhere.
    sung.face.upperLipRaise += 0.45f * sung.face.jawOpen;
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = WindowShot::look(1.5f);
    look.grade.saturation = 0.52f;
    look.grade.tint = {1.f, 1.f, 1.f};
    look.bloom = 0.12f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "vocalist/face-ecu-bleached", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
