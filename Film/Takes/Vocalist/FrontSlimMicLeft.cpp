#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Takes/Vocalist/MicrophoneShot.h"

// Shot 073: into the lens before the foam of the east wall, the slim microphone
// from the left edge and its pop filter before his right cheek.
namespace Avenger
{
namespace
{
// A seam of the foam is a fifth across the picture, and there is foam from edge
// to edge.
constexpr auto lens = MicrophoneShot::Lens {
    .eye = {5.7f, 1.5f, -2.76f}, .heading = 85.f, .pitch = -2.f, .fieldOfView = 48.f};

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = MicrophoneShot::placeSinger(
        pose,
        room,
        lens,
        {.mouth = lens.pixel(626.f, 318.f, 0.25f),
         .light = 0.4f,
         .lightTurn = 50.f});

    auto tip = lens.pixel(450.f, 300.f, 0.235f);
    auto end = lens.pixel(20.f, 385.f, 0.175f);
    MicrophoneShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.pencil,
        lens,
        {.capsule = tip,
         .away = end - tip,
         .filter = lens.pixel(412.f, 288.f, 0.272f),
         .filterNormal = lens.normalAt(412.f, 288.f, 56.f, 191.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.006f};
    how.movement = 0.6f;
    how.manner.look = lens.eye;
    how.manner.tilt = -4.f;
    how.manner.frown = 0.3f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Quiet, his lips forward and apart, no wider than his nose and a bit.
    auto quiet = smoothStep(0.45f, 0.15f, sung.face.jawOpen);
    sung.face.jawOpen += 0.09f * quiet;
    sung.face.lowerLipDrop *= 1.f - quiet;
    sung.face.mouthWide *= 1.f - quiet;
    sung.face.mouthRound = std::max(sung.face.mouthRound, 0.15f * quiet);
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-slim-mic-left",
                     liveRoomStageId,
                     blocking,
                     camera,
                     MicrophoneShot::look(0.8f))
} // namespace Avenger
