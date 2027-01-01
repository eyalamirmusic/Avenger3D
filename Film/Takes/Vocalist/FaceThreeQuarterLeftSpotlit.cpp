#include "Film/Takes/Vocalist/BoothShot.h"

// Shots 049 to 058: from his front left, behind the pop filter's rim, the bright
// window on the left. The dark oval around his face is the timeline's.
namespace Avenger
{
namespace
{
// By the window's north end.
constexpr auto mouth = Vec3 {4.6f, 1.45f, -4.48f};
constexpr auto facing = 46.f;

// The way the microphone and its filter stand.
constexpr auto microphoneFacing = 34.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = -90.f,
                                                 .fieldOfView = 34.f,
                                                 .point = mouth,
                                                 .pixel = {338.f, 348.f},
                                                 .depth = 0.335f});
    return made;
}

CameraPose camera(double)
{
    return view().camera();
}

// He moves between the shots, not while one is seen: nearer to the filter up to
// shot 052.
Vec3 mouthAt(double filmTime)
{
    if (filmTime < 67.7)
        return view().pixel(322.f, 358.f, 0.335f);

    if (filmTime < 73.24)
        return view().pixel(358.f, 354.f, 0.335f);

    return view().pixel(362.f, 334.f, 0.335f);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = BoothShot::placeSinger(
        pose, room, {.mouth = mouthAt(filmTime), .headingDegrees = facing});
    lightSinger(pose, room, singer.mouth, turnY(45.f) * Vec3 {0.f, 0.f, 1.f}, 0.9f);

    BoothShot::placeMicrophoneAndFilter(pose,
                                        room.microphones.darkUpright,
                                        view(),
                                        {.capsule = view().pixel(118.f, 520.f, 0.2f),
                                         .away = turnY(microphoneFacing)
                                                 * Vec3 {0.f, 0.f, 1.f},
                                         .lean = 14.f,
                                         .filter = {148.f, 578.f},
                                         .filterDepth = 0.24f,
                                         .off = 18.f,
                                         .towards = 135.f,
                                         .filterScale = 1.205f});

    pose.hide(room.microphones.darkUpright.parts.microphone.filterClamp);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.006f};
    how.movement = 0.5f;
    how.manner.look = singer.mouth + turnY(facing + 18.f) * Vec3 {0.f, 0.05f, 1.5f};
    how.manner.stare = 0.3f;

    // Shots 056 and 057: down to the microphone.
    auto down = Performance::SingerManner {
        .look = singer.mouth + turnY(facing + 10.f) * Vec3 {0.f, -0.2f, 1.f},
        .eyesShut = 0.65f};
    how.moments.add({.from = 71.2, .to = 73.24, .ease = 0.3, .manner = down});
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shots 049 to 052: round, the lips over the teeth.
    auto isRound = filmTime < 66.0;
    MouthFit::fit(sung.face,
                  filmTime,
                  {.least = isRound ? 0.35f : 0.f,
                   .round = isRound ? 0.5f : 0.f,
                   .wide = isRound ? 0.f : 0.6f,
                   .lips = isRound ? 0.2f : 0.6f});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = BoothShot::look(LiveRoomUse::Vocal, 0.72f);
    look.grade.tint = {1.03f, 0.97f, 0.92f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-three-quarter-left-spotlit",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
