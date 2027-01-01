#include "Film/Kit/Materials/Body.h"

#include "Film/Kit/Materials/Noise.h"

#include <cmath>

namespace Avenger::Materials
{
using Noise::cellsOf;

namespace
{
// The mean roughness in the pores' picture. It is the same picture for every
// shine: the material's factor makes the difference.
constexpr auto poreRoughness = 0.7f;

constexpr auto poreSize = Vec2 {0.12f, 0.12f};
constexpr auto patchSize = Vec2 {0.35f, 0.35f};

SurfaceTexel poresAt(const Vec2& uv)
{
    constexpr auto size = poreSize;
    auto bent = Noise::warp(uv, {0.01f, 0.01f}, cellsOf(size, 0.006f), 2, 141);
    auto cells = Noise::cellular(bent, cellsOf(size, 0.0012f), 142);
    auto creases = Noise::cellular(bent, cellsOf(size, 0.0031f), 144);

    // 0.3 to 0.5 mm across, and not everywhere as deep.
    auto crowd = 0.65f + 0.35f * Noise::fractal(uv, cellsOf(size, 0.017f), 2, 145);
    auto radius = 0.17f + 0.1f * cells.id;
    auto pore = smoothStep(radius, 0.3f * radius, cells.nearest) * crowd;
    auto lines = 0.6f * smoothStep(0.16f, 0.f, cells.border())
                 + 0.4f * smoothStep(0.09f, 0.f, creases.border());
    auto oil = Noise::fractal(uv, cellsOf(size, 0.02f), 3, 143);
    auto grease = Noise::fractal(bent, cellsOf(size, 0.0045f), 3, 146, 0.6f);
    auto lumps = Noise::fractal(uv, cellsOf(size, 0.0028f), 2, 147);

    auto texel = SurfaceTexel {};
    texel.roughness = poreRoughness - 0.16f * oil - 0.16f * grease + 0.13f * lines
                      + 0.16f * pore;
    texel.occlusion = 1.f - 0.4f * pore - 0.1f * lines;
    texel.height = -0.000042f * pore - 0.000018f * lines + 0.00012f * oil
                   + 0.00003f * lumps;
    return texel;
}

SurfaceTextures poreTextures(StageBuilder& builder)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = poreSize;
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.hasColour = false;
    recipe.texel = poresAt;
    return surfaceTextures(builder, textureKey("pores"), recipe);
}

// Veins under thin skin: wandering lines, 1 in the middle of one, most of them
// fading out before they get anywhere.
float veinsAt(const Vec2& uv, const Vec2& size)
{
    auto bent = Noise::warp(uv, {0.05f, 0.05f}, cellsOf(size, 0.05f), 2, 155);
    auto field = Noise::gradient(bent, cellsOf(size, Vec2 {0.05f, 0.09f}), 156);
    auto shown = Noise::gradient(uv, cellsOf(size, 0.07f), 157);
    return smoothStep(0.055f, 0.f, std::abs(field)) * smoothStep(-0.05f, 0.3f, shown);
}

Vec3 patchesAt(const Vec2& uv, float variation)
{
    constexpr auto size = patchSize;
    auto bent = Noise::warp(uv, {0.04f, 0.04f}, cellsOf(size, 0.07f), 2, 151);
    auto blood = Noise::fractal(bent, cellsOf(size, 0.08f), 4, 152, 0.6f);
    auto tan = Noise::fractal(bent, cellsOf(size, 0.12f), 3, 153);
    auto spots = Noise::cellular(uv, cellsOf(size, 0.012f), 154);
    auto freckle = spots.id > 0.8f ? smoothStep(0.16f, 0.04f, spots.nearest) : 0.f;

    auto mottle = Noise::fractal(bent, cellsOf(size, 0.009f), 3, 158, 0.65f);
    auto veins = veinsAt(uv, size);

    // Blood takes away green and blue, sun a little of everything, and a
    // vein is greener and darker than what is round it.
    auto red = Vec3 {-0.02f, -0.26f, -0.3f} * (blood * variation);
    auto brown = Vec3 {-0.2f, -0.26f, -0.32f} * (tan * variation);
    auto small = Vec3 {-0.16f, -0.36f, -0.4f} * (mottle * variation);
    auto vein = Vec3 {-0.2f, -0.1f, -0.08f} * (veins * variation);
    auto spot = Vec3 {-0.2f, -0.32f, -0.4f} * (freckle * variation * 0.5f);
    return Vec3 {1.f, 1.f, 1.f} + red + brown + small + vein + spot;
}

SurfaceTextures patchTextures(StageBuilder& builder, float variation)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = patchSize;
    recipe.hasSurface = false;
    recipe.hasNormal = false;
    recipe.isTinted = true;
    recipe.texel = [variation](const Vec2& uv)
    {
        auto texel = SurfaceTexel {};
        texel.colour = patchesAt(uv, variation);
        return texel;
    };
    return surfaceTextures(builder, textureKey("skin-patches", variation), recipe);
}

struct Ringlet
{
    // 0 in the gaps, 1 on top.
    float depth = 0.f;

    // -1 to 1.
    float strands = 0.f;
};

// Corkscrews side by side, each a rope of strands that climbs across it, out
// of step with its neighbours.
Ringlet ringletAt(const Vec2& uv)
{
    constexpr auto locks = 11;
    constexpr auto turns = 16;
    auto across = uv.x * static_cast<float>(locks);
    auto lock = static_cast<int>(std::floor(across));
    auto inside = across - static_cast<float>(lock);
    lock = (lock % locks + locks) % locks;

    auto step = Noise::randomAt(lock, 0, 175);
    auto climb = uv.y * static_cast<float>(turns) + step + 0.8f * inside;
    auto coil = std::abs(std::sin(climb * 3.14159265f));
    auto side = std::sqrt(std::max(0.f, 4.f * inside * (1.f - inside)));

    auto along = Vec2 {uv.x, climb / static_cast<float>(turns)};
    auto result = Ringlet {};
    result.depth = side * (0.25f + 0.75f * std::sqrt(coil));
    result.strands = Noise::fractal(along, {locks * 2, turns * 10}, 2, 176, 1.f);
    return result;
}
} // namespace

Material skin(StageBuilder& builder, const SkinSettings& settings)
{
    auto material = dielectric("Skin", settings.tone, 0.5f);
    setTextures(material, poreTextures(builder));
    setTextures(material, patchTextures(builder, settings.variation));
    material.baseColourFactor = tint(settings.tone);
    material.roughnessFactor = (0.68f - 0.27f * settings.shine) / poreRoughness;
    material.ior = 1.42f;

    // The factor weakens the reflection from every side; the colour brings the
    // one from the front back.
    if (settings.grazing < 1.f)
    {
        auto share = std::max(settings.grazing, 0.05f);
        auto specular = EACPModels::SpecularLayer {};
        specular.factor = share;
        specular.colourFactor = Vec3 {1.f, 1.f, 1.f} / share;
        material.specular = specular;
    }

    // The renderer scatters no light under the surface. A soft warm glow where
    // the skin turns away stands in for it, as fine hairs do on a real cheek.
    auto glow = EACPModels::SheenLayer {};
    glow.colourFactor = settings.tone * Vec3 {0.26f, 0.2f, 0.16f};
    glow.roughnessFactor = 0.55f;
    material.sheen = glow;
    return material;
}

Material plainSkin(const Vec3& tone)
{
    auto material = dielectric("Skin", tone, 0.55f);
    material.ior = 1.45f;

    // Weaker than skin()'s: much of it looks like powder, or clay.
    auto glow = EACPModels::SheenLayer {};
    glow.colourFactor = tone * Vec3 {0.07f, 0.045f, 0.035f};
    glow.roughnessFactor = 0.5f;
    material.sheen = glow;
    return material;
}

SurfaceTexel skinTexel(const Vec2& metres, float variation)
{
    auto texel = poresAt({metres.x / poreSize.x, metres.y / poreSize.y});
    texel.colour =
        patchesAt({metres.x / patchSize.x, metres.y / patchSize.y}, variation);
    return texel;
}

Material lips(StageBuilder& builder, const Vec3& colour)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.03f, 0.03f};
    recipe.width = 256;
    recipe.height = 256;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto bent = Noise::warp(uv, {0.08f, 0.08f}, {4, 4}, 3, 161);
        auto folds = std::abs(
            Noise::fractal(bent, cellsOf(size, Vec2 {0.0022f, 0.015f}), 2, 162));
        auto depth = Noise::value(uv, cellsOf(size, 0.006f), 164);
        auto crack = smoothStep(0.14f, 0.f, folds) * depth;
        auto patches = Noise::fractal(uv, cellsOf(size, 0.01f), 2, 163);

        auto texel = SurfaceTexel {};
        texel.colour = Vec3 {1.f, 1.f - 0.15f * patches, 1.f - 0.12f * patches}
                       * (1.f - 0.22f * crack);
        texel.roughness = 0.36f + 0.18f * crack + 0.08f * patches;
        texel.occlusion = 1.f - 0.25f * crack;
        texel.height = -0.00009f * crack;
        return texel;
    };

    auto material = dielectric("Lips", colour, 0.4f);
    setTextures(material, surfaceTextures(builder, "lips/", recipe));
    material.baseColourFactor = tint(colour);
    return material;
}

Material hair(StageBuilder& builder, const HairSettings& settings)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.12f, 0.24f};
    recipe.width = 1024;
    recipe.height = settings.curl > 0.f ? 1024 : 512;
    recipe.isTinted = true;
    recipe.brightness = 0.45f;
    recipe.texel = [size = recipe.size, curl = settings.curl](const Vec2& uv)
    {
        auto bent = Noise::warp(
            uv, {0.02f + 0.06f * curl, 0.03f * curl}, cellsOf(size, 0.04f), 2, 172);
        auto locks = Noise::fractal(bent, cellsOf(size, Vec2 {0.007f, 0.12f}), 2, 173);
        auto strands =
            Noise::fractal(bent, cellsOf(size, Vec2 {0.0009f, 0.08f}), 2, 174, 0.8f);
        auto depth = smoothStep(-0.45f, 0.3f, locks);

        if (curl > 0.f)
        {
            auto ringlet = ringletAt(bent);
            depth += (ringlet.depth - depth) * curl;
            strands += (ringlet.strands - strands) * curl;
        }

        auto texel = SurfaceTexel {};
        auto shade =
            (0.35f + 0.65f * depth) * std::max(0.1f, 1.f + (1.4f + 0.8f * curl) * strands);
        texel.colour = Vec3 {1.f, 1.f, 1.f} * shade;
        texel.roughness = 0.42f + 0.18f * (1.f - depth) + 0.1f * strands;
        texel.occlusion = 0.35f + 0.65f * depth;
        texel.height =
            (0.0014f - 0.0005f * curl) * depth + (0.00012f + 0.0003f * curl) * strands;
        return texel;
    };

    auto material = dielectric("Hair", settings.colour, 0.45f);
    setTextures(
        material,
        surfaceTextures(builder, textureKey("hair", settings.curl), recipe));
    material.baseColourFactor = tint(settings.colour, recipe.brightness);

    // Strands spread their highlight into a band across them; ringlets, whose
    // strands run every way, much less.
    material.anisotropy =
        EACPModels::AnisotropyLayer {.strength = 0.7f - 0.5f * settings.curl};
    return material;
}
} // namespace Avenger::Materials
