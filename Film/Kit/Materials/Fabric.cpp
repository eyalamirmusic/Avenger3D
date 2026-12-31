#include "Film/Kit/Materials/Fabric.h"

#include "Film/Kit/Materials/Noise.h"

#include <cmath>
#include <utility>

namespace Avenger::Materials
{
namespace
{
using EACPModels::SheenLayer;
using Noise::cellsOf;

constexpr auto pi = 3.14159265f;

float fraction(float value)
{
    return value - std::floor(value);
}

// Round across a thread: 0 at its sides, 1 along its middle.
float roundness(float across)
{
    return std::sqrt(std::max(0.f, 4.f * across * (1.f - across)));
}

// The light that catches on fibres standing off a cloth.
SheenLayer fuzz(const Vec3& colour, float amount, float roughness = 0.6f)
{
    auto sheen = SheenLayer {};
    sheen.colourFactor = lerp(colour, Vec3 {0.5f, 0.5f, 0.5f}, 0.15f) * amount;
    sheen.roughnessFactor = roughness;
    return sheen;
}

struct Threads
{
    // Which kind of thread is on top and how high it lies, 0 to 1.
    bool isWarp = false;
    float height = 0.f;

    // The top thread's own brightness, 0 to 1.
    float shade = 0.f;
};

// Threads crossing: warp along v, weft along u. The warp goes over `over` weft
// threads out of every `repeat`, a step further along at each thread: 1 of 2 is
// a plain weave, 2 of 3 denim. The number of threads must divide by `repeat`.
Threads weaveAt(const Vec2& uv, int threads, int over, int repeat)
{
    auto x = uv.x * static_cast<float>(threads);
    auto y = uv.y * static_cast<float>(threads);
    auto ix = static_cast<int>(x);
    auto iy = static_cast<int>(y);
    auto fx = fraction(x);
    auto fy = fraction(y);

    auto isWarpOver = [&](int column, int row)
    { return (column + row) % repeat < over; };

    // A thread bends down towards the crossing where it changes sides.
    auto here = isWarpOver(ix, iy);
    auto bendWarp = isWarpOver(ix, fy < 0.5f ? iy + repeat - 1 : iy + 1) != here;
    auto bendWeft = isWarpOver(fx < 0.5f ? ix + repeat - 1 : ix + 1, iy) != here;
    auto dip = [](bool bends, float along)
    { return bends ? 0.45f + 0.55f * std::sin(pi * along) : 1.f; };

    auto top = here ? roundness(fx) * dip(bendWarp, fy)
                    : roundness(fy) * dip(bendWeft, fx);

    // Yarn changes along its length, each thread's at places of its own.
    auto shadeOf = [threads](int thread, int along, std::uint32_t seed)
    {
        auto start = static_cast<int>(Noise::randomAt(thread % threads, 0, seed)
                                      * static_cast<float>(threads));
        auto piece = (along + start) % threads / (threads / 4);
        return Noise::randomAt(thread % threads, piece + 1, seed);
    };

    auto result = Threads {};
    result.isWarp = here;
    result.height = top;
    result.shade = here ? shadeOf(ix, iy, 51) : shadeOf(iy, ix, 52);
    return result;
}

SurfaceTextures weaveTextures(StageBuilder& builder, float pitch, float unevenness)
{
    constexpr auto threads = 128;
    auto side = pitch * static_cast<float>(threads);
    auto recipe = SurfaceRecipe {};
    recipe.size = {side, side};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size, pitch, unevenness](const Vec2& uv)
    {
        auto wandering = Noise::warp(uv, {0.0015f, 0.0015f}, {12, 12}, 2, 53);
        auto inside = Vec2 {fraction(wandering.x), fraction(wandering.y)};
        auto thread = weaveAt(inside, threads, 1, 2);
        auto fibres = Noise::gradient(uv, {512, 512}, 54);
        auto slubs = Noise::fractal(uv, cellsOf(size, size.x * 0.2f), 3, 55);

        auto shade = 0.45f + 0.55f * thread.height;
        shade *= 1.f + unevenness * (thread.shade - 0.5f + 0.6f * slubs);

        auto texel = SurfaceTexel {};
        texel.colour = Vec3 {1.f, 1.f, 1.f} * (shade * (1.f + 0.12f * fibres));
        texel.roughness = 0.88f + 0.08f * fibres;
        texel.occlusion = 0.55f + 0.45f * thread.height;
        texel.height = pitch * (0.22f * thread.height + 0.03f * fibres);
        return texel;
    };
    return surfaceTextures(builder, textureKey("weave", pitch, unevenness), recipe);
}

// One rib of stocking stitch is a column of Vs: two legs leaning to its middle.
SurfaceTextures knitTextures(StageBuilder& builder)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.1f, 0.1f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.hasColour = false;
    recipe.texel = [](const Vec2& uv)
    {
        auto wandering = Noise::warp(uv, {0.0015f, 0.0015f}, {10, 10}, 2, 61);
        auto across = std::abs(fraction(wandering.x * 80.f) * 2.f - 1.f);
        auto along = fraction(wandering.y * 100.f + 0.75f * across);
        auto stitch = roundness(across) * (0.35f + 0.65f * roundness(along));
        auto fibres = Noise::fractal(uv, {256, 256}, 2, 62);

        auto texel = SurfaceTexel {};
        texel.roughness = 0.9f + 0.08f * fibres;
        texel.occlusion = 0.6f + 0.4f * stitch;
        texel.height = 0.0004f * stitch + 0.00008f * fibres;
        return texel;
    };
    return surfaceTextures(builder, "knit/", recipe);
}

// Washing and light have left cloth a little uneven.
SurfaceTextures fadingTextures(StageBuilder& builder)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {1.f, 1.f};
    recipe.hasSurface = false;
    recipe.hasNormal = false;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto bent = Noise::warp(uv, {0.05f, 0.05f}, {4, 4}, 2, 63);
        auto patches = Noise::fractal(bent, cellsOf(size, 0.2f), 4, 64);
        auto lint = Noise::gradient(uv, cellsOf(size, 0.004f), 65);
        auto texel = SurfaceTexel {};
        texel.colour = Vec3 {1.f, 1.f, 1.f} * (1.f + 0.32f * patches + 0.16f * lint);
        return texel;
    };
    return surfaceTextures(builder, "fading/", recipe);
}
} // namespace

Material cottonJersey(StageBuilder& builder, const Vec3& colour)
{
    auto material = dielectric("CottonJersey", colour, 0.9f);
    setTextures(material, knitTextures(builder));
    setTextures(material, fadingTextures(builder));
    material.baseColourFactor = tint(colour);
    material.sheen = fuzz(colour, 0.35f);
    return material;
}

Material clothPrint(StageBuilder& builder, const std::string& name, ImageData picture)
{
    auto sampler = EACPModels::Sampler {};
    sampler.wrapS = EACPModels::Wrap::ClampToEdge;
    sampler.wrapT = EACPModels::Wrap::ClampToEdge;

    auto material = dielectric("ClothPrint", {1.f, 1.f, 1.f}, 0.75f);
    setTextures(material, knitTextures(builder));
    material.normalScale = 0.6f;
    material.baseColourTexture = cachedTexture(builder,
                                               "cloth-print/" + name,
                                               true,
                                               sampler,
                                               [&] { return std::move(picture); });
    material.baseColourTexture.texCoord = 1;
    material.baseColourTexture.transform = {.offset = {0.f, 1.f}, .scale = {1.f, -1.f}};
    material.alphaMode = EACPModels::AlphaMode::Mask;
    return material;
}

Material denim(StageBuilder& builder, float wash)
{
    constexpr auto threads = 288;
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.2f, 0.2f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.texel = [size = recipe.size, wash](const Vec2& uv)
    {
        auto thread = weaveAt(uv, threads, 2, 3);
        auto patches = Noise::fractal(uv, cellsOf(size, 0.07f), 4, 71);

        // Ring-spun yarn is thick and thin, and pales where it is thick.
        auto slubs = Noise::gradient(uv, cellsOf(size, Vec2 {0.0011f, 0.02f}), 72);
        auto fade = std::clamp(wash + 0.12f * patches + 0.18f * slubs, 0.f, 1.f);

        auto indigo =
            lerp(Vec3 {0.012f, 0.02f, 0.05f}, Vec3 {0.2f, 0.3f, 0.44f}, fade);
        auto weft = lerp(Vec3 {0.14f, 0.17f, 0.22f}, Vec3 {0.55f, 0.58f, 0.6f}, fade);

        auto texel = SurfaceTexel {};
        texel.colour = (thread.isWarp ? indigo : weft)
                       * ((0.6f + 0.4f * thread.height) * (0.85f + 0.3f * thread.shade));
        texel.roughness = 0.88f;
        texel.occlusion = 0.6f + 0.4f * thread.height;
        texel.height = 0.00016f * thread.height + (thread.isWarp ? 0.00006f : 0.f);
        return texel;
    };

    auto material = dielectric("Denim", {1.f, 1.f, 1.f}, 0.88f);
    setTextures(material, surfaceTextures(builder, textureKey("denim", wash), recipe));
    material.sheen = fuzz({0.1f, 0.13f, 0.2f}, 0.25f);
    return material;
}

Material camouflage(StageBuilder& builder, const CamouflageSettings& settings)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.8f, 0.8f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.hasSurface = false;
    recipe.hasNormal = false;
    recipe.texel = [settings, size = recipe.size](const Vec2& uv)
    {
        // Printed marks have clean, wandering edges and lie wider than high.
        auto bent = Noise::warp(uv, {0.035f, 0.035f}, cellsOf(size, 0.05f), 2, 81);
        auto blotches = [&](const Vec2& feature, std::uint32_t seed)
        { return Noise::fractal(bent, cellsOf(size, feature), 2, seed, 0.35f); };
        auto over = [](const Vec3& below, const Vec3& above, float edge, float value)
        { return lerp(below, above, smoothStep(edge - 0.012f, edge + 0.012f, value)); };

        auto colour = settings.ground;
        colour = over(colour, settings.green, -0.02f, blotches({0.16f, 0.1f}, 82));
        colour = over(colour, settings.brown, 0.1f, blotches({0.13f, 0.09f}, 83));

        auto branches = 1.f - std::abs(blotches({0.16f, 0.08f}, 84));
        auto mask = blotches({0.13f, 0.13f}, 85);
        colour = over(colour, settings.dark, 0.96f, branches + 0.12f * mask);

        auto wash = Noise::fractal(uv, cellsOf(size, 0.02f), 3, 86);
        auto texel = SurfaceTexel {};
        texel.colour = colour * (1.f + 0.2f * wash);
        return texel;
    };

    auto material = wovenFabric(
        builder, {.colour = {1.f, 1.f, 1.f}, .threadPitch = 0.0007f});
    material.name = "Camouflage";
    material.baseColourFactor = {1.f, 1.f, 1.f, 1.f};
    setTextures(material,
                surfaceTextures(builder,
                                textureKey("camouflage",
                                           settings.ground,
                                           settings.green,
                                           settings.brown,
                                           settings.dark),
                                recipe));
    material.sheen = fuzz(settings.green, 0.25f);
    return material;
}

Material wovenFabric(StageBuilder& builder, const WovenSettings& settings)
{
    auto material = dielectric("WovenFabric", settings.colour, 0.9f);
    setTextures(material,
                weaveTextures(builder, settings.threadPitch, settings.unevenness));
    material.baseColourFactor = tint(settings.colour);
    material.sheen = fuzz(settings.colour, 0.25f);
    return material;
}

Material acousticPanel(StageBuilder& builder, const Vec3& colour)
{
    auto material = wovenFabric(
        builder, {.colour = colour, .threadPitch = 0.0022f, .unevenness = 0.75f});
    material.name = "AcousticPanel";
    return material;
}

Material felt(StageBuilder& builder, const Vec3& colour)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.15f, 0.15f};
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto bent = Noise::warp(uv, {0.03f, 0.03f}, cellsOf(size, 0.008f), 2, 91);

        // Hairs lying every way: thin ridges of a few crossing directions.
        auto hairs = 1.f - std::abs(Noise::gradient(bent, {90, 24}, 92));
        hairs = std::max(hairs, 1.f - std::abs(Noise::gradient(bent, {24, 90}, 93)));
        hairs = smoothStep(0.75f, 1.f, hairs);
        auto lumps = Noise::fractal(uv, cellsOf(size, 0.02f), 4, 94);

        auto texel = SurfaceTexel {};
        texel.colour = Vec3 {1.f, 1.f, 1.f} * (0.75f + 0.25f * hairs + 0.25f * lumps);
        texel.roughness = 0.96f;
        texel.occlusion = 0.7f + 0.3f * hairs;
        texel.height = 0.00012f * hairs + 0.0006f * lumps;
        return texel;
    };

    auto material = dielectric("Felt", colour, 0.96f);
    setTextures(material, surfaceTextures(builder, "felt/", recipe));
    material.baseColourFactor = tint(colour);
    material.sheen = fuzz(colour, 0.6f, 0.75f);
    return material;
}

Material leather(StageBuilder& builder, const LeatherSettings& settings)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.2f, 0.2f};
    recipe.width = 1024;
    recipe.height = 1024;
    recipe.isTinted = true;
    recipe.texel = [size = recipe.size,
                    gloss = settings.gloss,
                    wear = settings.wear](const Vec2& uv)
    {
        // Pebbles between branching wrinkles, of two sizes mixed.
        auto bent = Noise::warp(uv, {0.012f, 0.012f}, cellsOf(size, 0.012f), 3, 101);
        auto coarse = Noise::cellular(bent, cellsOf(size, 0.0036f), 102);
        auto fine = Noise::cellular(bent, cellsOf(size, 0.0017f), 103);
        auto pebble = smoothStep(0.f, 0.32f, coarse.border());
        auto grain = smoothStep(0.f, 0.3f, fine.border());
        auto relief = 0.7f * pebble + 0.3f * grain;

        auto creased = Noise::warp(uv, {0.06f, 0.06f}, {4, 4}, 3, 104);
        auto ridge =
            std::abs(Noise::fractal(creased, cellsOf(size, Vec2 {0.09f, 0.04f}), 2, 105));
        auto crease = wear * smoothStep(0.035f, 0.f, ridge);
        auto rubbing = Noise::fractal(uv, cellsOf(size, 0.06f), 4, 106);

        auto texel = SurfaceTexel {};
        auto shade = 0.72f + 0.28f * relief + wear * (0.3f * rubbing + 0.35f * crease);
        texel.colour = Vec3 {1.f, 1.f, 1.f} * shade;
        texel.roughness = 0.72f - 0.42f * gloss + 0.18f * (1.f - relief)
                          + 0.12f * rubbing + 0.15f * crease;
        texel.occlusion = 0.65f + 0.35f * relief;
        texel.height = 0.00016f * relief - 0.0003f * crease + 0.0008f * rubbing;
        return texel;
    };

    auto material = dielectric("Leather", settings.colour, 0.5f);
    setTextures(material,
                surfaceTextures(builder,
                                textureKey("leather", settings.gloss, settings.wear),
                                recipe));
    material.baseColourFactor = tint(settings.colour);
    material.sheen = fuzz(settings.colour, 0.12f, 0.5f);
    return material;
}
} // namespace Avenger::Materials
