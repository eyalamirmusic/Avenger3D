#include "Film/Core/Take.h"
#include "Film/Scene/PlaceholderStage.h"

#include <cmath>

namespace Avenger
{
namespace
{
// The same for both, so that only the blocking tells them apart.
CameraPose camera(double)
{
    return {.eye = {0.6f, 1.7f, 5.6f},
            .target = {0.f, 0.65f, 0.f},
            .fieldOfView = 37.f};
}

// The totem alone, in front on the left, rocking.
void totemAlone(double filmTime, StagePose& pose)
{
    const auto& parts = placeholderStage();
    auto lean = 12.f * static_cast<float>(std::sin(filmTime * 5.0));
    pose.hide(parts.lamp);
    pose.place(parts.totem, at({-0.5f, 0.f, 2.f}, turnZ(lean)));
}

// The lamp alone, in front on the right.
void lampAlone(double, StagePose& pose)
{
    const auto& parts = placeholderStage();
    pose.hide(parts.totem);
    pose.place(parts.lamp, at({1.1f, 0.f, 1.8f}));
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "placeholder/totem-alone", placeholderStageId, totemAlone, camera, Look {})
AVENGER_TAKE_BLOCKED(
    "placeholder/lamp-alone", placeholderStageId, lampAlone, camera, Look {})
} // namespace Avenger
