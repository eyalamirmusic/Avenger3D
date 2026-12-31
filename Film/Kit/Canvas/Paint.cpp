#include "Film/Kit/Canvas/Paint.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace Avenger
{
namespace
{
// The integral of a wave that is 1 over [0, 1) and -1 over [1, 2).
float squareWaveIntegral(float x)
{
    auto phase = x - 2.f * std::floor(x * 0.5f);
    return phase < 1.f ? phase : 2.f - phase;
}

// That wave averaged over `width` around x.
float softSquareWave(float x, float width)
{
    auto half = std::max(width, 1e-4f) * 0.5f;
    return (squareWaveIntegral(x + half) - squareWaveIntegral(x - half))
           / (2.f * half);
}
} // namespace

Rgba hex(std::uint32_t rgb, float alpha)
{
    auto channel = [rgb](int shift)
    { return static_cast<float>((rgb >> shift) & 0xffu) / 255.f; };

    return {channel(16), channel(8), channel(0), alpha};
}

Rgba mix(const Rgba& from, const Rgba& to, float amount)
{
    auto blend = [amount](float a, float b) { return a + (b - a) * amount; };

    return {blend(from.r, to.r),
            blend(from.g, to.g),
            blend(from.b, to.b),
            blend(from.a, to.a)};
}

Paint::Paint(const Rgba& colour)
    : first(colour)
{
}

Paint Paint::linear(Vec2 from, Vec2 to, GradientStops stops)
{
    auto paint = Paint {Rgba {}};
    auto along = to - from;
    auto lengthSquared = std::max(along.x * along.x + along.y * along.y, 1e-12f);
    paint.kind = Kind::Linear;
    paint.origin = from;
    paint.direction = {along.x / lengthSquared, along.y / lengthSquared};
    paint.stops = std::move(stops);
    return paint;
}

Paint Paint::linear(Vec2 from, Vec2 to, const Rgba& start, const Rgba& end)
{
    return linear(from, to, {{0.f, start}, {1.f, end}});
}

Paint Paint::radial(Vec2 centre, float radius, GradientStops stops)
{
    auto paint = Paint {Rgba {}};
    paint.kind = Kind::Radial;
    paint.origin = centre;
    paint.size = std::max(radius, 1e-6f);
    paint.stops = std::move(stops);
    return paint;
}

Paint Paint::radial(Vec2 centre, float radius, const Rgba& middle, const Rgba& rim)
{
    return radial(centre, radius, {{0.f, middle}, {1.f, rim}});
}

Paint Paint::checkerboard(float cell,
                          const Rgba& first,
                          const Rgba& second,
                          Vec2 origin)
{
    auto paint = Paint {first};
    paint.kind = Kind::Checkerboard;
    paint.second = second;
    paint.origin = origin;
    paint.size = std::max(cell, 1e-6f);
    return paint;
}

Paint Paint::stripes(float width,
                     const Rgba& first,
                     const Rgba& second,
                     float degrees,
                     Vec2 origin)
{
    auto angle = degrees * std::numbers::pi_v<float> / 180.f;
    auto paint = checkerboard(width, first, second, origin);
    paint.kind = Kind::Stripes;
    paint.direction = {std::cos(angle) / paint.size, std::sin(angle) / paint.size};
    return paint;
}

Rgba Paint::colourAlong(float position) const
{
    if (stops.empty())
        return {};

    if (position <= stops.front().position)
        return stops.front().colour;

    for (auto i = std::size_t {1}; i < stops.size(); ++i)
    {
        const auto& before = stops[i - 1];
        const auto& after = stops[i];

        if (position < after.position)
            return mix(before.colour,
                       after.colour,
                       (position - before.position)
                           / (after.position - before.position));
    }

    return stops.back().colour;
}

Rgba Paint::at(Vec2 position, float pixelSize) const
{
    auto offset = position - origin;

    switch (kind)
    {
        case Kind::Plain:
            return first;
        case Kind::Linear:
            return colourAlong(offset.x * direction.x + offset.y * direction.y);
        case Kind::Radial:
            return colourAlong(std::hypot(offset.x, offset.y) / size);
        case Kind::Checkerboard:
        {
            auto wave = softSquareWave(offset.x / size, pixelSize / size)
                        * softSquareWave(offset.y / size, pixelSize / size);
            return mix(second, first, 0.5f + 0.5f * wave);
        }
        case Kind::Stripes:
        {
            auto across = offset.x * direction.x + offset.y * direction.y;
            auto wave = softSquareWave(across, pixelSize / size);
            return mix(second, first, 0.5f + 0.5f * wave);
        }
    }

    return first;
}
} // namespace Avenger
