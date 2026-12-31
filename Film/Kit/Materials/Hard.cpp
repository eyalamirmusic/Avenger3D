#include "Film/Kit/Materials/Hard.h"

#include "Film/Kit/Materials/Fabric.h"
#include "Film/Kit/Materials/Noise.h"

#include <cmath>
#include <utility>

namespace Avenger::Materials
{
using EACPModels::AnisotropyLayer;
using Noise::cellsOf;

namespace
{
constexpr auto pi = 3.14159265f;

// A fine even bumpiness, `feature` metres wide and `depth` deep.
SurfaceTextures grainTextures(StageBuilder& builder,
                              float feature,
                              float depth,
                              float roughness)
{
    auto side = feature * 128.f;
    auto recipe = SurfaceRecipe {};
    recipe.size = {side, side};
    recipe.hasColour = false;
    recipe.texel = [feature, depth, roughness, size = recipe.size](const Vec2& uv)
    {
        auto bumps = Noise::fractal(uv, cellsOf(size, feature), 2, 181, 0.4f);
        auto handling = Noise::fractal(uv, {3, 3}, 4, 182);

        auto texel = SurfaceTexel {};
        texel.roughness = roughness + 0.14f * handling;
        texel.occlusion = 0.92f + 0.08f * bumps;
        texel.height = depth * bumps;
        return texel;
    };
    return surfaceTextures(
        builder, textureKey("grain", feature, depth, roughness), recipe);
}

// Fingerprints and wiping marks on something polished, 0.6 m.
SurfaceTextures smudgeTextures(StageBuilder& builder, float roughness, float metalness)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.6f, 0.6f};
    recipe.hasColour = false;
    recipe.hasNormal = false;
    recipe.texel = [roughness, metalness, size = recipe.size](const Vec2& uv)
    {
        auto smudges = Noise::fractal(uv, cellsOf(size, 0.09f), 5, 191, 0.6f);
        auto texel = SurfaceTexel {};
        // Metal shows every change of roughness, so it gets fainter ones.
        auto strength = metalness > 0.5f ? 0.02f : 0.07f;
        texel.roughness = roughness + strength * smoothStep(0.f, 0.5f, smudges);
        texel.metalness = metalness;
        return texel;
    };
    return surfaceTextures(
        builder, textureKey("smudges", roughness, metalness), recipe);
}

// How a lathe and a hammer leave bronze: grooves at a distance `radius` from the
// centre, and shallow dents wherever `dents` says.
SurfaceTexel bronzeAt(float grooves, float bands, float dents, float tarnish)
{
    auto pale = Vec3 {0.87f, 0.6f, 0.33f};
    auto brown = Vec3 {0.56f, 0.35f, 0.17f};
    auto darkness = std::clamp(0.35f + 0.45f * bands + 0.45f * tarnish, 0.f, 1.f);

    auto texel = SurfaceTexel {};
    texel.metalness = 1.f;
    texel.colour = lerp(pale, brown, darkness) * (0.88f + 0.3f * grooves);
    texel.roughness = 0.26f + 0.1f * bands + 0.08f * tarnish;
    texel.occlusion = 0.9f + 0.1f * grooves;
    texel.height = 0.00006f * grooves - 0.0004f * dents;
    return texel;
}

float dentOf(const Noise::Cellular& cell)
{
    return smoothStep(0.55f, 0.f, cell.nearest) * (0.3f + 0.7f * cell.id);
}

SurfaceRecipe lathedBronze()
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.3f, 0.1f};
    recipe.width = 512;
    recipe.height = 1024;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto grooves = Noise::fractal(uv, {1, 90}, 2, 201, 0.7f);
        auto bands = Noise::fractal(uv, {1, 6}, 3, 202);
        auto dents = dentOf(Noise::cellular(uv, cellsOf(size, 0.02f), 203));
        auto tarnish = Noise::fractal(uv, cellsOf(size, 0.05f), 4, 204);
        return bronzeAt(grooves, bands, dents, tarnish);
    };
    return recipe;
}

SurfaceRecipe planarBronze(float diameter)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {diameter, diameter};
    recipe.width = 2048;
    recipe.height = 2048;
    recipe.edges = Edges::Clamp;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto fromCentre = (uv - Vec2 {0.5f, 0.5f}) * size;
        auto radius = length(fromCentre);
        auto along = Vec2 {0.5f, radius / 0.25f};
        auto grooves = Noise::fractal(along, {1, 160}, 2, 201, 0.7f);
        auto bands = Noise::fractal(along, {1, 14}, 3, 202);
        auto dents = dentOf(Noise::cellular(uv, cellsOf(size, 0.02f), 203));
        auto tarnish = Noise::fractal(uv, cellsOf(size, 0.07f), 4, 204);
        return bronzeAt(grooves, bands, dents, tarnish);
    };
    return recipe;
}

// Directions away from the centre, for anisotropyTexture.
ImageData outwardDirections()
{
    constexpr auto side = 256;
    auto directions = ColourImage {side, side};

    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x)
        {
            auto out = Vec2 {static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f}
                       - Vec2 {side * 0.5f, side * 0.5f};
            out = out / length(out);
            directions.at(x, y) = {out.x, out.y, 1.f};
        }

    return packNormals(directions, "outward");
}
} // namespace

Material mattePlastic(StageBuilder& builder, const Vec3& colour)
{
    auto material = dielectric("MattePlastic", colour, 0.55f);
    setTextures(material, grainTextures(builder, 0.0008f, 0.00004f, 0.55f));
    return material;
}

Material glossyPlastic(StageBuilder& builder, const Vec3& colour)
{
    auto material = dielectric("GlossyPlastic", colour, 0.12f);
    setTextures(material, smudgeTextures(builder, 0.12f, 0.f));
    return material;
}

Material pianoKeyWhite(StageBuilder& builder)
{
    auto material = glossyPlastic(builder, {0.8f, 0.765f, 0.68f});
    material.name = "PianoKeyWhite";
    return material;
}

Material pianoKeyBlack(StageBuilder& builder)
{
    auto material = dielectric("PianoKeyBlack", {0.01f, 0.01f, 0.01f}, 0.28f);
    setTextures(material, smudgeTextures(builder, 0.28f, 0.f));
    return material;
}

Material rubber(StageBuilder& builder, const Vec3& colour)
{
    auto material = dielectric("Rubber", colour, 0.8f);
    setTextures(material, grainTextures(builder, 0.0016f, 0.00004f, 0.8f));
    return material;
}

Material softTouch(StageBuilder& builder, const Vec3& colour)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.08f, 0.08f};
    recipe.hasColour = false;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto bent = Noise::warp(uv, {0.02f, 0.02f}, {8, 8}, 2, 211);
        auto pebbles = Noise::cellular(bent, cellsOf(size, 0.0015f), 212);
        auto pebble = smoothStep(0.f, 0.35f, pebbles.border());
        auto puckers = Noise::fractal(uv, cellsOf(size, 0.025f), 3, 213);

        auto texel = SurfaceTexel {};
        texel.roughness = 0.62f + 0.12f * (1.f - pebble) + 0.1f * puckers;
        texel.occlusion = 0.75f + 0.25f * pebble;
        texel.height = 0.00006f * pebble + 0.0007f * puckers;
        return texel;
    };

    auto material = dielectric("SoftTouch", colour, 0.62f);
    setTextures(material, surfaceTextures(builder, "soft-touch/", recipe));
    material.sheen = EACPModels::SheenLayer {.colourFactor = {0.03f, 0.03f, 0.032f},
                                             .roughnessFactor = 0.5f};
    return material;
}

Material drumHead(StageBuilder& builder, float wear)
{
    auto scuffs = SurfaceRecipe {};
    scuffs.size = {0.4f, 0.4f};
    scuffs.width = 1024;
    scuffs.height = 1024;
    scuffs.texel = [size = scuffs.size, wear](const Vec2& uv)
    {
        auto film = Noise::fractal(uv, cellsOf(size, 0.0016f), 2, 221);
        auto cloud = Noise::fractal(uv, cellsOf(size, 0.1f), 4, 222);

        // Short grey strokes where sticks have landed, lying two ways.
        auto bent = Noise::warp(uv, {0.06f, 0.06f}, {4, 4}, 1, 223);
        auto strokes = std::max(
            Noise::gradient(bent, cellsOf(size, Vec2 {0.02f, 0.004f}), 224),
            Noise::gradient(bent, cellsOf(size, Vec2 {0.0045f, 0.022f}), 225));
        auto scuff =
            wear * smoothStep(0.45f, 0.75f, strokes) * smoothStep(-0.1f, 0.4f, cloud);

        auto texel = SurfaceTexel {};
        texel.colour = Vec3 {0.8f, 0.79f, 0.755f} * (1.f + 0.1f * cloud - 0.35f * scuff);
        texel.roughness = 0.6f + 0.08f * film - 0.18f * scuff;
        texel.height = 0.00005f * film * (1.f - 0.6f * scuff);
        return texel;
    };

    auto material = dielectric("DrumHead", {1.f, 1.f, 1.f}, 0.6f);
    setTextures(
        material, surfaceTextures(builder, textureKey("drum-head", wear), scuffs));

    // Light inside the drum glows through the film.
    material.diffuseTransmission = EACPModels::DiffuseTransmissionLayer {
        .factor = 0.2f, .colourFactor = {1.f, 0.93f, 0.8f}};
    return material;
}

Material chrome(StageBuilder& builder)
{
    auto material = metal("Chrome", {0.66f, 0.67f, 0.68f}, 0.05f);
    setTextures(material, smudgeTextures(builder, 0.05f, 1.f));
    return material;
}

Material brushedAluminium(StageBuilder& builder, Grain brushing)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.2f, 0.2f};
    recipe.isTurned = brushing == Grain::AlongV;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto lines = Noise::fractal(uv, {1, 200}, 2, 231, 0.8f);
        auto handling = Noise::fractal(uv, cellsOf(size, 0.08f), 2, 232);

        auto texel = SurfaceTexel {};
        texel.metalness = 1.f;
        texel.colour = Vec3 {0.74f, 0.745f, 0.755f} * (0.94f + 0.14f * lines);
        texel.roughness = 0.32f + 0.1f * lines + 0.03f * handling;
        texel.height = 0.000012f * lines;
        return texel;
    };

    auto material = metal("BrushedAluminium", {1.f, 1.f, 1.f}, 0.32f);
    setTextures(material,
                surfaceTextures(
                    builder, textureKey("brushed-aluminium", brushing), recipe));

    // Highlights stretch across the brushing.
    material.anisotropy = AnisotropyLayer {
        .strength = 0.75f, .rotation = brushing == Grain::AlongU ? pi * 0.5f : 0.f};
    return material;
}

Material powderCoat(StageBuilder& builder, const Vec3& colour)
{
    auto material = dielectric("PowderCoat", colour, 0.42f);
    setTextures(material, grainTextures(builder, 0.0011f, 0.00007f, 0.42f));
    return material;
}

Material cymbalBronze(StageBuilder& builder, const CymbalSettings& settings)
{
    auto isPlanar = settings.uvs == CymbalUvs::Planar;
    auto recipe = isPlanar ? planarBronze(settings.diameter) : lathedBronze();
    auto key = isPlanar ? textureKey("planar-bronze", settings.diameter)
                        : std::string {"lathed-bronze/"};

    auto material = metal("CymbalBronze", {1.f, 1.f, 1.f}, 0.25f);
    setTextures(material, surfaceTextures(builder, key, recipe));

    // Highlights stretch across the grooves: the spokes of light on a cymbal.
    auto anisotropy = AnisotropyLayer {.strength = 0.8f};

    if (isPlanar)
    {
        auto sampler = EACPModels::Sampler {};
        anisotropy.texture = cachedTexture(
            builder, "outward/", false, sampler, [] { return outwardDirections(); });
        anisotropy.texture.transform = material.baseColourTexture.transform;
    }
    else
        anisotropy.rotation = pi * 0.5f;

    material.anisotropy = anisotropy;
    return material;
}

Material nickel(StageBuilder& builder, float roughness)
{
    auto material = metal("Nickel", {0.62f, 0.59f, 0.54f}, roughness);
    setTextures(material, smudgeTextures(builder, roughness, 1.f));
    return material;
}

Material woundString(StageBuilder& builder)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.0032f, 0.0032f};
    recipe.width = 128;
    recipe.height = 128;
    recipe.texel = [](const Vec2& uv)
    {
        auto winding = std::abs(std::sin(pi * 8.f * uv.y));

        auto texel = SurfaceTexel {};
        texel.metalness = 1.f;
        texel.colour = Vec3 {0.6f, 0.56f, 0.5f} * (0.35f + 0.65f * winding);
        texel.roughness = 0.3f;
        texel.occlusion = 0.4f + 0.6f * winding;
        texel.height = 0.00014f * winding;
        return texel;
    };

    auto material = metal("WoundString", {1.f, 1.f, 1.f}, 0.3f);
    setTextures(material, surfaceTextures(builder, "wound-string/", recipe));
    return material;
}

Material microphoneGrille(StageBuilder& builder, const Vec3& colour)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.02f, 0.02f};
    recipe.texel = [colour](const Vec2& uv)
    {
        constexpr auto wires = 10;
        constexpr auto wireShare = 0.56f;
        auto x = uv.x * static_cast<float>(wires);
        auto y = uv.y * static_cast<float>(wires);
        auto parity = (static_cast<int>(x) + static_cast<int>(y)) % 2 == 0 ? 1.f : -1.f;
        auto fx = x - std::floor(x);
        auto fy = y - std::floor(y);

        // Round wires, one along each axis in every cell, weaving over and
        // under each other.
        auto wireAt = [](float across)
        {
            auto offset = (across - 0.5f) / (wireShare * 0.5f);
            return std::sqrt(std::max(0.f, 1.f - offset * offset));
        };
        auto rise = [&](float along) { return 0.5f * std::sin(pi * along); };
        auto upright = wireAt(fx);
        auto level = wireAt(fy);
        auto uprightTop = upright > 0.f ? upright + parity * rise(fy) : -1.f;
        auto levelTop = level > 0.f ? level - parity * rise(fx) : -1.f;
        auto top = std::max(uprightTop, levelTop);
        auto isWire = upright > 0.f || level > 0.f;

        auto texel = SurfaceTexel {};
        texel.metalness = isWire ? 1.f : 0.f;
        texel.colour = isWire ? colour : Vec3 {0.006f, 0.006f, 0.006f};
        texel.roughness = isWire ? 0.3f : 0.95f;
        texel.occlusion = isWire ? std::clamp(0.6f + 0.3f * top, 0.3f, 1.f) : 0.15f;
        texel.height = 0.0004f * (isWire ? top : -0.6f);
        return texel;
    };

    auto material = metal("MicrophoneGrille", {1.f, 1.f, 1.f}, 0.3f);
    setTextures(material,
                surfaceTextures(builder, textureKey("grille", colour), recipe));
    return material;
}

Material popFilterMesh(StageBuilder& builder)
{
    auto material = wovenFabric(
        builder, {.colour = {0.012f, 0.012f, 0.012f}, .threadPitch = 0.0005f});
    material.name = "PopFilterMesh";
    material.baseColourFactor.w = 0.62f;
    material.alphaMode = EACPModels::AlphaMode::Blend;
    material.doubleSided = true;
    return material;
}

Material clearGlass(StageBuilder& builder)
{
    auto material = dielectric("ClearGlass", {0.94f, 0.95f, 0.945f}, 0.04f);
    setTextures(material, smudgeTextures(builder, 0.04f, 0.f));
    material.transmission = EACPModels::TransmissionLayer {.factor = 1.f};
    return material;
}

Material screenGlass(StageBuilder& builder)
{
    auto material = dielectric("ScreenGlass", {0.004f, 0.0045f, 0.006f}, 0.05f);
    setTextures(material, smudgeTextures(builder, 0.05f, 0.f));
    return material;
}

Material litScreen(StageBuilder& builder,
                   const std::string& name,
                   ImageData picture,
                   float brightness)
{
    auto sampler = EACPModels::Sampler {};
    sampler.wrapS = EACPModels::Wrap::ClampToEdge;
    sampler.wrapT = EACPModels::Wrap::ClampToEdge;

    auto material = screenGlass(builder);
    material.name = "LitScreen";
    material.emissiveTexture = cachedTexture(
        builder, "screen/" + name, true, sampler, [&] { return std::move(picture); });
    material.emissiveTexture.transform = {.offset = {0.f, 1.f}, .scale = {1.f, -1.f}};
    material.emissiveFactor = {1.f, 1.f, 1.f};
    material.emissiveStrength = brightness;
    return material;
}
} // namespace Avenger::Materials
