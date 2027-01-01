#include "Film/Takes/Vocalist/MicrophoneShot.h"

// Shot 079: past the lens to the picture's right, the banner beside his head and
// the top of the silver microphone in the corner.
namespace Avenger
{
namespace
{
// Solved from the banner, the cupboards' lower edge and the pale board.
constexpr auto lens = MicrophoneShot::Lens {.eye = {4.127f, 1.393f, -3.105f},
                                            .heading = 10.5f,
                                            .pitch = -3.4f,
                                            .roll = 0.5f,
                                            .fieldOfView = 46.f};

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    MicrophoneShot::hangBanner(pose, room);
    pose.scaleLight(room.room.lights.vocal, 1.7f);

    auto singer = MicrophoneShot::placeSinger(pose,
                                              room,
                                              lens,
                                              {.mouth = lens.pixel(404.f, 416.f, 0.3f),
                                               .turn = 27.f,
                                               .light = 0.5f,
                                               .lightTurn = -10.f});

    auto capsule = lens.pixel(742.f, 506.f, 0.33f);
    MicrophoneShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverUpright,
        lens,
        {.capsule = capsule,
         .away = lens.right() - lens.forward() * 0.5f,
         .filter = lens.pixel(638.f, 498.f, 0.3f),
         .filterNormal = lens.normalAt(638.f, 498.f, 88.f, -23.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.006f};
    how.movement = 0.6f;
    how.intensity = 0.75f;
    how.manner.look = lens.eye + lens.right() * 0.16f + lens.up() * 0.03f;
    how.manner.tilt = 4.f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Quiet, his lips just apart.
    MouthFit::fit(
        sung.face,
        filmTime,
        {.open = 0.8f, .round = 0.15f, .wide = 0.f, .lips = 0.45f, .lids = 0.08f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-banner-gaze-right",
                     liveRoomStageId,
                     blocking,
                     camera,
                     MicrophoneShot::look(0.7f))
} // namespace Avenger
