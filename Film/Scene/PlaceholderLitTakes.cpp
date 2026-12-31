#include "Film/Core/Take.h"
#include "Film/Scene/PlaceholderStage.h"

#include <cmath>

namespace Avenger
{
namespace
{
// The same for all, so that only the light tells them apart.
CameraPose camera(double)
{
    return {.eye = {0.6f, 1.7f, 5.6f},
            .target = {0.f, 0.65f, 0.f},
            .fieldOfView = 37.f};
}

// The stage's own sun, and a magenta screen.
void sunLit(double, StagePose& pose)
{
    const auto& parts = placeholderStage();
    pose.show(parts.screen);
    pose.setGlow(parts.screenGlow, {1.f, 0.05f, 0.6f}, 2.5f);
}

// The other key light instead, from the other side, and the screen as built.
void sideLit(double, StagePose& pose)
{
    const auto& parts = placeholderStage();
    pose.show(parts.screen);
    pose.switchOff(parts.sun);
    pose.switchOn(parts.sideKey);
}

// Dusk, but for the light in the lamp, which is carried to and fro in front.
void lampLit(double filmTime, StagePose& pose)
{
    const auto& parts = placeholderStage();
    auto across = 1.7f * static_cast<float>(std::sin(filmTime * 1.5));
    pose.place(parts.lamp, at({across, 0.f, 1.9f}));
    pose.scaleLight(parts.sun, 0.05f);
    pose.switchOn(parts.lampLight);
}

// From the one light to the other and back, every half second.
void lightChange(double filmTime, StagePose& pose)
{
    auto isSecondHalf = std::fmod(filmTime, 1.0) >= 0.5;
    isSecondHalf ? sideLit(filmTime, pose) : sunLit(filmTime, pose);
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "placeholder/sun-lit", placeholderStageId, sunLit, camera, Look {})
AVENGER_TAKE_BLOCKED(
    "placeholder/side-lit", placeholderStageId, sideLit, camera, Look {})
AVENGER_TAKE_BLOCKED(
    "placeholder/lamp-lit", placeholderStageId, lampLit, camera, Look {})
AVENGER_TAKE_BLOCKED(
    "placeholder/light-change", placeholderStageId, lightChange, camera, Look {})
} // namespace Avenger
