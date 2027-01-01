#include "Film/Takes/Vocalist/FittedShot.h"

// Shot 128: from below and further back, all four glasses of his shirt, the whole
// shock mount, and the window on both sides of him.
namespace Avenger
{
namespace
{
// Solved from the window's upper edge and its far end.
constexpr auto lens = WindowShot::Lens {.eye = {5.286f, 1.283f, -3.601f},
                                        .heading = -82.9f,
                                        .pitch = 25.8f,
                                        .roll = -9.5f,
                                        .fieldOfView = 57.5f};

CameraPose camera(double)
{
    return lens.camera(0.1f);
}

// The footage has the window on both sides of him, wider than the set's: the wall
// is drawn out from the window's far end.
void widenWindow(StagePose& pose, const LiveRoomStage& room)
{
    constexpr auto longer = 1.4f;
    constexpr auto farEnd = -4.2f;
    auto wall = pose.rest(room.room.west);
    wall.scale.x *= longer;
    wall.translation.z = farEnd + (wall.translation.z - farEnd) * longer;
    pose.place(room.room.west, wall);
}

void blocking(double filmTime, StagePose& pose)
{
    using namespace Characters;
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::VocalBacklit);
    widenWindow(pose, room);

    auto singer = FittedShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(439.f, 170.f, 0.5f),
                                           .turn = 4.f,
                                           .lean = 28.f,
                                           .outfit = "navy"});

    // From the left, past the microphone and the filter.
    FittedShot::lightFromLow(pose, room, lens, singer.mouth, {-0.7f, 0.25f, 0.7f}, 0.32f);

    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverSlung,
        {.capsule = lens.pixel(515.f, 255.f, 0.335f),
         .head = right * -0.68f - up * 0.57f - forward * 0.45f,
         .front = up * 0.5f - forward * 0.85f,
         .standHeading = lens.heading + 180.f + 30.f,
         .filter = lens.pixel(495.f, 259.f, 0.37f),
         .filterNormal = lens.normalAt(495.f, 259.f, 22.f, -20.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.01f};
    how.manner.look = lens.eye;
    how.manner.chinUp = 9.f;
    how.manner.tilt = -8.f;
    how.manner.frown = 0.3f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);
    MouthFit::fit(sung.face,
                  filmTime,
                  {.wide = 0.5f},
                  {{.from = 167.75, .to = 168.05, .mouth = MouthFit::shout(1.1f)}});

    // His left hand at the stand, only its fingers in the frame.
    auto wrist = lens.pixel(862.f, 340.f, 0.46f);
    sung.hand(Side::Left) = openHand(0.6f);
    holdAt(room.performers.singer,
           sung,
           Side::Left,
           at(wrist, handTurn(up - right * 0.25f, right * -0.8f - forward * 0.5f)),
           {},
           {.elbowHint = wrist - up * 0.6f + right * 0.1f, .collar = 0.3f});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/low-front-navy-wide",
                     liveRoomStageId,
                     blocking,
                     camera,
                     FittedShot::lowLook(2.1f))
} // namespace Avenger
