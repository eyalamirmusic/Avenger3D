#include "Film/Takes/Pedal/PedalFloor.h"

// Shot 042: the blue pedal from right above, aslant, and the same shoe.
namespace Avenger
{
namespace
{
constexpr auto shot =
    PedalFloor::Shot {.pedal = Props::PedalKind::Blue, .grain = 60.f};
constexpr auto pressed = 51.55;
constexpr auto released = 51.9;

// Solved from the pedal's corners, lamps and knobs.
CameraPose camera(double)
{
    return {.eye = {0.0592f, 0.5472f, -0.094f},
            .target = {0.0301f, 0.0643f, 0.0324f},
            .roll = 104.7f,
            .fieldOfView = 31.9f};
}

void blocking(double filmTime, StagePose& pose)
{
    PedalFloor::useFloor(pose, shot);
    auto off = PedalFloor::offAt({{51.08, {0.033f, 0.05f, 0.112f}},
                                  {51.20, {0.028f, 0.04f, 0.085f}},
                                  {51.35, {0.015f, 0.018f, 0.03f}},
                                  {pressed, {-0.007f, 0.f, 0.f}},
                                  {released, {-0.007f, 0.f, 0.f}},
                                  {52.05, {0.02f, 0.025f, 0.045f}},
                                  {52.30, {0.05f, 0.07f, 0.22f}}},
                                 filmTime);
    PedalFloor::placeStep(pose,
                          shot,
                          {.hips = {0.14f, 0.55f, 0.9f}, .otherFoot = {0.5f, 0.f, 0.5f}},
                          {.off = off, .yaw = 186.f});

    auto isDown = filmTime >= pressed && filmTime < released;
    PedalFloor::press(pose, shot, isDown ? 1.f : 0.f, filmTime < pressed);
    PedalFloor::lightFrom(pose, {-0.5f, 1.5f, -0.8f}, 1.f, {1.f, 0.98f, 0.95f}, 0.7f);
}

// The footage's blue is nearly grey.
Look look()
{
    auto look = PedalFloor::look(0.9f);
    look.grade.saturation = 0.52f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "pedal/blue-topdown-shoe", PedalFloor::stageId, blocking, camera, look())
} // namespace Avenger
