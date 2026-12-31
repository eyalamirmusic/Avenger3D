#include "Film/Core/Take.h"

namespace Avenger
{
namespace
{
CameraPose camera(double)
{
    return {.eye = {0.6f, 1.7f, 5.6f},
            .target = {0.f, 0.65f, 0.f},
            .fieldOfView = 37.f};
}
} // namespace

AVENGER_TAKE("placeholder/wide", "placeholder", camera, Look {})
} // namespace Avenger
