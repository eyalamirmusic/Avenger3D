#pragma once

#include "Film/Core/StageBuilder.h"
#include "Film/Kit/Materials/FloatImage.h"

#include <bit>
#include <functional>
#include <string>
#include <type_traits>

// How the kit's materials make their textures. To use the materials, include
// Film/Kit/Materials/Materials.h; this is for writing new ones.
namespace Avenger
{
using EACPModels::ClearcoatLayer;
using EACPModels::Material;
using EACPModels::TextureSlot;

// One point of a surface. Colour is linear, height in metres.
struct SurfaceTexel
{
    Vec3 colour {1.f, 1.f, 1.f};
    float roughness = 0.5f;
    float metalness = 0.f;
    float occlusion = 1.f;
    float height = 0.f;
};

// The mean brightness of a colour texture made to be tinted.
inline constexpr auto tintedBrightness = 0.8f;

struct SurfaceRecipe
{
    // What one copy of the textures covers, in metres of UV, and in texels.
    Vec2 size {1.f, 1.f};
    int width = 512;
    int height = 512;

    // Tile repeats from UV (0, 0) on. Clamp is one picture centred on UV (0, 0),
    // its edge going on for ever.
    Edges edges = Edges::Tile;

    // Which pictures to make; the material's own factors stand in for the rest.
    bool hasColour = true;
    bool hasSurface = true;
    bool hasNormal = true;

    // Scales the colours to a mean of `brightness`, for baseColourFactor to tint
    // (see tint()). Lower leaves more room for bright spots, and less for bright
    // tints.
    bool isTinted = false;
    float brightness = tintedBrightness;

    // Swaps u and v, so that a grain running along u runs along v.
    bool isTurned = false;

    // The surface at a texture coordinate, 0 to 1; called from several threads.
    std::function<SurfaceTexel(const Vec2& uv)> texel;
};

struct SurfaceTextures
{
    TextureSlot colour;

    // Occlusion, roughness and metalness.
    TextureSlot surface;
    TextureSlot normal;
};

// Adds the recipe's textures to the stage, or finds those that were added under
// the same key before: the stage's model is the cache. The key must hold every
// parameter that the recipe depends on; textureKey() builds one.
SurfaceTextures surfaceTextures(StageBuilder& builder,
                                const std::string& key,
                                const SurfaceRecipe& recipe);

// As above, for a picture made by something else.
TextureSlot cachedTexture(StageBuilder& builder,
                          const std::string& key,
                          bool srgb,
                          const EACPModels::Sampler& sampler,
                          const std::function<ImageData()>& make);

namespace Detail
{
inline std::string keyPart(const Vec3& value)
{
    auto part = [](float number)
    { return std::to_string(std::bit_cast<std::uint32_t>(number)) + "/"; };
    return part(value.x) + part(value.y) + part(value.z);
}

template <typename T>
std::string keyPart(const T& value)
{
    if constexpr (std::is_same_v<T, float>)
        return std::to_string(std::bit_cast<std::uint32_t>(value)) + "/";
    else
        return std::to_string(static_cast<int>(value)) + "/";
}
} // namespace Detail

template <typename... Parameters>
std::string textureKey(const std::string& name, const Parameters&... parameters)
{
    return ((name + "/") + ... + Detail::keyPart(parameters));
}

// Puts textures into a material's slots; a slot without a texture is left as it
// is, so a large pattern and a fine grain can come from two calls.
void setTextures(Material& material, const SurfaceTextures& textures);

// The factor that makes a tinted texture `colour` on average.
Vec4 tint(const Vec3& colour, float brightness = tintedBrightness);

// A named dielectric with plain factors, to add layers and textures to.
Material dielectric(const std::string& name, const Vec3& colour, float roughness);
Material metal(const std::string& name, const Vec3& colour, float roughness);

// A lacquer or varnish coat, not quite flat and with faint smudges, so that
// its reflections look like a real one's. 0.6 m of UV.
ClearcoatLayer glossCoat(StageBuilder& builder,
                         float roughness = 0.04f,
                         float strength = 1.f);
} // namespace Avenger
