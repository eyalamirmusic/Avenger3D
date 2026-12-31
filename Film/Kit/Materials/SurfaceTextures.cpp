#include "Film/Kit/Materials/SurfaceTextures.h"

#include "Film/Kit/Materials/Noise.h"

#include <utility>

namespace Avenger
{
using namespace EACPModels;

namespace
{
// No real surface is a perfect mirror, and none is perfectly black or white.
constexpr auto smoothest = 0.03f;
constexpr auto darkest = 0.002f;
constexpr auto brightest = 0.95f;

struct SurfaceMaps
{
    SurfaceMaps(int width, int height)
        : colour(width, height)
        , roughness(width, height)
        , metalness(width, height)
        , occlusion(width, height)
        , heights(width, height)
    {
    }

    ColourImage colour;
    FloatImage roughness;
    FloatImage metalness;
    FloatImage occlusion;
    FloatImage heights;
};

SurfaceMaps drawMaps(const SurfaceRecipe& recipe, int width, int height)
{
    auto maps = SurfaceMaps {width, height};

    auto drawRow = [&](int y)
    {
        auto v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);

        for (int x = 0; x < width; ++x)
        {
            auto u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
            auto texel = recipe.texel(recipe.isTurned ? Vec2 {v, u} : Vec2 {u, v});
            maps.colour.at(x, y) = texel.colour;
            maps.roughness.at(x, y) = std::clamp(texel.roughness, smoothest, 1.f);
            maps.metalness.at(x, y) = texel.metalness;
            maps.occlusion.at(x, y) = texel.occlusion;
            maps.heights.at(x, y) = texel.height;
        }
    };
    forEachRow(height, drawRow);
    return maps;
}

float meanBrightness(const ColourImage& colours)
{
    auto sum = 0.0;

    for (const auto& colour: colours.texels)
        sum += luminance(colour);

    return static_cast<float>(sum / colours.texels.size());
}

void limitColours(ColourImage& colours, const SurfaceRecipe& recipe)
{
    auto scale = recipe.isTinted ? recipe.brightness / meanBrightness(colours) : 1.f;
    auto most = recipe.isTinted ? 1.f : brightest;

    auto limitRow = [&](int y)
    {
        for (int x = 0; x < colours.width; ++x)
        {
            auto& colour = colours.at(x, y);
            colour = max(min(colour * scale, Vec3 {most, most, most}),
                         Vec3 {darkest, darkest, darkest});
        }
    };
    forEachRow(colours.height, limitRow);
}

// The slot of the texture whose picture has this name, or none.
TextureSlot findTexture(const Model& model, const std::string& name, bool srgb)
{
    for (int i = 0; i < model.textures.size(); ++i)
    {
        auto image = model.textures[i].imageIndex;

        if (image >= 0 && model.images[image].name == name)
        {
            auto slot = TextureSlot {};
            slot.textureIndex = i;
            slot.srgb = srgb;
            return slot;
        }
    }

    return {};
}

TextureTransform transformFor(const SurfaceRecipe& recipe)
{
    auto size =
        recipe.isTurned ? Vec2 {recipe.size.y, recipe.size.x} : recipe.size;
    auto transform = TextureTransform {};
    transform.scale = {1.f / size.x, 1.f / size.y};

    if (recipe.edges == Edges::Clamp)
        transform.offset = {0.5f, 0.5f};

    return transform;
}

void setTexture(TextureSlot& slot, const TextureSlot& texture)
{
    if (texture.textureIndex >= 0)
        slot = texture;
}
} // namespace

SurfaceTextures surfaceTextures(StageBuilder& builder,
                                const std::string& key,
                                const SurfaceRecipe& recipe)
{
    auto colourKey = key + "colour";
    auto surfaceKey = key + "surface";
    auto normalKey = key + "normal";
    auto textures = SurfaceTextures {};

    auto isMissing = [&](bool wanted, const std::string& name, TextureSlot& slot, bool srgb)
    {
        if (wanted)
            slot = findTexture(builder.getModel(), name, srgb);

        return wanted && slot.textureIndex < 0;
    };

    auto needsColour = isMissing(recipe.hasColour, colourKey, textures.colour, true);
    auto needsSurface =
        isMissing(recipe.hasSurface, surfaceKey, textures.surface, false);
    auto needsNormal =
        isMissing(recipe.hasNormal, normalKey, textures.normal, false);

    if (needsColour || needsSurface || needsNormal)
    {
        auto width = recipe.isTurned ? recipe.height : recipe.width;
        auto height = recipe.isTurned ? recipe.width : recipe.height;
        auto size =
            recipe.isTurned ? Vec2 {recipe.size.y, recipe.size.x} : recipe.size;
        auto maps = drawMaps(recipe, width, height);

        auto sampler = Sampler {};

        if (recipe.edges == Edges::Clamp)
        {
            sampler.wrapS = Wrap::ClampToEdge;
            sampler.wrapT = Wrap::ClampToEdge;
        }

        if (needsColour)
        {
            limitColours(maps.colour, recipe);
            textures.colour =
                builder.texture(packColour(maps.colour, colourKey), true, sampler);
        }

        if (needsSurface)
            textures.surface = builder.texture(
                packSurface(maps.occlusion, maps.roughness, maps.metalness, surfaceKey),
                false,
                sampler);

        if (needsNormal)
            textures.normal = builder.texture(
                packNormals(normalsFromHeight(maps.heights, size, 1.f, recipe.edges),
                            normalKey),
                false,
                sampler);
    }

    auto transform = transformFor(recipe);
    textures.colour.transform = transform;
    textures.surface.transform = transform;
    textures.normal.transform = transform;
    return textures;
}

TextureSlot cachedTexture(StageBuilder& builder,
                          const std::string& key,
                          bool srgb,
                          const Sampler& sampler,
                          const std::function<ImageData()>& make)
{
    auto slot = findTexture(builder.getModel(), key, srgb);

    if (slot.textureIndex >= 0)
        return slot;

    auto image = make();
    image.name = key;
    return builder.texture(std::move(image), srgb, sampler);
}

void setTextures(Material& material, const SurfaceTextures& textures)
{
    setTexture(material.baseColourTexture, textures.colour);
    setTexture(material.occlusionTexture, textures.surface);
    setTexture(material.metallicRoughnessTexture, textures.surface);
    setTexture(material.normalTexture, textures.normal);

    // The picture holds the real values: the factors must leave them alone.
    if (textures.surface.textureIndex >= 0)
    {
        material.roughnessFactor = 1.f;
        material.metallicFactor = 1.f;
    }
}

Vec4 tint(const Vec3& colour, float brightness)
{
    auto factor = min(colour / brightness, Vec3 {1.f, 1.f, 1.f});
    return {factor.x, factor.y, factor.z, 1.f};
}

Material dielectric(const std::string& name, const Vec3& colour, float roughness)
{
    auto material = Material {};
    material.name = name;
    material.baseColourFactor = {colour.x, colour.y, colour.z, 1.f};
    material.roughnessFactor = roughness;
    material.metallicFactor = 0.f;
    return material;
}

Material metal(const std::string& name, const Vec3& colour, float roughness)
{
    auto material = dielectric(name, colour, roughness);
    material.metallicFactor = 1.f;
    return material;
}

ClearcoatLayer glossCoat(StageBuilder& builder, float roughness, float strength)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = {0.6f, 0.6f};
    recipe.width = 512;
    recipe.height = 512;
    recipe.hasColour = false;
    recipe.texel = [size = recipe.size](const Vec2& uv)
    {
        auto smudges = Noise::fractal(uv, Noise::cellsOf(size, 0.12f), 4, 11);
        auto wipes =
            Noise::fractal(uv, Noise::cellsOf(size, Vec2 {0.1f, 0.008f}), 2, 12);

        auto texel = SurfaceTexel {};
        texel.roughness = 0.5f + 0.5f * smoothStep(0.f, 0.5f, smudges + 0.3f * wipes);

        // Far steeper than lacquer is, and scaled down by the material, or 8
        // bits would show as steps in the reflections.
        texel.height =
            0.004f * Noise::fractal(uv, Noise::cellsOf(size, 0.06f), 2, 13);
        return texel;
    };

    auto textures = surfaceTextures(builder, "gloss-coat/", recipe);
    auto coat = ClearcoatLayer {};
    coat.factor = strength;
    coat.roughnessFactor = std::clamp(roughness * 1.5f, smoothest, 1.f);
    coat.roughnessTexture = textures.surface;
    coat.normalTexture = textures.normal;
    coat.normalScale = 0.03f;
    return coat;
}
} // namespace Avenger
