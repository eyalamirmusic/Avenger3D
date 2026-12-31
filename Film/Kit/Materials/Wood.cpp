#include "Film/Kit/Materials/Wood.h"

#include "Film/Kit/Materials/Noise.h"

#include <cmath>
#include <limits>

namespace Avenger::Materials
{
namespace
{
using Noise::cellsOf;

// A species: its colours in the pale and the dark part of a year ring, and how
// strongly each feature shows, 0 to 1.
struct Species
{
    Vec3 light;
    Vec3 dark;
    float rings = 0.5f;
    float pores = 0.f;
    float figure = 0.3f;
};

Species speciesOf(WoodTone tone)
{
    switch (tone)
    {
        case WoodTone::Maple:
            return {{0.64f, 0.42f, 0.22f}, {0.44f, 0.24f, 0.1f}, 0.35f, 0.05f, 0.5f};
        case WoodTone::Birch:
            return {{0.68f, 0.5f, 0.31f}, {0.52f, 0.34f, 0.18f}, 0.4f, 0.08f, 0.4f};
        case WoodTone::Oak:
            return {{0.44f, 0.25f, 0.11f}, {0.2f, 0.095f, 0.036f}, 0.65f, 0.7f, 0.3f};
        case WoodTone::Walnut:
            return {{0.17f, 0.085f, 0.04f}, {0.045f, 0.02f, 0.01f}, 0.6f, 0.5f, 0.5f};
        case WoodTone::RedBrown:
            return {{0.15f, 0.036f, 0.015f}, {0.032f, 0.007f, 0.004f}, 0.6f, 0.4f, 0.4f};
    }

    return {};
}

// Boards sawn along the log: year rings as long, wandering, sharp-edged bands
// along u, with fibres and pores over them.
SurfaceTexel woodAt(const Vec2& uv, const Vec2& size, const Species& species)
{
    auto bend = Noise::fractal(uv, cellsOf(size, Vec2 {0.6f, 0.1f}), 3, 21, 0.4f);
    auto ripple = Noise::fractal(uv, cellsOf(size, Vec2 {0.12f, 0.012f}), 2, 22);
    auto ringCount = std::round(size.y / 0.014f);
    auto ring = uv.y * ringCount + 5.f * bend + 0.25f * ripple;
    ring -= std::floor(ring);

    // Pale growth darkens slowly, then ends sharply.
    auto late = ring * ring * smoothStep(1.f, 0.88f, ring);
    auto fibres = Noise::fractal(uv, cellsOf(size, Vec2 {0.09f, 0.0022f}), 2, 23, 0.7f);
    auto figure = Noise::fractal(uv, cellsOf(size, Vec2 {0.2f, 0.05f}), 3, 24);

    // Two texels wide at the least: a floor's texture is the coarser one.
    auto poreWidth = size.y > 0.6f ? 0.0019f : 0.0011f;
    auto pores = Noise::gradient(uv, cellsOf(size, Vec2 {0.02f, poreWidth}), 25);
    auto pore = species.pores * smoothStep(0.28f, 0.55f, pores) * (0.4f + 0.6f * late);

    auto darkness = 0.22f + species.rings * late + 0.3f * fibres
                    + species.figure * 0.8f * figure;

    auto texel = SurfaceTexel {};
    texel.colour =
        lerp(species.light, species.dark, std::clamp(darkness, 0.f, 1.f))
        * (1.f - 0.55f * pore);
    texel.roughness = 0.08f * late + 0.15f * pore + 0.06f * fibres;
    texel.occlusion = 1.f - 0.3f * pore;
    texel.height = -0.00012f * pore + 0.00002f * fibres;
    return texel;
}

SurfaceTexel floorboardAt(const Vec2& uv,
                          const Vec2& size,
                          const Species& species,
                          float wear)
{
    constexpr auto rows = 8;
    constexpr auto boardsInRow = 2;
    auto across = uv.y * static_cast<float>(rows);
    auto row = std::min(static_cast<int>(across), rows - 1);
    auto along = (uv.x + Noise::randomAt(row, 0, 31)) * static_cast<float>(boardsInRow);
    auto board = static_cast<int>(std::floor(along)) % boardsInRow;
    auto boardU = along - std::floor(along);
    auto boardV = across - static_cast<float>(row);

    // Each board is cut from another place of the same log.
    auto shift = Vec2 {Noise::randomAt(row, board, 32), Noise::randomAt(row, board, 33)};
    auto texel = woodAt(uv + shift, size, species);
    auto shade = Noise::randomAt(row, board, 34);
    auto warmth = Noise::randomAt(row, board, 35) - 0.5f;
    texel.colour = texel.colour * (0.78f + 0.44f * shade)
                   * Vec3 {1.f + 0.08f * warmth, 1.f, 1.f - 0.16f * warmth};

    // Metres to the nearest seam, and the rounded edge beside it.
    auto edgeV = std::min(boardV, 1.f - boardV) * size.y / static_cast<float>(rows);
    auto edgeU =
        std::min(boardU, 1.f - boardU) * size.x / static_cast<float>(boardsInRow);
    auto edge = std::min(edgeU, edgeV);
    auto seam = smoothStep(0.0018f, 0.0004f, edge);
    auto bevel = smoothStep(0.004f, 0.f, edge);

    auto scuffs = Noise::fractal(uv, cellsOf(size, 0.3f), 4, 36);
    auto scratches = Noise::gradient(uv, cellsOf(size, Vec2 {0.15f, 0.004f}), 37);
    auto worn = wear * smoothStep(-0.25f, 0.35f, scuffs);

    texel.colour = texel.colour * (1.f - 0.85f * seam) * (1.f + 0.12f * worn);
    texel.roughness += 0.27f + 0.28f * worn + 0.06f * wear * scratches + 0.4f * seam;
    texel.occlusion *= 1.f - 0.6f * seam;

    // Boards lie a little uneven, too.
    auto tilt = (Noise::randomAt(row, board, 38) - 0.5f) * (boardV - 0.5f);
    texel.height += -0.0006f * bevel + 0.0004f * tilt;
    return texel;
}

SurfaceTextures woodTextures(StageBuilder& builder, const WoodSettings& settings)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {1.f, 0.5f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.isTurned = settings.grain == Grain::AlongV;
    recipe.texel = [species = speciesOf(settings.tone),
                    size = recipe.size,
                    roughness = settings.roughness](const Vec2& uv)
    {
        auto texel = woodAt(uv, size, species);
        texel.roughness += roughness;
        return texel;
    };

    return surfaceTextures(
        builder,
        textureKey("wood", settings.tone, settings.grain, settings.roughness),
        recipe);
}

float distanceToSegment(const Vec2& point, const Vec2& from, const Vec2& to)
{
    auto along = to - from;
    auto squared = lengthSquared(along);
    auto t = squared > 0.f
                 ? std::clamp(dot(point - from, along) / squared, 0.f, 1.f)
                 : 0.f;
    return length(point - (from + along * t));
}

// Metres from a point to the outline, 0 outside it.
float depthInside(const Vec2& point, const EACPModels::Vector<Vec2>& outline)
{
    auto isInside = false;
    auto nearest = std::numeric_limits<float>::max();

    for (int i = 0; i < outline.size(); ++i)
    {
        const auto& a = outline[i];
        const auto& b = outline[(i + 1) % outline.size()];
        nearest = std::min(nearest, distanceToSegment(point, a, b));

        if ((a.y > point.y) != (b.y > point.y)
            && point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x)
            isInside = !isInside;
    }

    return isInside ? nearest : 0.f;
}

EACPModels::Vector<Vec2> ellipse(const Vec2& size)
{
    auto points = EACPModels::Vector<Vec2> {};

    for (int i = 0; i < 48; ++i)
    {
        auto angle = static_cast<float>(i) * 2.f * 3.14159265f / 48.f;
        points.add({std::cos(angle) * size.x * 0.5f, std::sin(angle) * size.y * 0.5f});
    }

    return points;
}

// The depth inside an outline all over a texture, coarse because it is smooth
// and slow to work out.
FloatImage depthMap(const EACPModels::Vector<Vec2>& outline, const Vec2& size)
{
    constexpr auto side = 129;
    auto depths = FloatImage {side, side};

    auto drawRow = [&](int y)
    {
        for (int x = 0; x < side; ++x)
        {
            auto uv = Vec2 {static_cast<float>(x), static_cast<float>(y)}
                      / static_cast<float>(side - 1);
            depths.at(x, y) = depthInside((uv - Vec2 {0.5f, 0.5f}) * size, outline);
        }
    };
    forEachRow(side, drawRow);
    return depths;
}

float sampleBetween(const FloatImage& image, const Vec2& uv)
{
    auto x = std::clamp(uv.x, 0.f, 1.f) * static_cast<float>(image.width - 1);
    auto y = std::clamp(uv.y, 0.f, 1.f) * static_cast<float>(image.height - 1);
    auto x0 = std::min(static_cast<int>(x), image.width - 2);
    auto y0 = std::min(static_cast<int>(y), image.height - 2);
    auto fx = x - static_cast<float>(x0);
    auto fy = y - static_cast<float>(y0);
    auto top = image.at(x0, y0) * (1.f - fx) + image.at(x0 + 1, y0) * fx;
    auto bottom = image.at(x0, y0 + 1) * (1.f - fx) + image.at(x0 + 1, y0 + 1) * fx;
    return top * (1.f - fy) + bottom * fy;
}
} // namespace

Material floorboards(StageBuilder& builder, const FloorboardSettings& settings)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {2.4f, 0.96f};
    recipe.width = 2048;
    recipe.height = 1024;
    recipe.isTurned = settings.grain == Grain::AlongV;
    recipe.texel = [species = speciesOf(settings.tone),
                    size = recipe.size,
                    wear = settings.wear](const Vec2& uv)
    { return floorboardAt(uv, size, species, wear); };

    auto material = dielectric("Floorboards", {1.f, 1.f, 1.f}, 0.5f);
    setTextures(
        material,
        surfaceTextures(
            builder,
            textureKey("floorboards", settings.tone, settings.wear, settings.grain),
            recipe));
    return material;
}

Material wood(StageBuilder& builder, const WoodSettings& settings)
{
    auto material = dielectric("Wood", settings.stain, settings.roughness);
    setTextures(material, woodTextures(builder, settings));
    return material;
}

Material lacqueredWood(StageBuilder& builder, const WoodSettings& settings)
{
    auto material = wood(builder, settings);
    material.name = "LacqueredWood";

    // The lacquer fills the pores.
    material.normalTexture = {};
    material.clearcoat = glossCoat(builder);
    return material;
}

Material amberLacquer(StageBuilder& builder, Grain grain)
{
    auto material = lacqueredWood(
        builder,
        {.tone = WoodTone::Maple, .grain = grain, .stain = {0.95f, 0.42f, 0.13f}});
    material.name = "AmberLacquer";
    return material;
}

Material pianoBlack(StageBuilder& builder)
{
    auto material = dielectric("PianoBlack", {0.006f, 0.006f, 0.007f}, 0.35f);
    material.clearcoat = glossCoat(builder, 0.03f);
    return material;
}

Material sunburstLacquer(StageBuilder& builder, const SunburstSettings& settings)
{
    auto outline = settings.outline.empty() ? ellipse(settings.size) : settings.outline;
    auto key = textureKey("sunburst",
                          settings.size.x,
                          settings.size.y,
                          settings.edgeWidth,
                          settings.centre,
                          settings.middle,
                          settings.edge,
                          settings.grain);

    for (const auto& point: outline)
        key += textureKey("", point.x, point.y);

    auto recipe = SurfaceRecipe {};
    recipe.size = settings.size;
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.edges = Edges::Clamp;
    recipe.hasNormal = false;

    auto burst = ColourRamp {{0.f, settings.edge},
                             {0.22f, settings.edge},
                             {0.62f, settings.middle},
                             {1.15f, settings.centre}};
    auto isAlongV = settings.grain == Grain::AlongV;
    recipe.texel = [burst,
                    isAlongV,
                    size = settings.size,
                    width = settings.edgeWidth,
                    depths = depthMap(outline, settings.size)](const Vec2& uv)
    {
        auto grainUv = isAlongV ? Vec2 {uv.y, uv.x} : uv;
        auto grainSize = isAlongV ? Vec2 {size.y, size.x} : size;
        auto texel = woodAt(grainUv, grainSize, speciesOf(WoodTone::Maple));
        auto figure = luminance(texel.colour) / 0.4f;

        // Sprayed by hand, so not quite even.
        auto spray = 0.12f * Noise::fractal(uv, {4, 4}, 2, 41);
        auto depth = sampleBetween(depths, uv) / width;
        texel.colour = burst.at(depth * (1.f + spray)) * (0.35f + 0.65f * figure);
        texel.roughness += 0.4f;
        return texel;
    };

    auto material = dielectric("Sunburst", {1.f, 1.f, 1.f}, 0.4f);
    setTextures(material, surfaceTextures(builder, key, recipe));
    material.clearcoat = glossCoat(builder);
    return material;
}
} // namespace Avenger::Materials
