#pragma once

#include <EACPModels/Model/Texture.h>

#include <algorithm>
#include <functional>
#include <string>

namespace Avenger
{
using EACPModels::ImageData;
using EACPModels::Vec2;
using EACPModels::Vec3;
using EACPModels::Vec4;

// Numbers in a grid, row 0 at v = 0.
template <typename T>
struct Grid
{
    Grid() = default;

    Grid(int widthToUse, int heightToUse, const T& fill = {})
        : width(widthToUse)
        , height(heightToUse)
    {
        texels.resize(width * height, fill);
    }

    T& at(int x, int y) { return texels[y * width + x]; }
    const T& at(int x, int y) const { return texels[y * width + x]; }

    int width = 0;
    int height = 0;
    EACPModels::Vector<T> texels;
};

using FloatImage = Grid<float>;
using ColourImage = Grid<Vec3>;

enum class Edges
{
    Tile,
    Clamp
};

// Calls work(row) for every row, on all of the machine's cores. Rows must not
// depend on each other.
void forEachRow(int rows, const std::function<void(int)>& work);

// Tangent-space normals from heights in metres on a texture that covers `size`
// metres, so the slopes are real ones; strength 1 leaves them so, 2 doubles
// them. +X is along u and +Y along v: the bitangent of makeBox and makeFloor.
ColourImage normalsFromHeight(const FloatImage& heights,
                              const Vec2& size,
                              float strength = 1.f,
                              Edges edges = Edges::Tile);

// Colours at positions from 0 to 1, in order, and smooth between them.
class ColourRamp
{
public:
    struct Stop
    {
        float position = 0.f;
        Vec3 colour;
    };

    ColourRamp(std::initializer_list<Stop> stopsToUse);

    Vec3 at(float position) const;

private:
    EACPModels::Vector<Stop> stops;
};

// 0 below `from`, 1 above `to` and smooth between them; `from` may be the
// larger one.
inline float smoothStep(float from, float to, float value)
{
    auto t = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}

float luminance(const Vec3& colour);

// The 8-bit pictures the renderer reads. Colours are linear and stored as sRGB:
// pass srgb = true to StageBuilder::texture for them, false for the others.
ImageData packColour(const ColourImage& linear, const std::string& name);

// Occlusion in red, roughness in green, metalness in blue: one picture for both
// occlusionTexture and metallicRoughnessTexture.
ImageData packSurface(const FloatImage& occlusion,
                      const FloatImage& roughness,
                      const FloatImage& metalness,
                      const std::string& name);

ImageData packNormals(const ColourImage& normals, const std::string& name);

float decodeSrgb(float encoded);
} // namespace Avenger
