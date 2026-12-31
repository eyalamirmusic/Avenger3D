#include "Film/Kit/Shapes/Sheet.h"

#include "Film/Kit/Shapes/Detail/MeshBuilder.h"
#include "Film/Kit/Shapes/Lathe.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
using Detail::MeshBuilder;

constexpr auto pi = std::numbers::pi_v<float>;

// 0 at `value` 0, 1 from `length` on, round like a quarter of a circle.
float rolled(float value, float length)
{
    if (length <= 0.f)
        return 1.f;

    auto left = 1.f - std::clamp(value / length, 0.f, 1.f);
    return std::sqrt(std::max(1.f - left * left, 0.f));
}
} // namespace

Primitive sheet(float width,
                float depth,
                const HeightFunction& height,
                const SheetSettings& settings)
{
    auto columns = std::max(settings.columns, 1);
    auto rows = std::max(settings.rows, 1);
    auto cellX = width / static_cast<float>(columns);
    auto cellZ = depth / static_cast<float>(rows);
    auto stepX = 0.25f * cellX;
    auto stepZ = 0.25f * cellZ;
    auto builder = MeshBuilder {};

    // Rows go away from the viewer, as on a floor plan.
    auto xAt = [&](int column)
    { return -0.5f * width + cellX * static_cast<float>(column); };
    auto zAt = [&](int row) { return 0.5f * depth - cellZ * static_cast<float>(row); };

    auto normalAt = [&](float x, float z)
    {
        auto acrossX = (height(x + stepX, z) - height(x - stepX, z)) / (2.f * stepX);
        auto acrossZ = (height(x, z + stepZ) - height(x, z - stepZ)) / (2.f * stepZ);
        return normalize(Vec3 {-acrossX, 1.f, -acrossZ});
    };

    auto underside = [&](float x, float z)
    {
        return settings.flatBack ? -settings.thickness
                                 : height(x, z) - settings.thickness;
    };

    builder.grid(columns,
                 rows,
                 [&](int column, int row)
                 {
                     auto x = xAt(column);
                     auto z = zAt(row);
                     builder.vertex({x, height(x, z), z}, normalAt(x, z), {x, -z});
                 });

    if (settings.thickness <= 0.f)
        return builder.finish();

    builder.grid(columns,
                 rows,
                 [&](int column, int row)
                 {
                     auto x = xAt(column);
                     auto z = -zAt(row);
                     auto normal = settings.flatBack ? Vec3 {0.f, -1.f, 0.f}
                                                     : -normalAt(x, z);
                     builder.vertex({x, underside(x, z), z}, normal, {x, z});
                 });

    auto addSide = [&](int count, const Vec3& facing, auto&& placeAt)
    {
        auto axes = Detail::axesAround(facing);

        builder.grid(count,
                     1,
                     [&](int column, int row)
                     {
                         Vec2 place = placeAt(column);
                         auto y = row == 0 ? underside(place.x, place.y)
                                           : height(place.x, place.y);
                         auto position = Vec3 {place.x, y, place.y};
                         builder.vertex(position, facing, axes.project(position));
                     });
    };

    addSide(columns,
            {0.f, 0.f, 1.f},
            [&](int i) { return Vec2 {xAt(i), zAt(0)}; });
    addSide(columns,
            {0.f, 0.f, -1.f},
            [&](int i) { return Vec2 {xAt(columns - i), zAt(rows)}; });
    addSide(rows,
            {1.f, 0.f, 0.f},
            [&](int i) { return Vec2 {xAt(columns), zAt(i)}; });
    addSide(rows,
            {-1.f, 0.f, 0.f},
            [&](int i) { return Vec2 {xAt(0), zAt(rows - i)}; });
    return builder.finish();
}

Primitive tuftedPanel(float width, float depth, const TuftSettings& settings)
{
    const auto& spacing = settings.spacing;

    auto padding = [&](float x, float z)
    {
        auto a = x / spacing.x;
        auto b = z / spacing.y;

        // Folds run where either is a whole number, buttons sit where both are.
        auto across = settings.diamonds ? a + b : a;
        auto along = settings.diamonds ? a - b : b;
        auto sines = std::abs(std::sin(pi * across) * std::sin(pi * along));
        auto cosines = std::cos(pi * across) * std::cos(pi * along);
        auto pillow = std::pow(sines, 0.55f);
        auto pull = std::sqrt(std::max(1.f - cosines * cosines, 0.f));
        return 0.45f * pillow + 0.55f * pull;
    };

    auto height = [&](float x, float z)
    {
        auto border =
            std::min(0.5f * width - std::abs(x), 0.5f * depth - std::abs(z));
        auto roll = rolled(border, settings.edgeRoll);
        return (settings.base + settings.depth * padding(x, z)) * roll;
    };

    auto cellsFor = [&](float size, float gap)
    {
        auto cells = size / gap * static_cast<float>(settings.cellsPerTuft);
        return std::clamp(static_cast<int>(std::lround(cells)), 8, 1000);
    };

    auto thickness = 0.004f;
    auto panel = transformed(sheet(width,
                                   depth,
                                   height,
                                   {.columns = cellsFor(width, spacing.x),
                                    .rows = cellsFor(depth, spacing.y),
                                    .thickness = thickness,
                                    .flatBack = true}),
                             at({0.f, thickness, 0.f}));

    if (settings.buttonRadius <= 0.f)
        return panel;

    auto r = settings.buttonRadius;
    auto button = lathe(smoothProfile({{0.f, -0.6f * r},
                                       {0.8f * r, -0.4f * r},
                                       {r, 0.f},
                                       {0.7f * r, 0.4f * r},
                                       {0.f, 0.55f * r}},
                                      3),
                        {.segments = 16});

    auto countX = static_cast<int>(0.5f * width / spacing.x) + 1;
    auto countZ = static_cast<int>(0.5f * depth / spacing.y) + 1;

    auto addButton = [&](float x, float z)
    {
        auto margin = std::max(settings.edgeRoll, r);

        if (std::abs(x) > 0.5f * width - margin
            || std::abs(z) > 0.5f * depth - margin)
            return;

        append(panel,
               transformed(button, at({x, thickness + height(x, z) + 0.2f * r, z})));
    };

    for (int i = -countX; i <= countX; ++i)
        for (int j = -countZ; j <= countZ; ++j)
        {
            auto x = static_cast<float>(i) * spacing.x;
            auto z = static_cast<float>(j) * spacing.y;
            addButton(x, z);

            if (settings.diamonds)
                addButton(x + 0.5f * spacing.x, z + 0.5f * spacing.y);
        }

    return panel;
}
} // namespace Avenger::Shapes
