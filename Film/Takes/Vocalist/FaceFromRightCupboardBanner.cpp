#include "Film/Takes/Vocalist/MicrophoneShot.h"

// Shot 091, the left panel: his face from the front right and a little below,
// under the cupboards, with the banner and the back of the microphone behind the
// pop filter's edge.
namespace Avenger
{
namespace
{
// Solved from the banner's letters and the cupboards. It stands where the window
// wall is, which is taken away.
constexpr auto lens = MicrophoneShot::Lens {.eye = {3.464f, 1.305f, -2.534f},
                                            .heading = 60.9f,
                                            .pitch = 10.8f,
                                            .roll = -6.5f,
                                            .fieldOfView = 50.f};

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    MicrophoneShot::hangBanner(pose, room);
    pose.hide(room.room.west);
    pose.scaleLight(room.room.lights.vocal, 1.9f);

    auto singer = MicrophoneShot::placeSinger(pose,
                                              room,
                                              lens,
                                              {.mouth = lens.pixel(449.f, 354.f, 0.25f),
                                               .turn = 34.f,
                                               .light = 1.5f,
                                               .lightTurn = -40.f});

    MicrophoneShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverUpright,
        lens,
        {.capsule = lens.pixel(706.f, 528.f, 0.215f),
         .away = lens.right() - lens.forward() * 0.5f,
         .lean = -45.f,
         .filter = lens.pixel(632.f, 412.f, 0.26f),
         .filterNormal = lens.normalAt(632.f, 419.f, 89.f, -33.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.3f;
    how.manner.look = lens.eye + lens.right() * 0.17f - lens.up() * 0.06f;
    how.manner.chinUp = 12.f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Looking down past the microphone, the corners of his mouth slack.
    MouthFit::fit(
        sung.face, filmTime, {.open = 1.2f, .wide = 0.2f, .lips = 0.5f, .lids = 0.25f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-from-right-cupboard-banner",
                     liveRoomStageId,
                     blocking,
                     camera,
                     MicrophoneShot::look(1.f))
} // namespace Avenger
