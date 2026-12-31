#include "Film/Takes/Guitarist/LiveRoomSunburst.h"

// Shots 070 and 071: chest to pickguard from the front, the neck coming towards
// the lens, the grey door and the dark red gig bag behind his left arm.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = -36.6f,
                                        .rise = 28.4f,
                                        .faceUp = 20.9f,
                                        .eye = {0.218f, 0.339f, 0.611f},
                                        .heading = 180.f,
                                        .down = 8.f,
                                        .fieldOfView = 38.f,
                                        .forward = 28.f,
                                        .lean = 4.f,
                                        .sunk = -0.2f};

// Where the door's edges and the foam beside it are in the picture.
constexpr auto origin = Vec3 {5.52f, 1.06f, -3.17f};

const SeatedGuitarist& held()
{
    static const auto player = standWithGuitar(shot, origin);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// A lead between the nut and the fifth fret.
void blocking(double filmTime, StagePose& pose)
{
    playSunburst(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::SingleNotes,
                           .fret = 3.f,
                           .wander = 1.f,
                           .energy = 0.6f,
                           .fill = 1.f},
                  .rock = 0.6f},
                 0.03f);
    lightSunburst(pose, held(), {-0.4f, 0.75f, 0.9f}, 0.6f);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/sunburst-torso-front", liveRoomStageId, blocking, camera, sunburstLook(1.3f))
} // namespace Avenger
