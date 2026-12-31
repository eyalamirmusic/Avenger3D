#include "Film/Takes/Guitarist/LiveRoomSunburst.h"

// Shots 055 to 057: the neck running away to the right, behind it the window's
// white frame, the coiled cable, the ribbed panel and the box of jacks.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 116.9f,
                                        .rise = 15.1f,
                                        .faceUp = 27.7f,
                                        .eye = {0.297f, 0.145f, -0.09f},
                                        .heading = -90.f,
                                        .down = 0.f,
                                        .fieldOfView = 42.f,
                                        .forward = 5.f,
                                        .lean = 4.f,
                                        .aside = 0.1f,
                                        .sunk = -0.08f};

// The camera is as far from the wall as what hangs there says, and as high as
// the box of jacks says. That is higher than he holds it: the floor comes along.
constexpr auto origin = Vec3 {5.45f, 1.2f, -4.11f};
constexpr auto floorHeight = 0.16f;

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
                           .fret = 1.f,
                           .wander = 0.5f,
                           .energy = 0.4f,
                           .fill = 1.f},
                  .rock = 0.3f},
                 0.05f);
    lightSunburst(pose, held(), {0.85f, 0.75f, -0.1f}, 0.4f);

    const auto& room = liveRoomStage();
    pose.hide(room.amplifierCorner);

    // From behind his sleeve to between the guitar's horn and the neck.
    pose.shift(room.room.windowCable, {0.f, 0.f, -0.17f});
}

Look look()
{
    auto result = sunburstLook(1.6f, 5.5f);
    result.grade.tint = {1.f, 1.f, 0.98f};
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/sunburst-front-by-door", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
