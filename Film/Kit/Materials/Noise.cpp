#include "Film/Kit/Materials/Noise.h"

#include <algorithm>
#include <cmath>

namespace Avenger::Noise
{
namespace
{
std::uint32_t hash(int x, int y, std::uint32_t seed)
{
    auto h = static_cast<std::uint32_t>(x) * 0x9e3779b1u;
    h ^= static_cast<std::uint32_t>(y) * 0x85ebca77u + (h >> 15);
    h ^= seed * 0xc2b2ae3du;
    h = (h ^ (h >> 16)) * 0x7feb352du;
    h = (h ^ (h >> 15)) * 0x846ca68bu;
    return h ^ (h >> 16);
}

float toUnit(std::uint32_t bits)
{
    return static_cast<float>(bits >> 8) * (1.f / 16777216.f);
}

int wrapped(int index, int count)
{
    auto rest = index % count;
    return rest < 0 ? rest + count : rest;
}

float smooth(float t)
{
    return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
}

float mix(float a, float b, float amount)
{
    return a + (b - a) * amount;
}

// The cell a point is in, the next one along, and where in the cell it is.
struct Lattice
{
    Lattice(const Vec2& uv, const Cells& cells)
    {
        auto x = uv.x * static_cast<float>(cells.x);
        auto y = uv.y * static_cast<float>(cells.y);
        auto floorX = std::floor(x);
        auto floorY = std::floor(y);
        inside = {x - floorX, y - floorY};
        x0 = wrapped(static_cast<int>(floorX), cells.x);
        y0 = wrapped(static_cast<int>(floorY), cells.y);
        x1 = x0 + 1 == cells.x ? 0 : x0 + 1;
        y1 = y0 + 1 == cells.y ? 0 : y0 + 1;
    }

    Vec2 inside;
    int x0, y0, x1, y1;
};

float slope(std::uint32_t bits, float x, float y)
{
    constexpr auto d = 0.70710678f;
    constexpr float directions[8][2] = {
        {1.f, 0.f}, {-1.f, 0.f}, {0.f, 1.f}, {0.f, -1.f}, {d, d}, {-d, d}, {d, -d}, {-d, -d}};
    const auto& direction = directions[bits >> 29];
    return direction[0] * x + direction[1] * y;
}
} // namespace

Cells cellsOf(const Vec2& size, const Vec2& feature)
{
    auto count = [](float whole, float part)
    { return std::max(1, static_cast<int>(std::lround(whole / part))); };

    return {count(size.x, feature.x), count(size.y, feature.y)};
}

Cells cellsOf(const Vec2& size, float feature)
{
    return cellsOf(size, Vec2 {feature, feature});
}

float randomAt(int x, int y, std::uint32_t seed)
{
    return toUnit(hash(x, y, seed));
}

float value(const Vec2& uv, const Cells& cells, std::uint32_t seed)
{
    auto l = Lattice {uv, cells};
    auto x = smooth(l.inside.x);
    auto low = mix(randomAt(l.x0, l.y0, seed), randomAt(l.x1, l.y0, seed), x);
    auto high = mix(randomAt(l.x0, l.y1, seed), randomAt(l.x1, l.y1, seed), x);
    return mix(low, high, smooth(l.inside.y));
}

float gradient(const Vec2& uv, const Cells& cells, std::uint32_t seed)
{
    auto l = Lattice {uv, cells};
    auto [x, y] = l.inside;
    auto along = smooth(x);
    auto low = mix(slope(hash(l.x0, l.y0, seed), x, y),
                   slope(hash(l.x1, l.y0, seed), x - 1.f, y),
                   along);
    auto high = mix(slope(hash(l.x0, l.y1, seed), x, y - 1.f),
                    slope(hash(l.x1, l.y1, seed), x - 1.f, y - 1.f),
                    along);

    // The sum reaches about 0.7 either way.
    return std::clamp(mix(low, high, smooth(y)) * 1.41421356f, -1.f, 1.f);
}

float fractal(const Vec2& uv,
              const Cells& cells,
              int octaves,
              std::uint32_t seed,
              float gain)
{
    auto sum = 0.f;
    auto total = 0.f;
    auto strength = 1.f;
    auto finer = cells;

    for (int i = 0; i < octaves; ++i)
    {
        sum += gradient(uv, finer, seed + static_cast<std::uint32_t>(i) * 101u)
               * strength;
        total += strength;
        strength *= gain;
        finer = {finer.x * 2, finer.y * 2};
    }

    return total > 0.f ? sum / total : 0.f;
}

Cellular
    cellular(const Vec2& uv, const Cells& cells, std::uint32_t seed, float jitter)
{
    auto x = uv.x * static_cast<float>(cells.x);
    auto y = uv.y * static_cast<float>(cells.y);
    auto floorX = std::floor(x);
    auto floorY = std::floor(y);
    auto insideX = x - floorX;
    auto insideY = y - floorY;
    auto cellX = static_cast<int>(floorX);
    auto cellY = static_cast<int>(floorY);

    auto nearest = 8.f;
    auto second = 8.f;
    auto nearestBits = std::uint32_t {0};

    for (int j = -1; j <= 1; ++j)
    {
        auto row = wrapped(cellY + j, cells.y);

        for (int i = -1; i <= 1; ++i)
        {
            auto bits = hash(wrapped(cellX + i, cells.x), row, seed);
            auto randomX = static_cast<float>(bits & 0xffffu) / 65536.f;
            auto randomY = static_cast<float>(bits >> 16) / 65536.f;
            auto dx =
                static_cast<float>(i) + 0.5f + (randomX - 0.5f) * jitter - insideX;
            auto dy =
                static_cast<float>(j) + 0.5f + (randomY - 0.5f) * jitter - insideY;
            auto squared = dx * dx + dy * dy;

            if (squared < nearest)
            {
                second = nearest;
                nearest = squared;
                nearestBits = bits;
            }
            else if (squared < second)
                second = squared;
        }
    }

    return {std::sqrt(nearest),
            std::sqrt(second),
            toUnit(nearestBits * 0x9e3779b1u)};
}

Vec2 warp(const Vec2& uv,
          const Vec2& amount,
          const Cells& cells,
          int octaves,
          std::uint32_t seed)
{
    return {uv.x + amount.x * fractal(uv, cells, octaves, seed + 7001u),
            uv.y + amount.y * fractal(uv, cells, octaves, seed + 9001u)};
}
} // namespace Avenger::Noise
