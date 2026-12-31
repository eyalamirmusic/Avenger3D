#include "Film/Takes/Guitarist/LiveRoomSunburst.h"

// Shot 053: close on the pickguard and both hands, strumming; foam at the right
// and a corner of the window over his fretting hand.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 98.9f,
                                        .rise = 19.f,
                                        .faceUp = 43.1f,
                                        .eye = {0.263f, 0.172f, -0.028f},
                                        .heading = -90.f,
                                        .down = 10.f,
                                        .fieldOfView = 38.f,
                                        .forward = 10.f,
                                        .lean = 6.f,
                                        .sunk = -0.06f};

// By the window, low enough for its ledge to be in the picture: he stands on a
// floor below the room's, as his legs are not seen.
constexpr auto origin = Vec3 {4.68f, 0.8f, -3.5f};
constexpr auto floorHeight = -0.22f;

const SeatedGuitarist& held()
{
    static const auto player = standWithGuitar(shot, origin, floorHeight);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

void blocking(double filmTime, StagePose& pose)
{
    playSunburst(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::Chords,
                           .fret = 11.f,
                           .wander = 0.f,
                           .energy = 0.6f,
                           .fill = 1.f},
                  .rock = 0.3f},
                 0.05f);
    lightSunburst(pose, held(), {0.8f, 0.65f, 0.2f}, 0.1f);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/sunburst-body-close", liveRoomStageId, blocking, camera, sunburstLook(1.2f, 2.8f))
} // namespace Avenger
