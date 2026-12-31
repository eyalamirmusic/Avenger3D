#include "Film/Takes/Pedal/PedalFloor.h"

// Shot 077: the red pedal large, and his bare right foot on the bypass. The
// lettering is upright because the picture is upside down: the lens is low on
// the pedal's far side, and up in the picture is down in the room.
namespace Avenger
{
namespace
{
constexpr auto shot = PedalFloor::Shot {.pedal = Props::PedalKind::Red,
                                        .isBarefoot = true,
                                        .hasSpareCable = true,
                                        .grain = 3.f};
constexpr auto pressed = 101.2;
constexpr auto released = 101.4;

// Solved from the pedal's front edge, lamps and knobs.
CameraPose camera(double)
{
    return {.eye = {-0.0124f, 0.2412f, -0.3485f},
            .target = {-0.0108f, 0.0235f, 0.0997f},
            .roll = 180.4f,
            .fieldOfView = 16.8f};
}

void blocking(double filmTime, StagePose& pose)
{
    PedalFloor::useFloor(pose, shot);
    auto off = PedalFloor::offAt({{100.52, {-0.06f, 0.14f, 0.2f}},
                                  {100.70, {-0.03f, 0.075f, 0.1f}},
                                  {100.85, {-0.03f, 0.045f, 0.065f}},
                                  {101.04, {-0.02f, 0.03f, 0.045f}},
                                  {pressed, {}},
                                  {released, {}},
                                  {101.55, {0.f, 0.02f, 0.03f}}},
                                 filmTime);
    PedalFloor::placeStep(pose,
                          shot,
                          {.hips = {-0.3f, 0.6f, 0.8f},
                           .yaw = 160.f,
                           .side = Characters::Side::Right,
                           .otherFoot = {-0.55f, 0.f, 0.45f}},
                          {.off = off, .yaw = 126.f});

    auto isDown = filmTime >= pressed && filmTime < released;
    PedalFloor::press(pose, shot, isDown ? 1.f : 0.f, filmTime < pressed);
    PedalFloor::lightFrom(pose, {-0.45f, 1.45f, 0.2f}, 0.7f, {1.f, 0.9f, 0.72f}, 0.15f);
}
} // namespace

AVENGER_TAKE_BLOCKED("pedal/red-from-player-barefoot",
                     PedalFloor::stageId,
                     blocking,
                     camera,
                     PedalFloor::look(0.9f))
} // namespace Avenger
