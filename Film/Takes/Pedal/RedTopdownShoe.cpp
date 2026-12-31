#include "Film/Takes/Pedal/PedalFloor.h"

// Shot 009: from over the pedal's far side, towards the player: his shoe comes
// down on the bypass and is off again within a third of a second.
namespace Avenger
{
namespace
{
constexpr auto shot =
    PedalFloor::Shot {.pedal = Props::PedalKind::Red, .grain = 35.f};
constexpr auto pressed = 16.54;
constexpr auto released = 16.58;

// Solved from the pedal's corners, lamps and knobs. It sinks in the frame while
// the shoe is on it.
CameraPose camera(double filmTime)
{
    auto rise = PedalFloor::offAt({{16.48, {}},
                                   {16.56, {0.f, 0.0062f, 0.f}},
                                   {16.70, {0.f, 0.0103f, 0.f}}},
                                  filmTime)
                    .y;

    // Up in the picture is mostly away from the lens's side of the pedal.
    return {.eye = {0.0255f, 0.6827f, -0.0971f},
            .target = Vec3 {0.0683f, 0.2005f, 0.0279f} + Vec3 {0.05f, 0.15f, 0.85f} * rise,
            .roll = 25.7f,
            .fieldOfView = 26.f};
}

void blocking(double filmTime, StagePose& pose)
{
    PedalFloor::useFloor(pose, shot);
    auto off = PedalFloor::offAt({{16.40, {-0.015f, 0.075f, 0.055f}},
                                  {16.48, {-0.004f, 0.022f, 0.012f}},
                                  {pressed, {}},
                                  {released, {}},
                                  {16.62, {-0.004f, 0.022f, 0.016f}},
                                  {16.70, {-0.02f, 0.08f, 0.075f}},
                                  {16.80, {-0.02f, 0.12f, 0.16f}}},
                                 filmTime);
    PedalFloor::placeStep(pose, shot, {}, {.off = off, .yaw = 222.f});

    auto isDown = filmTime >= pressed && filmTime < released;
    PedalFloor::press(pose, shot, isDown ? 1.f : 0.f, filmTime < pressed);
    PedalFloor::lightFrom(pose, {-0.9f, 1.5f, 0.35f}, 1.f, {0.86f, 0.96f, 1.1f}, 0.8f);
}

// Greyer than the other two shots.
Look look()
{
    auto look = PedalFloor::look(0.78f);
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.5f;
    look.grade.tint = {0.97f, 1.f, 1.05f};
    look.grade.lift = {0.02f, 0.02f, 0.025f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("pedal/red-topdown-shoe",
                     PedalFloor::stageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
