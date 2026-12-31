#include "Film/Kit/Shapes/Foam.h"

#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

#include <algorithm>
#include <cmath>

namespace Avenger::Shapes
{
namespace
{
using Detail::MeshBuilder;

int cellsAcross(float size, float cell)
{
    return std::max(static_cast<int>(std::lround(size / cell)), 1);
}

void addSlab(MeshBuilder& builder, const Vec2& half, float base)
{
    builder.face({{-half.x, -half.y, 0.f},
                  {half.x, -half.y, 0.f},
                  {half.x, half.y, 0.f},
                  {-half.x, half.y, 0.f}},
                 {0.f, 0.f, -1.f});

    if (base <= 0.f)
        return;

    for (auto side: {-1.f, 1.f})
    {
        auto x = side * half.x;
        auto y = side * half.y;
        builder.face(
            {{x, -half.y, 0.f}, {x, half.y, 0.f}, {x, half.y, base}, {x, -half.y, base}},
            {side, 0.f, 0.f});
        builder.face(
            {{-half.x, y, 0.f}, {half.x, y, 0.f}, {half.x, y, base}, {-half.x, y, base}},
            {0.f, side, 0.f});
    }
}
} // namespace

Primitive pyramidFoam(const Vec2& size, const FoamSettings& settings)
{
    auto columns = cellsAcross(size.x, settings.cell);
    auto rows = cellsAcross(size.y, settings.cell);
    auto half = Vec2 {size.x / static_cast<float>(columns),
                      size.y / static_cast<float>(rows)}
                * 0.5f;
    auto tip = half * std::clamp(settings.tip, 0.f, 0.9f);
    auto top = settings.base + settings.depth;
    auto builder = MeshBuilder {};

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto middle =
                Vec2 {static_cast<float>(2 * column + 1) * half.x - 0.5f * size.x,
                      static_cast<float>(2 * row + 1) * half.y - 0.5f * size.y};

            auto corner = [&](const Vec2& reach, float x, float y, float z)
            { return Vec3 {middle.x + reach.x * x, middle.y + reach.y * y, z}; };

            auto addSide = [&](const Vec2& from, const Vec2& to)
            {
                auto corners =
                    Vector<Vec3> {corner(half, from.x, from.y, settings.base),
                                  corner(half, to.x, to.y, settings.base)};

                if (settings.tip > 0.f)
                    corners.add({corner(tip, to.x, to.y, top),
                                 corner(tip, from.x, from.y, top)});
                else
                    corners.add(corner(tip, 0.f, 0.f, top));

                auto out = (from + to) * 0.5f;
                builder.face(corners, {out.x, out.y, 0.f});
            };

            addSide({-1.f, -1.f}, {1.f, -1.f});
            addSide({1.f, -1.f}, {1.f, 1.f});
            addSide({1.f, 1.f}, {-1.f, 1.f});
            addSide({-1.f, 1.f}, {-1.f, -1.f});

            if (settings.tip > 0.f)
                builder.face({corner(tip, -1.f, -1.f, top),
                              corner(tip, 1.f, -1.f, top),
                              corner(tip, 1.f, 1.f, top),
                              corner(tip, -1.f, 1.f, top)},
                             {0.f, 0.f, 1.f});
        }

    if (settings.closed)
        addSlab(builder, size * 0.5f, settings.base);

    return builder.finish();
}

Primitive wedgeFoam(const Vec2& size, const FoamSettings& settings)
{
    auto columns = cellsAcross(size.x, settings.cell);
    auto halfCell = 0.5f * size.x / static_cast<float>(columns);
    auto tip = halfCell * std::clamp(settings.tip, 0.f, 0.9f);
    auto y = 0.5f * size.y;
    auto base = settings.base;
    auto top = base + settings.depth;
    auto builder = MeshBuilder {};

    for (int column = 0; column < columns; ++column)
    {
        auto x = static_cast<float>(2 * column + 1) * halfCell - 0.5f * size.x;

        for (auto side: {-1.f, 1.f})
            builder.face({{x + side * halfCell, -y, base},
                          {x + side * halfCell, y, base},
                          {x + side * tip, y, top},
                          {x + side * tip, -y, top}},
                         {side, 0.f, 0.f});

        if (tip > 0.f)
            builder.face(
                {{x - tip, -y, top}, {x + tip, -y, top}, {x + tip, y, top}, {x - tip, y, top}},
                {0.f, 0.f, 1.f});

        if (!settings.closed)
            continue;

        for (auto end: {-1.f, 1.f})
        {
            auto corners = Vector<Vec3> {{x - halfCell, end * y, base},
                                         {x + halfCell, end * y, base},
                                         {x + tip, end * y, top}};

            if (tip > 0.f)
                corners.add({x - tip, end * y, top});

            builder.face(corners, {0.f, end, 0.f});
        }
    }

    if (settings.closed)
        addSlab(builder, size * 0.5f, base);

    return builder.finish();
}
} // namespace Avenger::Shapes
