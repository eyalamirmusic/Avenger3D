#include "Film/Takes/Guitarist/StandingGuitar.h"

// Shot 088: along the guitar from its end button, the piano and the flight case
// beyond the neck, the camera leaning over.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 112.8f,
                                        .rise = 13.3f,
                                        .faceUp = 16.7f,
                                        .eye = {0.498f, -0.091f, 0.637f},
                                        .heading = 218.6f,
                                        .down = -14.7f,
                                        .roll = -27.3f,
                                        .fieldOfView = 57.f,
                                        .forward = 10.f,
                                        .lean = 13.f,
                                        .aside = -0.05f};

constexpr auto origin = Vec3 {0.99f, 1.013f, -3.153f};

const SeatedGuitarist& held()
{
    static const auto player = standWithRedBrown(shot, origin);
    return player;
}

CameraPose camera(double)
{
    auto pose = shot.camera(origin);
    pose.handheld = 0.2f;
    return pose;
}

// Small fast strokes near the bridge.
void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    playStanding(filmTime,
                 pose,
                 held(),
                 {.part = {.style = Performance::GuitarStyle::SingleNotes,
                           .fret = 3.f,
                           .wander = 1.f,
                           .energy = 0.4f,
                           .fill = 1.f},
                  .rock = 0.4f},
                 ControlRoomLights::Window);
    pose.hide(stage.bench.root);
    pose.hide(stage.room.crate);
    pose.hide(stage.room.greenBasket);
    pose.show(stage.flightCaseOnPiano);
    pose.place(stage.flightCaseOnPiano, at({0.66f, 1.252f, -4.33f}, turnY(8.f), 0.85f));
}

Look look()
{
    // Milky with glare: the walls white, the shirt grey.
    auto result = controlRoomLook(ControlRoomLights::Window);
    result.exposure *= 1.55f;
    result.environmentIntensity *= 1.7f;
    result.grade.saturation *= 0.62f;
    result.grain = 0.02f;
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/standing-from-guitar-tail", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
