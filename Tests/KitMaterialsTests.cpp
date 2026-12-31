#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Materials/Noise.h"

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace Avenger;

namespace
{
using EACPModels::Vector;
using MakeMaterial = std::function<Material(StageBuilder&)>;

struct Sample
{
    std::string name;
    MakeMaterial make;
    bool isMetal = false;
};

ImageData greyPicture()
{
    return packColour(ColourImage {16, 16, {0.5f, 0.5f, 0.5f}}, "grey");
}

// Every material there is, once.
Vector<Sample> everyMaterial()
{
    using namespace Materials;
    auto samples = Vector<Sample> {};
    auto add = [&](const std::string& name, const MakeMaterial& make)
    { samples.add({name, make, false}); };
    auto addMetal = [&](const std::string& name, const MakeMaterial& make)
    { samples.add({name, make, true}); };

    add("floorboards", [](auto& b) { return floorboards(b); });
    add("wood", [](auto& b) { return wood(b); });
    add("wood, along v", [](auto& b) { return wood(b, {.grain = Grain::AlongV}); });
    add("lacqueredWood", [](auto& b) { return lacqueredWood(b); });
    add("amberLacquer", [](auto& b) { return amberLacquer(b); });
    add("pianoBlack", [](auto& b) { return pianoBlack(b); });
    add("sunburstLacquer", [](auto& b) { return sunburstLacquer(b); });
    add("acousticFoam", [](auto& b) { return acousticFoam(b); });
    add("carpet", [](auto& b) { return carpet(b); });
    add("paintedWall", [](auto& b) { return paintedWall(b); });
    add("studioGrey", [](auto& b) { return studioGrey(b); });
    add("cottonJersey", [](auto& b) { return cottonJersey(b); });
    add("clothPrint", [](auto& b) { return clothPrint(b, "grey", greyPicture()); });
    add("denim", [](auto& b) { return denim(b); });
    add("camouflage", [](auto& b) { return camouflage(b); });
    add("wovenFabric", [](auto& b) { return wovenFabric(b); });
    add("acousticPanel", [](auto& b) { return acousticPanel(b); });
    add("felt", [](auto& b) { return felt(b); });
    add("leather", [](auto& b) { return leather(b); });
    add("skin", [](auto& b) { return skin(b); });
    add("lips", [](auto& b) { return lips(b); });
    add("hair", [](auto& b) { return hair(b); });
    add("mattePlastic", [](auto& b) { return mattePlastic(b); });
    add("glossyPlastic", [](auto& b) { return glossyPlastic(b); });
    add("pianoKeyWhite", [](auto& b) { return pianoKeyWhite(b); });
    add("pianoKeyBlack", [](auto& b) { return pianoKeyBlack(b); });
    add("rubber", [](auto& b) { return rubber(b); });
    add("softTouch", [](auto& b) { return softTouch(b); });
    add("drumHead", [](auto& b) { return drumHead(b); });
    add("powderCoat", [](auto& b) { return powderCoat(b); });
    add("popFilterMesh", [](auto& b) { return popFilterMesh(b); });
    add("clearGlass", [](auto& b) { return clearGlass(b); });
    add("screenGlass", [](auto& b) { return screenGlass(b); });
    add("litScreen", [](auto& b) { return litScreen(b, "grey", greyPicture()); });

    addMetal("chrome", [](auto& b) { return chrome(b); });
    addMetal("brushedAluminium", [](auto& b) { return brushedAluminium(b); });
    addMetal("cymbalBronze", [](auto& b) { return cymbalBronze(b); });
    addMetal("cymbalBronze, planar",
             [](auto& b) { return cymbalBronze(b, {CymbalUvs::Planar}); });
    addMetal("nickel", [](auto& b) { return nickel(b); });
    addMetal("woundString", [](auto& b) { return woundString(b); });
    addMetal("microphoneGrille", [](auto& b) { return microphoneGrille(b); });
    return samples;
}

const ImageData* imageOf(StageBuilder& builder, const TextureSlot& slot)
{
    if (slot.textureIndex < 0)
        return nullptr;

    auto& model = builder.getModel();
    return &model.images[model.textures[slot.textureIndex].imageIndex];
}

struct Range
{
    float least = 1.f;
    float most = 0.f;
    float mean = 0.f;
};

Range rangeOf(const ImageData& image, int channel)
{
    auto range = Range {};
    auto sum = 0.0;

    for (int i = channel; i < image.rgba.size(); i += 4)
    {
        auto value = static_cast<float>(image.rgba[i]) / 255.f;
        range.least = std::min(range.least, value);
        range.most = std::max(range.most, value);
        sum += value;
    }

    range.mean = static_cast<float>(sum * 4.0 / image.rgba.size());
    return range;
}

// A channel's value times its factor, or the factor without a texture.
Range channelRange(const ImageData* image, int channel, float factor)
{
    if (image == nullptr)
        return {factor, factor, factor};

    auto range = rangeOf(*image, channel);
    return {range.least * factor, range.most * factor, range.mean * factor};
}

bool isPowerOfTwo(int value)
{
    return value > 0 && (value & (value - 1)) == 0;
}

using NoiseFunction = std::function<float(const Vec2&)>;

void checkTiles(const NoiseFunction& noise, float least, float most)
{
    for (int i = 0; i < 200; ++i)
    {
        auto along = static_cast<float>(i) / 200.f;

        // One turn on is the same, and there is no step across the edge.
        check(std::abs(noise({0.f, along}) - noise({1.f, along})) < 1e-3f);
        check(std::abs(noise({along, 0.f}) - noise({along, 1.f})) < 1e-3f);
        check(std::abs(noise({0.9999f, along}) - noise({0.0001f, along})) < 0.02f);
        check(std::abs(noise({along, 0.9999f}) - noise({along, 0.0001f})) < 0.02f);

        for (int j = 0; j < 50; ++j)
        {
            auto value = noise({along, static_cast<float>(j) / 50.f + 0.003f});
            check(value >= least && value <= most);
        }
    }
}

SurfaceRecipe slantedRecipe(bool isTurned)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {2.f, 1.f};
    recipe.width = 64;
    recipe.height = 32;
    recipe.isTurned = isTurned;
    recipe.texel = [](const Vec2& uv)
    {
        auto texel = SurfaceTexel {};
        texel.height = 0.02f * std::sin(uv.x * 6.2831853f);
        return texel;
    };
    return recipe;
}
} // namespace

auto noiseTiles = test("KitMaterials/noiseTilesAndStaysInRange") = []
{
    using namespace Noise;
    checkTiles([](const Vec2& uv) { return value(uv, {7, 5}, 1); }, 0.f, 1.f);
    checkTiles([](const Vec2& uv) { return gradient(uv, {7, 5}, 2); }, -1.f, 1.f);
    checkTiles([](const Vec2& uv) { return fractal(uv, {3, 4}, 4, 3); }, -1.f, 1.f);
    checkTiles(
        [](const Vec2& uv) { return cellular(uv, {6, 9}, 4).nearest; }, 0.f, 1.5f);
    checkTiles([](const Vec2& uv) { return cellular(uv, {6, 9}, 4).border(); }, 0.f, 2.f);
    checkTiles([](const Vec2& uv)
               { return fractal(warp(uv, {0.1f, 0.1f}, {3, 3}), {4, 4}, 2, 5); },
               -1.f,
               1.f);
};

auto noiseVaries = test("KitMaterials/noiseDependsOnItsSeed") = []
{
    auto at = Vec2 {0.37f, 0.61f};
    check(Noise::fractal(at, {8, 8}, 3, 1) == Noise::fractal(at, {8, 8}, 3, 1));
    check(Noise::fractal(at, {8, 8}, 3, 1) != Noise::fractal(at, {8, 8}, 3, 2));
};

auto flatNormals = test("KitMaterials/flatHeightsGiveFlatNormals") = []
{
    auto normals = normalsFromHeight(FloatImage {8, 8, 0.3f}, {1.f, 1.f});

    for (const auto& normal: normals.texels)
        check(length(normal - Vec3 {0.f, 0.f, 1.f}) < 1e-6f);
};

// 45 degrees up along u leans the normal back along u, whatever the
// resolution; a texture half as wide in metres is twice as steep.
auto rampNormals = test("KitMaterials/rampsTiltNormalsByTheirSlope") = []
{
    for (auto side: {16, 64})
    {
        auto ramp = FloatImage {side, side};

        for (int y = 0; y < side; ++y)
            for (int x = 0; x < side; ++x)
                ramp.at(x, y) = static_cast<float>(x) / static_cast<float>(side);

        auto tilted = normalsFromHeight(ramp, {1.f, 1.f}, 1.f, Edges::Clamp);
        auto half = std::sqrt(0.5f);
        check(length(tilted.at(side / 2, 3) - Vec3 {-half, 0.f, half}) < 1e-4f);
        check(length(tilted.at(0, 0) - Vec3 {-half, 0.f, half}) < 1e-4f);

        auto steeper = normalsFromHeight(ramp, {0.5f, 1.f}, 1.f, Edges::Clamp);
        check(std::abs(steeper.at(3, 3).x / steeper.at(3, 3).z + 2.f) < 1e-3f);
    }
};

auto turnedRecipes = test("KitMaterials/turningSwapsTheGrainsAxes") = []
{
    auto builder = StageBuilder {};
    auto along = surfaceTextures(builder, "along/", slantedRecipe(false)).normal;
    auto turned = surfaceTextures(builder, "turned/", slantedRecipe(true)).normal;
    const auto* alongImage = imageOf(builder, along);
    const auto* turnedImage = imageOf(builder, turned);
    check(alongImage->width == 64 && turnedImage->width == 32);
    check(turned.transform.scale.x == along.transform.scale.y);

    // The tilt was along u and is now along v.
    check(rangeOf(*alongImage, 0).most > 0.52f && rangeOf(*alongImage, 1).most < 0.51f);
    check(rangeOf(*turnedImage, 1).most > 0.52f
          && rangeOf(*turnedImage, 0).most < 0.51f);
};

auto ramps = test("KitMaterials/colourRampsPassThroughTheirStops") = []
{
    auto ramp = ColourRamp {{0.2f, {0.f, 0.f, 0.f}}, {0.8f, {1.f, 0.5f, 0.f}}};
    check(ramp.at(0.f) == Vec3 {0.f, 0.f, 0.f});
    check(ramp.at(1.f) == Vec3 {1.f, 0.5f, 0.f});
    check(length(ramp.at(0.5f) - Vec3 {0.5f, 0.25f, 0.f}) < 1e-4f);
};

auto packing = test("KitMaterials/packingFollowsTheRenderersChannels") = []
{
    auto surface = packSurface(FloatImage {1, 1, 0.2f},
                               FloatImage {1, 1, 0.4f},
                               FloatImage {1, 1, 1.f},
                               "surface");
    check(surface.rgba[0] == 51 && surface.rgba[1] == 102 && surface.rgba[2] == 255);

    auto colour = packColour(ColourImage {1, 1, {0.5f, 0.02f, 1.f}}, "colour");
    check(std::abs(decodeSrgb(static_cast<float>(colour.rgba[0]) / 255.f) - 0.5f) < 0.01f);
    check(std::abs(decodeSrgb(static_cast<float>(colour.rgba[1]) / 255.f) - 0.02f) < 0.002f);
};

auto plausible = test("KitMaterials/everyMaterialIsPhysicallyPlausible") = []
{
    for (const auto& sample: everyMaterial())
    {
        auto builder = StageBuilder {};
        auto material = sample.make(builder);

        for (const auto& image: builder.getModel().images)
        {
            check(image.rgba.size() == image.width * image.height * 4);
            check(isPowerOfTwo(image.width) && isPowerOfTwo(image.height));
            check(image.width <= 2048 && image.height <= 2048);
        }

        const auto* surface = imageOf(builder, material.metallicRoughnessTexture);
        check(channelRange(surface, 1, material.roughnessFactor).least >= 0.025f);

        auto metalness = channelRange(surface, 2, material.metallicFactor);
        check(sample.isMetal ? metalness.mean > 0.6f : metalness.most == 0.f);

        const auto* colour = imageOf(builder, material.baseColourTexture);
        auto factors = material.baseColourFactor;

        for (int channel = 0; channel < 3; ++channel)
        {
            auto encoded = channelRange(colour, channel, 1.f);
            auto factor = factors[channel];
            check(decodeSrgb(encoded.mean) * factor > 0.001f);
            check(decodeSrgb(encoded.mean) * factor < 0.96f);
        }

        if (const auto* normal = imageOf(builder, material.normalTexture))
        {
            check(std::abs(rangeOf(*normal, 0).mean - 0.5f) < 0.03f);
            check(std::abs(rangeOf(*normal, 1).mean - 0.5f) < 0.03f);
            check(rangeOf(*normal, 2).least > 0.5f);
        }
    }
};

auto repeatable = test("KitMaterials/generatorsAreDeterministicAndCached") = []
{
    for (const auto& sample: everyMaterial())
    {
        auto first = StageBuilder {};
        auto second = StageBuilder {};
        auto material = sample.make(first);
        sample.make(second);
        auto count = first.getModel().images.size();
        check(count == second.getModel().images.size());

        for (int i = 0; i < count; ++i)
            check(first.getModel().images[i].rgba == second.getModel().images[i].rgba);

        auto again = sample.make(first);
        check(first.getModel().images.size() == count);
        check(first.getModel().textures.size() == count);
        check(again.baseColourTexture.textureIndex
              == material.baseColourTexture.textureIndex);
        check(again.normalTexture.textureIndex == material.normalTexture.textureIndex);
    }
};

auto separate = test("KitMaterials/settingsThatMatterGetTheirOwnTextures") = []
{
    using namespace Materials;
    auto builder = StageBuilder {};
    auto oak = wood(builder, {.tone = WoodTone::Oak});
    auto maple = wood(builder, {.tone = WoodTone::Maple});
    check(oak.baseColourTexture.textureIndex != maple.baseColourTexture.textureIndex);

    // Shirts of every colour share theirs.
    auto red = cottonJersey(builder, {0.3f, 0.01f, 0.01f});
    auto count = builder.getModel().images.size();
    auto navy = cottonJersey(builder, {0.01f, 0.015f, 0.06f});
    check(builder.getModel().images.size() == count);
    check(red.baseColourFactor.x > navy.baseColourFactor.x);
};

auto scaling = test("KitMaterials/scaledMakesPatternsLarger") = []
{
    auto builder = StageBuilder {};
    auto plain = Materials::wood(builder);
    auto larger = Materials::scaled(plain, 2.f);
    check(std::abs(larger.baseColourTexture.transform.scale.x
                   - plain.baseColourTexture.transform.scale.x * 0.5f)
          < 1e-6f);
};

// Prints rather than checks: how fast it is depends on the machine.
auto timings = test("KitMaterials/generationTimes") = []
{
    for (const auto& sample: everyMaterial())
    {
        auto builder = StageBuilder {};
        auto start = std::chrono::steady_clock::now();
        sample.make(builder);
        auto taken = std::chrono::duration<double, std::milli>(
                         std::chrono::steady_clock::now() - start)
                         .count();
        auto bytes = 0.0;

        for (const auto& image: builder.getModel().images)
            bytes += image.rgba.size() * 4.0 / 3.0;

        std::printf("material %-22s %6.1f ms %6.1f MB\n",
                    sample.name.c_str(),
                    taken,
                    bytes / 1e6);
    }
};
