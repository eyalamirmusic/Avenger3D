#include "Film/Graphics/Foam.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <optional>

namespace Avenger
{
namespace
{
// From one bump to the next down a row, and from one row to the next.
constexpr auto alongRow = Vec2 {41.f, 35.5f};
constexpr auto toNextRow = Vec2 {75.f, -5.f};

constexpr auto gap = Rgba {0.014f, 0.016f, 0.021f, 1.f};
constexpr auto lit = Rgba {0.08f, 0.111f, 0.138f, 1.f};
constexpr auto dim = Rgba {0.053f, 0.072f, 0.09f, 1.f};

// How bright the picture is at a point, from 0 to 1.
float lightAt(Vec2 point)
{
    auto x = (point.x - 660.f) / (point.x < 660.f ? 520.f : 760.f);
    auto y = (point.y - 310.f) / (point.y < 310.f ? 420.f : 385.f);
    auto light = 1.f - x * x - y * y;

    // Runs out softly rather than at an edge.
    constexpr auto tail = 0.15f;
    return light > tail ? light : tail * std::exp((light - tail) / tail);
}

Rgba lighted(const Rgba& colour, float light, float alpha = 1.f)
{
    return {colour.r * light, colour.g * light, colour.b * light, alpha};
}

// A number from -1 to 1 that looks random.
float scatter(int row, int bump, std::uint32_t salt)
{
    auto value = static_cast<std::uint32_t>(row + 100) * 73856093u
                 ^ static_cast<std::uint32_t>(bump + 100) * 19349663u ^ salt * 83492791u;
    value ^= value >> 13;
    value *= 1274126177u;
    value ^= value >> 16;
    return static_cast<float>(value & 0xffffu) / 32767.5f - 1.f;
}

// A bump seen from the side: a round nose at the left, its back fading into
// the shadow of the next row at the right.
void drawBump(Canvas& canvas, Vec2 nose, float light, int row, int bump)
{
    auto size = 1.f + 0.07f * scatter(row, bump, 1);
    auto bright = light * (1.f + 0.16f * scatter(row, bump, 2));
    auto at = [&](float x, float y) { return Vec2 {nose.x + x * size, nose.y + y * size}; };
    auto body = Points {at(0.f, 1.f),
                        at(5.f, -9.f),
                        at(18.f, -14.f),
                        at(38.f, -15.f),
                        at(57.f, -9.f),
                        at(76.f, 4.f),
                        at(98.f, 24.f),
                        at(96.f, 42.f),
                        at(70.f, 40.f),
                        at(42.f, 27.f),
                        at(15.f, 16.f),
                        at(3.f, 9.f)};
    auto shadow = Points {};

    for (auto point: body)
        shadow.push_back(point + Vec2 {-3.f, -4.f});

    // Away from the row's noses, square to the way it runs.
    auto across = [&](float distance)
    { return at(distance * 0.65f, distance * -0.76f); };

    // The soft crease that parts it from the bump above.
    canvas.fillCurve(shadow,
                     Paint::linear(across(2.f),
                                   across(26.f),
                                   lighted(gap, light, 0.32f),
                                   lighted(gap, light, 0.f)));
    canvas.fillCurve(body,
                     Paint::linear(across(18.f),
                                   across(40.f),
                                   lighted(dim, bright),
                                   lighted(dim, bright, 0.f)));
    canvas.fillCurve(body,
                     Paint::radial(at(22.f, -4.f),
                                   40.f * size,
                                   {{0.f, lighted(lit, bright, 0.9f)},
                                    {0.45f, lighted(lit, bright, 0.65f)},
                                    {1.f, lighted(lit, bright, 0.f)}}));
}

Canvas paintFoam(const Canvas& like)
{
    auto foam = like.makeLayer();
    foam.clear({0.f, 0.f, 0.f, 1.f});
    foam.fillRect(foam.getBounds(),
                  Paint::radial({640.f, 310.f}, 540.f, gap, {0.f, 0.f, 0.f, 1.f}));

    // Down the rows together, so that every bump lies on the one above it.
    for (int bump = -14; bump < 36; ++bump)
        for (int row = 24; row > -24; --row)
        {
            auto nose = Vec2 {500.f, 30.f} + alongRow * static_cast<float>(bump)
                        + toNextRow * static_cast<float>(row)
                        + Vec2 {3.f * scatter(row, bump, 3), 2.f * scatter(row, bump, 4)};

            if (nose.x < -90.f || nose.x > 1290.f || nose.y < -30.f || nose.y > 750.f)
                continue;

            if (auto light = lightAt(nose + Vec2 {30.f, 0.f}); light > 0.004f)
                drawBump(foam, nose, light, row, bump);
        }

    foam.blur(4.f);
    foam.addGrain({.speckle = 0.05f, .blotches = 0.14f, .size = 1.6f, .seed = 7});
    return foam;
}
} // namespace

void drawFoam(Canvas& canvas, float opacity)
{
    static auto mutex = std::mutex {};
    static auto foam = std::optional<Canvas> {};

    if (opacity <= 0.f)
        return;

    auto lock = std::scoped_lock {mutex};

    if (!foam || foam->getPixelWidth() != canvas.getPixelWidth()
        || foam->getPixelHeight() != canvas.getPixelHeight()
        || foam->getPixelsPerUnit() != canvas.getPixelsPerUnit())
        foam.emplace(paintFoam(canvas));

    canvas.drawCanvas(
        *foam, canvas.getBounds(), {.tint = {1.f, 1.f, 1.f, std::min(opacity, 1.f)}});
}
} // namespace Avenger
