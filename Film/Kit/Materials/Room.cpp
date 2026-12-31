#include "Film/Kit/Materials/Room.h"

#include "Film/Kit/Materials/Noise.h"

namespace Avenger::Materials
{
using Noise::cellsOf;

Material acousticFoam(StageBuilder& builder, const Vec3& colour)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.2f, 0.2f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto pores = Noise::cellular(uv, cellsOf(size, 0.0015f), 111);
        auto hole = smoothStep(0.52f, 0.15f, pores.nearest) * (0.4f + 0.6f * pores.id);
        auto dust = Noise::fractal(uv, cellsOf(size, 0.05f), 4, 112);

        auto texel = SurfaceTexel {};
        texel.colour =
            Vec3 {1.f, 1.f, 1.f} * ((1.f - 0.75f * hole) * (1.f + 0.3f * dust));
        texel.roughness = 0.97f;
        texel.occlusion = 1.f - 0.6f * hole;
        texel.height = -0.0005f * hole + 0.0004f * dust;
        return texel;
    };

    auto material = dielectric("AcousticFoam", colour, 0.97f);
    setTextures(material, surfaceTextures(builder, "foam/", recipe));
    material.baseColourFactor = tint(colour);

    // Light that enters the pores hardly comes back as a highlight.
    material.specular = EACPModels::SpecularLayer {.factor = 0.4f};
    return material;
}

Material carpet(StageBuilder& builder, const Vec3& colour)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.5f, 0.5f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto bent = Noise::warp(uv, {0.004f, 0.004f}, cellsOf(size, 0.02f), 2, 121);
        auto loops = Noise::cellular(bent, cellsOf(size, 0.0032f), 122);
        auto loop = smoothStep(0.75f, 0.1f, loops.nearest);
        auto yarn = Noise::gradient(uv, cellsOf(size, 0.0012f), 123);
        auto trodden = Noise::fractal(uv, cellsOf(size, 0.15f), 3, 124);

        auto texel = SurfaceTexel {};
        auto shade = (0.6f + 0.4f * loop) * (0.7f + 0.6f * loops.id);
        texel.colour = Vec3 {1.f, 1.f, 1.f}
                       * (shade * (1.f + 0.3f * trodden) * (1.f + 0.45f * yarn));
        texel.roughness = 0.97f;
        texel.occlusion = 0.35f + 0.65f * loop;
        texel.height = 0.0011f * loop + 0.0004f * yarn;
        return texel;
    };

    auto material = dielectric("Carpet", colour, 0.97f);
    setTextures(material, surfaceTextures(builder, "carpet/", recipe));
    material.baseColourFactor = tint(colour);
    material.sheen = EACPModels::SheenLayer {.colourFactor = colour * 0.5f,
                                             .roughnessFactor = 0.8f};
    return material;
}

Material paintedWall(StageBuilder& builder,
                     const Vec3& colour,
                     float unevenness,
                     float roughness)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {1.5f, 1.5f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size, unevenness, roughness](const Vec2& uv)
    {
        auto waves = Noise::fractal(uv, cellsOf(size, 0.35f), 4, 131);
        auto stipple = Noise::fractal(uv, cellsOf(size, 0.007f), 2, 132);
        auto rolled = Noise::fractal(uv, cellsOf(size, Vec2 {0.22f, 0.7f}), 2, 133);
        auto grime = Noise::fractal(uv, cellsOf(size, 0.5f), 5, 134);

        auto texel = SurfaceTexel {};
        texel.colour = Vec3 {1.f, 1.f, 1.f}
                       + Vec3 {0.05f, 0.07f, 0.1f} * (unevenness * 1.6f * grime);
        texel.roughness =
            roughness + 0.12f * unevenness * rolled + 0.04f * unevenness * stipple;
        texel.occlusion = 1.f - 0.1f * unevenness * std::max(0.f, -stipple);
        texel.height = unevenness * (0.004f * waves + 0.0007f * stipple);
        return texel;
    };

    auto material = dielectric("PaintedWall", colour, roughness);
    setTextures(material,
                surfaceTextures(
                    builder, textureKey("plaster", unevenness, roughness), recipe));
    material.baseColourFactor = tint(colour);
    return material;
}

Material studioGrey(StageBuilder& builder)
{
    auto material = paintedWall(builder, {0.18f, 0.18f, 0.18f}, 0.15f, 0.7f);
    material.name = "StudioGrey";
    return material;
}
} // namespace Avenger::Materials
