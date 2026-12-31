#include "Film/Core/Take.h"

namespace Avenger
{
namespace
{
CameraPose wide(double)
{
    return {.eye = {0.f, 3.6f, 9.f}, .target = {0.f, 1.6f, 1.3f}, .fieldOfView = 34.f};
}

// Three of the nine steps, the middle one at this height and depth.
CameraPose closeTo(float height, float depth)
{
    return {.eye = {0.f, height + 0.75f, depth + 3.4f},
            .target = {0.f, height, depth},
            .fieldOfView = 31.f};
}

CameraPose woodAndCloth(double)
{
    return closeTo(3.13f, 0.34f);
}

CameraPose bodiesAndPlastics(double)
{
    return closeTo(1.87f, 1.36f);
}

CameraPose metalsAndGlass(double)
{
    return closeTo(0.61f, 2.38f);
}

Look still()
{
    auto look = Look {};
    look.tracedShadows = true;
    return look;
}
} // namespace

AVENGER_TAKE("kit/materials-wide", "kit/materials", wide, still())
AVENGER_TAKE("kit/materials-wood", "kit/materials", woodAndCloth, still())
AVENGER_TAKE("kit/materials-skin", "kit/materials", bodiesAndPlastics, still())
AVENGER_TAKE("kit/materials-metal", "kit/materials", metalsAndGlass, still())
} // namespace Avenger
