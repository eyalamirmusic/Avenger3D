#include "Film/Core/StageLighting.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
using namespace EACPModels;

namespace
{
float brightest(const Vec3& colour)
{
    return std::max({colour.x, colour.y, colour.z});
}

// In candela, what a light of another kind would need to do as much. A sun is
// compared at three metres, about as far as lamps are from what they light.
Vec3 powerOf(const PunctualLight& light)
{
    constexpr auto sunAsCandela = 9.f;
    auto scale = light.type == LightType::Directional ? sunAsCandela : 1.f;
    return light.colour * (light.intensity * scale);
}

bool hasJumped(const PunctualLight& before, const PunctualLight& after)
{
    constexpr auto farthestStep = 0.5f;
    constexpr auto cosineOfWidestTurn = 0.966f; // 15 degrees

    auto hasPlace = before.type != LightType::Directional;
    auto hasDirection = before.type != LightType::Point;

    return (hasPlace && length(after.position - before.position) > farthestStep)
           || (hasDirection
               && dot(before.direction, after.direction) < cosineOfWidestTurn);
}

const PunctualLight* findLight(const StageLighting& lighting, int node)
{
    for (const auto& posed: lighting.lights)
        if (posed.node == node)
            return &posed.light;

    return nullptr;
}

float totalPower(const StageLighting& lighting)
{
    auto total = 0.f;

    for (const auto& posed: lighting.lights)
        total += brightest(powerOf(posed.light));

    return total;
}

float changeOf(const PunctualLight& before, const PunctualLight& after)
{
    auto from = powerOf(before);
    auto to = powerOf(after);

    if (hasJumped(before, after))
        return std::max(brightest(from), brightest(to));

    return std::max({std::abs(to.x - from.x),
                     std::abs(to.y - from.y),
                     std::abs(to.z - from.z)});
}

bool haveSameLightsOn(const StageLighting& a, const StageLighting& b)
{
    return std::ranges::equal(
        a.lights, b.lights, {}, &PosedLight::node, &PosedLight::node);
}
} // namespace

std::optional<Light> builtLightOf(const Model& model, int node)
{
    const auto& source = model.nodes[node];

    if (source.lightIndex >= 0 && source.lightIndex < model.lights.size())
        return model.lights[source.lightIndex];

    return rectLightFromNodeExtras(source.extras);
}

Vector<PunctualLight> punctualLights(const StageLighting& lighting)
{
    auto lights = Vector<PunctualLight> {};

    for (const auto& posed: lighting.lights)
        lights.add(posed.light);

    return lights;
}

bool isLightingCut(const StageLighting& before,
                   const StageLighting& after,
                   bool tracedShadows)
{
    constexpr auto shareOfTheLight = 1.f / 3.f;

    if (before.cue != after.cue)
        return true;

    if (tracedShadows && !haveSameLightsOn(before, after))
        return true;

    auto changed = 0.f;

    for (const auto& posed: before.lights)
    {
        const auto* now = findLight(after, posed.node);
        changed += now != nullptr ? changeOf(posed.light, *now)
                                  : brightest(powerOf(posed.light));
    }

    for (const auto& posed: after.lights)
        if (findLight(before, posed.node) == nullptr)
            changed += brightest(powerOf(posed.light));

    return changed > shareOfTheLight * std::max(totalPower(before), totalPower(after));
}
} // namespace Avenger
