#include "Film/Characters/CastHeads.h"
#include "Film/Characters/FacePose.h"
#include "Film/Characters/SkinDetail.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Characters;

namespace
{
SkinDetail skinAt(const HeadSurface& surface, float x, float height)
{
    auto spot = surface.spotAt(x, height);
    return skinDetailAt(surface, castHead(CastMember::Vocalist), spot, surface.point(spot));
}

// Round a spot, so that no pore or patch decides.
template <typename Read>
float meanAround(const HeadSurface& surface, float x, float height, Read read)
{
    auto sum = 0.f;

    for (int i = -4; i <= 4; ++i)
        for (int j = -4; j <= 4; ++j)
            sum += read(skinAt(surface,
                               x + 0.0008f * static_cast<float>(i),
                               height + 0.0008f * static_cast<float>(j)));

    return sum / 81.f;
}

const EACPModels::Material* skinOf(StageBuilder& builder)
{
    for (const auto& material: builder.getModel().materials)
        if (material.name.ends_with("Skin"))
            return &material;

    return nullptr;
}

auto ownMaps = test("Heads/onlyTheSculptedSkinHasReliefOfItsOwn") = []
{
    for (auto member: castMembers)
    {
        auto builder = StageBuilder {};
        auto options = castHead(member);
        auto start = std::chrono::steady_clock::now();
        addHead(builder, options);
        std::printf("%s: %f s\n",
                    castName(member),
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
        const auto* skin = skinOf(builder);
        check(skin != nullptr);

        if (skin == nullptr)
            continue;

        auto set = options.shape.sculpted ? 1 : 0;
        check(skin->normalTexture.textureIndex >= 0);
        check(skin->normalTexture.texCoord == set);
        check(skin->metallicRoughnessTexture.texCoord == set);
        check(skin->diffuseTransmission.has_value() == options.shape.sculpted);
    }
};

auto shines = test("Heads/noseShinesMoreThanTheJaw") = []
{
    auto surface = HeadSurface {castHead(CastMember::Vocalist).shape};
    auto roughness = [](const SkinDetail& skin) { return skin.roughness; };
    auto nose = meanAround(surface, 0.f, 0.028f, roughness);
    auto jaw = meanAround(surface, 0.050f, -0.015f, roughness);
    std::printf("roughness: nose %f, jaw %f\n", static_cast<double>(nose), static_cast<double>(jaw));
    check(nose < jaw - 0.08f);
};

// Up the cheek, the beard's shade must go in steps too small to see an edge.
auto fades = test("Heads/beardShadeHasNoEdge") = []
{
    auto surface = HeadSurface {castHead(CastMember::Vocalist).shape};
    auto shade = [](const SkinDetail& skin) { return luminance(skin.colour); };

    for (auto x: {-0.050f, 0.050f})
    {
        auto last = meanAround(surface, x, -0.030f, shade);

        for (auto height = -0.026f; height < 0.040f; height += 0.004f)
        {
            auto next = meanAround(surface, x, height, shade);
            check(std::abs(next - last) < 0.16f * std::max(next, last));
            last = next;
        }
    }
};

auto lidsRest = test("Heads/sculptedLidsRestLowerButOpenAndShut") = []
{
    check(restedLid(0.f) > 0.14f && restedLid(0.f) < 0.21f);
    check(std::abs(restedLid(1.f) - 1.f) < 1e-5f);
    check(std::abs(restedLid(-0.2f) + 0.2f) < 1e-5f);
    check(restedLid(0.12f) < 0.24f);

    for (auto lid = -0.4f; lid < 1.f; lid += 0.02f)
        check(restedLid(lid + 0.02f) >= restedLid(lid));
};
} // namespace
