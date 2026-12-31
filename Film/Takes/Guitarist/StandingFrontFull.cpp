#include "Film/Takes/Guitarist/LiveRoomSunburst.h"

// Shots 076 and 077: all of him from the front beside the amplifier, the neck
// coming towards the lens, the red gig bag at the right edge.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = -67.f,
                                        .rise = 28.4f,
                                        .faceUp = 18.6f,
                                        .eye = {-0.043f, 0.292f, 1.786f},
                                        .heading = 179.2f,
                                        .down = 11.8f,
                                        .roll = -1.9f,
                                        .fieldOfView = 50.f,
                                        .forward = 48.f,
                                        .lean = 2.f,
                                        .aside = -0.09f,
                                        .sunk = -0.04f,
                                        .ahead = 0.08f};

constexpr auto origin = Vec3 {5.79f, 1.03f, -3.88f};

const SeatedGuitarist& held()
{
    static const auto player = standWithGuitar(shot, origin);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// Calm chords, his eyes on the lens now and then.
void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    playSunburst(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::Chords,
                           .fret = 5.f,
                           .wander = 1.f,
                           .energy = 0.5f,
                           .fill = 0.6f},
                  .look = Performance::GuitarLook::Point,
                  .lookPoint = origin + Vec3 {0.1f, -0.2f, 1.6f},
                  .rock = 0.6f},
                 0.04f);
    lightSunburst(pose, held(), {0.9f, 0.9f, 1.4f}, 0.6f);

    // Shaped to a neck that points further to his left, it would stand off his
    // back here.
    pose.hide(room.held.strap);

    // The amplifier was larger and nearer, and the sockets hung higher.
    pose.place(room.amplifierCorner, at({5.31f, 0.f, -4.75f}, {}, 1.15f));
    pose.shift(room.room.socketStrip, {0.f, 0.13f, 0.f});
}

Look look()
{
    auto result = sunburstLook(1.3f, 2.5f);
    result.grade.tint = {1.f, 1.f, 1.02f};
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/standing-front-full", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
