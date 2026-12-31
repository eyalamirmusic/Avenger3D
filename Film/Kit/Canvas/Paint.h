#pragma once

#include <EACPModels/Common.h>

#include <cstdint>
#include <vector>

namespace Avenger
{
using EACPModels::Vec2;

// A colour as design tools write it: sRGB values from 0 to 1 and straight
// alpha. Not the linear colours that materials and lights take.
struct Rgba
{
    float r = 0.f;
    float g = 0.f;
    float b = 0.f;
    float a = 1.f;

    Rgba withAlpha(float alpha) const { return {r, g, b, alpha}; }

    bool operator==(const Rgba&) const = default;
};

// hex(0x3a7bff) is #3a7bff.
Rgba hex(std::uint32_t rgb, float alpha = 1.f);

Rgba mix(const Rgba& from, const Rgba& to, float amount);

struct GradientStop
{
    float position = 0.f;
    Rgba colour;
};

using GradientStops = std::vector<GradientStop>;

// What a shape or a text is filled with, placed in the canvas's units: a plain
// colour converts to one by itself.
class Paint
{
public:
    Paint(const Rgba& colour);

    // Beyond their ends, gradients keep the end colours.
    static Paint linear(Vec2 from, Vec2 to, GradientStops stops);
    static Paint linear(Vec2 from, Vec2 to, const Rgba& start, const Rgba& end);
    static Paint radial(Vec2 centre, float radius, GradientStops stops);
    static Paint
        radial(Vec2 centre, float radius, const Rgba& middle, const Rgba& rim);

    // Squares of `cell`, the one right and down of the origin in `first`.
    static Paint checkerboard(float cell,
                              const Rgba& first,
                              const Rgba& second,
                              Vec2 origin = {});

    // Bands of `width` each, upright at 0 degrees and turning clockwise.
    static Paint stripes(float width,
                         const Rgba& first,
                         const Rgba& second,
                         float degrees = 0.f,
                         Vec2 origin = {});

    bool isPlain() const { return kind == Kind::Plain; }

    // pixelSize is how large a pixel is in the canvas's units, which softens
    // the edges of squares and stripes by as much.
    Rgba at(Vec2 position, float pixelSize) const;

private:
    enum class Kind
    {
        Plain,
        Linear,
        Radial,
        Checkerboard,
        Stripes
    };

    Rgba colourAlong(float position) const;

    Kind kind = Kind::Plain;
    Rgba first;
    Rgba second;
    Vec2 origin;

    // Along a gradient or across stripes, divided by the length it repeats or
    // ends at.
    Vec2 direction;
    float size = 1.f;
    GradientStops stops;
};
} // namespace Avenger
