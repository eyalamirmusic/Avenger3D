#pragma once

#include "Film/Characters/Head.h"
#include "Film/Kit/Materials/FloatImage.h"

#include <functional>

// The skin of a sculpted head: uneven colour, shine by region, and relief of its
// own instead of the kit's tiled pores.
namespace Avenger::Characters
{
// One point of it. Colour is linear, height in metres.
struct SkinDetail
{
    Vec3 colour;
    float roughness = 0.5f;
    float occlusion = 1.f;
    float height = 0.f;

    // A film of water on lips and the lids' edges, of oil on nose and forehead.
    float wetness = 0.f;

    // The share of the light that comes through from behind: ears, nostrils.
    float through = 0.f;
};

// `place` is the surface's point at the spot.
SkinDetail skinDetailAt(const HeadSurface& surface,
                        const HeadOptions& options,
                        const SkinSpot& spot,
                        const Vec3& place);

// Its material. The pictures are read at uv1, and spotAt() is the spot at a
// point of them; the relief leans on tangents that run with uv1's u.
MaterialHandle addDetailedSkin(StageBuilder& builder,
                               const HeadSurface& surface,
                               const HeadOptions& options,
                               const std::function<SkinSpot(const Vec2&)>& spotAt);
} // namespace Avenger::Characters
