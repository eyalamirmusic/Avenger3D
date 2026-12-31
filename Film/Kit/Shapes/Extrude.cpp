#include "Film/Kit/Shapes/Extrude.h"

#include "Film/Kit/Shapes/Detail/Contour.h"
#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
using Detail::Index;
using Detail::MeshBuilder;

// A line around the shape: how far it is inside the outline, its z, and how far
// the surface there has turned from the side (0) to the front (pi / 2).
struct Ring
{
    float inset = 0.f;
    float z = 0.f;
    float turn = 0.f;
};

void addFlat(MeshBuilder& builder, const Vector<Vec2>& outline, float z, float facing)
{
    auto normal = Vec3 {0.f, 0.f, facing};
    auto axes = Detail::axesAround(normal);
    auto corners = Vector<Index> {};

    for (const auto& point: outline)
    {
        auto position = Vec3 {point.x, point.y, z};
        corners.add(builder.vertex(position, normal, axes.project(position)));
    }

    for (const auto& triangle: Detail::triangulate(outline))
    {
        auto a = corners[triangle[0]];
        auto b = corners[triangle[1]];
        auto c = corners[triangle[2]];

        if (facing > 0.f)
            builder.triangle(a, b, c);
        else
            builder.triangle(a, c, b);
    }
}

void addBand(MeshBuilder& builder,
             const Detail::Contour& contour,
             const Ring& low,
             const Ring& high,
             float distance)
{
    auto rise = std::hypot(high.z - low.z, high.inset - low.inset);

    auto add = [&](const Detail::ContourVertex& vertex, const Ring& ring, float v)
    {
        auto place = vertex.position - vertex.inset * ring.inset;
        auto out = std::cos(ring.turn);
        auto normal = Vec3 {
            vertex.normal.x * out, vertex.normal.y * out, std::sin(ring.turn)};
        return builder.vertex(
            {place.x, place.y, ring.z}, normal, {vertex.distance, v});
    };

    for (auto first: contour.segments)
    {
        const auto& left = contour.vertices[first];
        const auto& right = contour.vertices[first + 1];
        builder.quad(add(left, low, distance),
                     add(right, low, distance),
                     add(right, high, distance + rise),
                     add(left, high, distance + rise));
    }
}

Vector<Vec2> insetOutline(const Detail::Contour& contour, float inset)
{
    auto result = Vector<Vec2> {};

    for (int i = 0; i < contour.outline.size(); ++i)
        result.add(contour.outline[i] - contour.outlineInsets[i] * inset);

    return result;
}
} // namespace

Primitive extrude(const Vector<Vec2>& outline,
                  float thickness,
                  const ExtrudeSettings& settings)
{
    auto points = Detail::contourPointsFrom(outline);

    if (Detail::signedAreaTwice(outline) < 0.f)
        std::reverse(points.begin(), points.end());

    auto contour = Detail::makeContour(points, true, settings.creaseDegrees, 1);
    auto half = thickness * 0.5f;
    auto edge = std::clamp(
        settings.edge, 0.f, settings.backEdge ? 0.499f * thickness : 0.99f * thickness);
    Detail::limitInsets(contour, edge);
    auto steps = std::max(settings.edgeSegments, 1);
    auto backInset = settings.backEdge ? edge : 0.f;
    auto builder = MeshBuilder {};

    auto addEdge = [&](float side)
    {
        auto distance = 0.f;

        for (int i = 0; i < steps; ++i)
        {
            auto ringAt = [&](int step)
            {
                auto turn = 0.5f * std::numbers::pi_v<float>
                            * static_cast<float>(step)
                            / static_cast<float>(steps);
                return Ring {edge * (1.f - std::cos(turn)),
                             side * (half - edge * (1.f - std::sin(turn))),
                             side * turn};
            };

            auto from = ringAt(i);
            auto to = ringAt(i + 1);

            // A single step is a flat cut, not a coarse arc.
            if (steps == 1)
                from.turn = to.turn = side * 0.25f * std::numbers::pi_v<float>;

            auto rise = std::hypot(to.z - from.z, to.inset - from.inset);

            if (side > 0.f)
                addBand(builder, contour, from, to, thickness + distance);
            else
                addBand(builder, contour, to, from, -distance - rise);

            distance += rise;
        }
    };

    addBand(builder,
            contour,
            {0.f, -half + backInset, 0.f},
            {0.f, half - edge, 0.f},
            backInset);

    if (edge > 0.f)
        addEdge(1.f);

    if (backInset > 0.f)
        addEdge(-1.f);

    addFlat(builder, insetOutline(contour, edge), half, 1.f);
    addFlat(builder, insetOutline(contour, backInset), -half, -1.f);
    return builder.finish();
}

Primitive flatShape(const Vector<Vec2>& outline)
{
    auto builder = MeshBuilder {};
    addFlat(builder, outline, 0.f, 1.f);
    return builder.finish();
}
} // namespace Avenger::Shapes
