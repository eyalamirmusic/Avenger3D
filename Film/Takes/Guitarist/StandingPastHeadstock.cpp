#include "Film/Takes/Guitarist/StandingGuitar.h"

// Shot 078: past the headstock down the neck to his chest, the water cooler on
// the left and the foam on the right.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 28.4f,
                                        .rise = 25.8f,
                                        .faceUp = 13.6f,
                                        .eye = {0.664f, 0.307f, -0.191f},
                                        .heading = -94.f,
                                        .down = 0.6f,
                                        .roll = -0.6f,
                                        .fieldOfView = 38.f,
                                        .forward = 45.f,
                                        .lean = 1.f,
                                        .aside = -0.05f,
                                        .ahead = 0.12f};

constexpr auto origin = Vec3 {0.984f, 0.921f, -0.609f};

const SeatedGuitarist& held()
{
    static const auto player = standWithRedBrown(shot, origin);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// A hard riff on the lowest frets.
void blocking(double filmTime, StagePose& pose)
{
    playStanding(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::Muted,
                           .fret = 2.f,
                           .wander = 0.5f,
                           .energy = 1.f,
                           .fill = 1.f},
                  .rock = 0.5f});
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/standing-past-headstock", controlRoomStageId, blocking, camera, sofaGuitarLook(0.85f, 0.75f))
} // namespace Avenger
