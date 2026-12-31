#include "Film/Takes/Guitarist/LiveRoomSunburst.h"

// Shot 050: up at him from below the guitar, the blown-out window behind his
// back and the foam climbing to the ceiling.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 57.6f,
                                        .rise = 23.7f,
                                        .faceUp = 23.1f,
                                        .eye = {0.383f, -0.1f, 0.136f},
                                        .heading = -116.3f,
                                        .down = -41.6f,
                                        .roll = -10.8f,
                                        .fieldOfView = 46.f,
                                        .forward = 42.f,
                                        .lean = 9.f,
                                        .sunk = -0.105f};

// As far from the window as the size of its frame says.
constexpr auto origin = Vec3 {4.21f, 0.92f, -3.29f};

const SeatedGuitarist& held()
{
    static const auto player = standWithGuitar(shot, origin);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// Gentle picking by the neck, his eyes off to the right.
void blocking(double filmTime, StagePose& pose)
{
    playSunburst(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::Chords,
                           .fret = 5.f,
                           .wander = 0.5f,
                           .energy = 0.4f,
                           .fill = 1.f},
                  .look = Performance::GuitarLook::Point,
                  .lookPoint = origin + Vec3 {1.2f, 0.55f, -1.f},
                  .rock = 0.3f},
                 0.06f);
    lightSunburst(pose, held(), {1.1f, 0.5f, 0.3f}, 0.3f);
    pose.hide(liveRoomStage().amplifierCorner);
}

Look look()
{
    auto result = sunburstLook(1.5f, 7.f);
    result.grade.contrast = 1.06f;
    result.grade.saturation = 0.6f;
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/low-front-canted", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
