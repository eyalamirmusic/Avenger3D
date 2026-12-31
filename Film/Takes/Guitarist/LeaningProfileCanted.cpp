#include "Film/Takes/Guitarist/StandingGuitar.h"

// Shot 083: bent over the guitar before the entrance door, the camera leaning
// over to its left.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = -120.2f,
                                        .rise = 18.f,
                                        .faceUp = 19.7f,
                                        .eye = {-0.312f, 0.39f, -0.699f},
                                        .heading = 23.6f,
                                        .down = 2.2f,
                                        .roll = -25.9f,
                                        .fieldOfView = 45.f,
                                        .forward = 45.f,
                                        .lean = 20.f,
                                        .aside = -0.15f,
                                        .sunk = -0.02f,
                                        .ahead = 0.06f};

// Between where the door's width and where the shelf's place put it, and as low
// as the bar across the door says: the floor goes down with it.
constexpr auto origin = Vec3 {2.818f, 0.664f, -1.25f};
constexpr auto floorHeight = -0.32f;

const SeatedGuitarist& held()
{
    static const auto player = standWithRedBrown(shot, origin, floorHeight);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// Hard and fast around the fifth fret, half a smile.
void blocking(double filmTime, StagePose& pose)
{
    playStanding(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::SingleNotes,
                           .fret = 5.f,
                           .wander = 1.f,
                           .energy = 1.f,
                           .fill = 1.f},
                  .rock = 0.5f},
                 ControlRoomLights::General,
                 0.02f);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/leaning-profile-canted", controlRoomStageId, blocking, camera, sofaGuitarLook(1.f, 0.68f))
} // namespace Avenger
