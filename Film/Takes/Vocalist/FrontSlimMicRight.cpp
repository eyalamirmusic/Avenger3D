#include "Film/Takes/Vocalist/MicrophoneShot.h"

// Shot 075: down into the lens from under the cupboards, the slim microphone from
// the right edge.
namespace Avenger
{
namespace
{
// Solved from the cupboards' lower edge, a joint and a handle of their doors, and
// the pale board.
constexpr auto lens = MicrophoneShot::Lens {.eye = {4.26f, 1.129f, -2.765f},
                                            .heading = 34.9f,
                                            .pitch = 12.7f,
                                            .roll = -2.4f,
                                            .fieldOfView = 50.f};

// The footage has the foam of the east wall this much nearer than the set.
constexpr auto eastWallNearer = 1.2f;

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    pose.hide(room.banner);
    pose.shift(room.room.east, {-eastWallNearer, 0.f, 0.f});
    pose.scaleLight(room.room.lights.vocal, 1.5f);

    auto singer = MicrophoneShot::placeSinger(pose,
                                              room,
                                              lens,
                                              {.mouth = lens.pixel(357.f, 359.f, 0.24f),
                                               .turn = 6.f,
                                               .light = 1.f,
                                               .lightTurn = -25.f});

    auto tip = lens.pixel(730.f, 393.f, 0.2f);
    auto end = lens.pixel(935.f, 412.f, 0.193f);
    MicrophoneShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.pencil,
        lens,
        {.capsule = tip,
         .away = end - tip,
         .filter = lens.pixel(694.f, 392.f, 0.285f),
         .filterNormal = lens.normalAt(694.f, 392.f, 62.f, -8.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.006f};
    how.movement = 0.6f;
    how.manner.look = lens.eye;
    how.manner.tilt = 2.f;
    how.manner.turn = 5.f;
    how.manner.frown = 0.3f;
    how.manner.chinUp = 6.f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // "Ah", his lips over the teeth, where the score has "ee".
    MouthFit::fit(
        sung.face,
        filmTime,
        {.wide = 0.4f, .lips = 0.4f, .lids = 0.15f},
        {{.from = 98.12,
          .to = 98.45,
          .mouth = {.jawOpen = 0.7f, .mouthWide = 0.15f, .upperLipRaise = 0.15f}}});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-slim-mic-right",
                     liveRoomStageId,
                     blocking,
                     camera,
                     MicrophoneShot::look(1.05f))
} // namespace Avenger
