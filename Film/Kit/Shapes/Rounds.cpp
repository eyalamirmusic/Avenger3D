#include "Film/Kit/Shapes/Rounds.h"

#include "Film/Kit/Shapes/Detail/MeshBuilder.h"
#include "Film/Kit/Shapes/Lathe.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;
}

Primitive capsule(float radius, float length, float topRadius, int segments)
{
    auto top = topRadius < 0.f ? radius : topRadius;
    length = std::max(length, 1e-6f);

    // The angle at which the straight side touches both balls.
    auto lean = std::asin(std::clamp((radius - top) / length, -1.f, 1.f));
    auto steps = std::max(segments / 4, 2);
    auto profile = Vector<ProfilePoint> {};

    auto addArc = [&](float size, float height, float from, float to)
    {
        for (int i = 0; i <= steps; ++i)
        {
            auto angle = from
                         + (to - from) * static_cast<float>(i)
                               / static_cast<float>(steps);
            auto isPole = std::abs(std::abs(angle) - 0.5f * pi) < 1e-5f;
            profile.add({isPole ? 0.f : size * std::cos(angle),
                         height + size * std::sin(angle),
                         Corner::Smooth});
        }
    };

    addArc(radius, 0.f, -0.5f * pi, lean);
    addArc(top, length, lean, 0.5f * pi);
    return lathe(profile, {.segments = segments});
}

Primitive cone(float radius, float height, const RoundSettings& settings)
{
    return frustum(radius, 0.f, height, settings);
}

Primitive frustum(float radius,
                  float topRadius,
                  float height,
                  const RoundSettings& settings)
{
    auto profile = Vector<ProfilePoint> {{radius, 0.f}, {topRadius, height}};

    if (!settings.open)
    {
        if (radius > 0.f)
            profile.insert(0, {0.f, 0.f});

        if (topRadius > 0.f)
            profile.add({0.f, height});
    }

    return lathe(profile, {.segments = settings.segments, .edge = settings.edge});
}

Primitive
    tube(float radius, float wall, float height, const RoundSettings& settings)
{
    auto inner = std::max(radius - wall, 1e-5f);

    if (settings.open)
        return merged(
            {lathe({{radius, 0.f}, {radius, height}},
                   {.segments = settings.segments}),
             lathe({{inner, height}, {inner, 0.f}},
                   {.segments = settings.segments})});

    return lathe(
        {{inner, 0.f}, {radius, 0.f}, {radius, height}, {inner, height}},
        {.segments = settings.segments, .closed = true, .edge = settings.edge});
}

Primitive disc(float radius, int segments)
{
    return mapPlanar(lathe({{radius, 0.f}, {0.f, 0.f}}, {.segments = segments}),
                     {0.f, 1.f, 0.f});
}

Primitive ring(float radius, float innerRadius, int segments)
{
    return mapPlanar(
        lathe({{radius, 0.f}, {innerRadius, 0.f}}, {.segments = segments}),
        {0.f, 1.f, 0.f});
}

Primitive torus(float radius, float tubeRadius, const TorusSettings& settings)
{
    auto around = std::max(settings.around, 3);
    auto profile = Vector<ProfilePoint> {};

    // From the inside, where the texture's seam is least seen.
    for (int i = 0; i < around; ++i)
    {
        auto angle =
            pi + 2.f * pi * static_cast<float>(i) / static_cast<float>(around);
        profile.add({radius + tubeRadius * std::cos(angle),
                     tubeRadius * std::sin(angle),
                     Corner::Smooth});
    }

    return lathe(profile,
                 {.segments = settings.segments,
                  .sweepDegrees = settings.sweepDegrees,
                  .startDegrees = settings.startDegrees,
                  .closed = true});
}
} // namespace Avenger::Shapes
