#pragma once

#include "Film/Kit/Materials/SurfaceTextures.h"

// What rooms are lined with. Colours are linear and what the surface is on
// average.
namespace Avenger::Materials
{
inline constexpr auto foamCharcoal = Vec3 {0.028f, 0.029f, 0.032f};
inline constexpr auto foamGrey = Vec3 {0.13f, 0.135f, 0.145f};

// Open-cell foam, its pores 1.5 mm wide, 0.2 m. The pyramids and wedges are for
// the mesh to make.
Material acousticFoam(StageBuilder& builder, const Vec3& colour = foamCharcoal);

// Loop pile, 0.5 m.
Material carpet(StageBuilder& builder, const Vec3& colour = {0.06f, 0.06f, 0.065f});

// Roller-painted plaster, 1.5 m. `unevenness` 1 is an old hand-made wall; for
// a painted door or cupboard take 0.15 and a roughness of 0.45.
Material paintedWall(StageBuilder& builder,
                     const Vec3& colour = {0.72f, 0.66f, 0.54f},
                     float unevenness = 0.5f,
                     float roughness = 0.82f);

// A neutral backdrop, for stages that only test something.
Material studioGrey(StageBuilder& builder);
} // namespace Avenger::Materials
