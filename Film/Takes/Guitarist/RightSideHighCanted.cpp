#include "Film/Takes/Guitarist/LiveRoomSunburst.h"

// Shots 004 to 008: seated and bent over the guitar, from his right side with
// the camera far over on its side.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 8.2f,
                                        .rise = 16.2f,
                                        .faceUp = 14.8f,
                                        .eye = {-0.72f, -0.118f, 0.712f},
                                        .heading = 139.8f,
                                        .down = -11.2f,
                                        .roll = -35.1f,
                                        .fieldOfView = 48.f,
                                        .forward = 50.f,
                                        .lean = 36.f,
                                        .sunk = 0.035f};

constexpr auto origin = Vec3 {5.66f, 0.65f, -4.5f};

const SeatedGuitarist& held()
{
    static const auto player = sitWithSunburst(shot, origin);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// Fast and tight, low on the neck.
void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    playSunburst(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::SingleNotes,
                           .fret = 4.f,
                           .wander = 1.f,
                           .energy = 0.5f,
                           .fill = 1.f},
                  .rock = 0.2f},
                 0.04f);
    lightSunburst(pose, held(), {0.2f, 1.1f, 0.6f}, 0.6f);

    // Shaped to a standing player, it would hang in the air.
    pose.hide(room.held.strap);

    // Behind him, its panel in the picture's lower left.
    pose.place(room.amplifierCorner, at({5.8f, 0.f, -4.95f}, turnY(-47.f), 0.95f));
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/right-side-high-canted", liveRoomStageId, blocking, camera, sunburstLook(1.9f, 2.5f))
} // namespace Avenger
