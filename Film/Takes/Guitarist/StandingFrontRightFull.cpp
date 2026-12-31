#include "Film/Takes/Guitarist/StandingGuitar.h"

// Shots 059, 060 and 064: all of him from his right side before the sofa, the
// pillar and the crate at the right edge.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 120.f,
                                        .rise = 25.f,
                                        .faceUp = 13.8f,
                                        .eye = {1.41f, 0.205f, 0.62f},
                                        .heading = -109.6f,
                                        .down = 4.3f,
                                        .roll = 1.2f,
                                        .fieldOfView = 49.f,
                                        .forward = 15.f,
                                        .lean = 2.f,
                                        .ahead = -0.03f};

constexpr auto origin = Vec3 {1.56f, 0.944f, -2.62f};

const SeatedGuitarist& held()
{
    static const auto player = standWithRedBrown(shot, origin);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(origin);
}

// Strums and rocks from foot to foot.
void blocking(double filmTime, StagePose& pose)
{
    // The drum head shows on his right, the flight case at the sofa's end behind
    // his knee.
    const auto& stage = controlRoomStage();
    dressSofa(pose, stage, SofaDressing::GuitarSession);
    pose.shift(stage.sofaDressings[static_cast<std::size_t>(SofaDressing::GuitarSession)],
               {-0.45f, 0.f, 0.f});
    pose.place(stage.flightCase, at({1.4f, 0.002f, -0.08f}, turnY(75.f)));
    playStanding(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::Chords,
                           .fret = 2.f,
                           .wander = 1.f,
                           .energy = 0.7f,
                           .fill = 1.f},
                  .rock = 1.4f,
                  .footTap = 14.f},
                 ControlRoomLights::General,
                 0.03f);

    // He holds it nearly the way the strap was shaped: turned any further, its
    // end would come through the guitar.
    auto strap = stage.performers.standingStraps.redBrown;
    pose.place(strap, pose.rest(strap));
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/standing-front-right-full", controlRoomStageId, blocking, camera, sofaGuitarLook(0.95f, 0.78f))
} // namespace Avenger
