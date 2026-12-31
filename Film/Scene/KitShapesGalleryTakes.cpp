#include "Film/Core/Take.h"

namespace Avenger
{
namespace
{
CameraPose wide(double)
{
    return {.eye = {0.f, 2.7f, 4.6f},
            .target = {0.f, 0.05f, 0.1f},
            .fieldOfView = 30.f};
}

// The front rows' left half, and the right half of the row at the back.
CameraPose solids(double)
{
    return {.eye = {-0.9f, 1.15f, 2.9f},
            .target = {-1.15f, 0.1f, 0.6f},
            .fieldOfView = 36.f};
}

CameraPose organic(double)
{
    return {.eye = {0.95f, 1.35f, 0.35f},
            .target = {1.2f, 0.12f, -1.15f},
            .fieldOfView = 38.f};
}
} // namespace

AVENGER_TAKE("kit/shapes-wide", "kit/shapes", wide, Look {})
AVENGER_TAKE("kit/shapes-solids", "kit/shapes", solids, Look {})
AVENGER_TAKE("kit/shapes-organic", "kit/shapes", organic, Look {})
} // namespace Avenger
