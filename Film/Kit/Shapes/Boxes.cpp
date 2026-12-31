#include "Film/Kit/Shapes/Boxes.h"

#include "Film/Kit/Shapes/Detail/Contour.h"
#include "Film/Kit/Shapes/Detail/MeshBuilder.h"
#include "Film/Kit/Shapes/Extrude.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
using Detail::MeshBuilder;

float smallestSide(const Vec3& size)
{
    return std::min({size.x, size.y, size.z});
}

const Vector<Vec3>& boxDirections()
{
    static const auto directions = Vector<Vec3> {{0.f, 0.f, 1.f},
                                                 {0.f, 0.f, -1.f},
                                                 {1.f, 0.f, 0.f},
                                                 {-1.f, 0.f, 0.f},
                                                 {0.f, 1.f, 0.f},
                                                 {0.f, -1.f, 0.f}};
    return directions;
}

// Where a line of vertices runs across one face: the middle of the edge's arc,
// the flat part and the other arc.
struct Step
{
    float inner = 0.f;
    float lean = 0.f;
};

Vector<Step> stepsAcross(float innerHalf, int segments, int flatSteps)
{
    auto steps = Vector<Step> {};

    auto leanAt = [&](int i)
    {
        return std::tan(0.25f * std::numbers::pi_v<float> * static_cast<float>(i)
                        / static_cast<float>(segments));
    };

    for (int i = segments; i > 0; --i)
        steps.add({-innerHalf, -leanAt(i)});

    auto hasFlat = innerHalf > 1e-6f;
    auto flats = hasFlat ? flatSteps : 0;

    for (int i = 0; i <= flats; ++i)
        steps.add({hasFlat ? innerHalf
                                 * (2.f * static_cast<float>(i)
                                        / static_cast<float>(flats)
                                    - 1.f)
                           : 0.f,
                   0.f});

    for (int i = 1; i <= segments; ++i)
        steps.add({innerHalf, leanAt(i)});

    return steps;
}

Primitive
    buildRoundedBox(const Vec3& size, float edge, int segments, int flatSteps)
{
    edge = std::clamp(edge, 0.f, 0.5f * smallestSide(size));
    segments = edge > 0.f ? std::max(segments, 1) : 0;

    auto inner = size * 0.5f - Vec3 {edge, edge, edge};
    auto builder = MeshBuilder {};

    for (const auto& facing: boxDirections())
    {
        auto axes = Detail::axesAround(facing);
        auto halfAcross = std::abs(dot(axes.across, inner));
        auto halfUp = std::abs(dot(axes.up, inner));
        auto columns = stepsAcross(halfAcross, segments, flatSteps);
        auto rows = stepsAcross(halfUp, segments, flatSteps);
        auto depth = std::abs(dot(facing, inner));

        builder.grid(columns.size() - 1,
                     rows.size() - 1,
                     [&](int column, int row)
                     {
                         const auto& x = columns[column];
                         const auto& y = rows[row];
                         auto normal = normalize(axes.across * x.lean
                                                 + axes.up * y.lean + facing);
                         auto position = axes.across * x.inner + axes.up * y.inner
                                         + facing * depth + normal * edge;
                         builder.vertex(position, normal, axes.project(position));
                     });
    }

    return builder.finish();
}
} // namespace

Primitive roundedBox(const Vec3& size, float edge, int segments)
{
    return buildRoundedBox(size, edge, segments, 1);
}

Primitive chamferedBox(const Vec3& size, float edge)
{
    edge = std::clamp(edge, 0.f, 0.49f * smallestSide(size));

    if (edge <= 0.f)
        return buildRoundedBox(size, 0.f, 0, 1);

    auto half = size * 0.5f;
    auto builder = MeshBuilder {};

    // The corner nearest to `signs` of the face along `axis`.
    auto corner = [&](int axis, const Vec3& signs)
    {
        auto point = half - Vec3 {edge, edge, edge};
        point[axis] = half[axis];
        return point * signs;
    };

    for (int axis = 0; axis < 3; ++axis)
    {
        auto second = (axis + 1) % 3;
        auto third = (axis + 2) % 3;

        for (auto side: {-1.f, 1.f})
        {
            auto corners = Vector<Vec3> {};
            auto signs = Vec3 {};
            signs[axis] = side;

            for (auto [b, c]: {std::pair {-1.f, -1.f},
                               std::pair {1.f, -1.f},
                               std::pair {1.f, 1.f},
                               std::pair {-1.f, 1.f}})
            {
                signs[second] = b;
                signs[third] = c;
                corners.add(corner(axis, signs));
            }

            auto outwards = Vec3 {};
            outwards[axis] = side;
            builder.face(corners, outwards);

            // The edge between this face and the next axis's, along the third.
            for (auto other: {-1.f, 1.f})
            {
                auto low = Vec3 {};
                low[axis] = side;
                low[second] = other;
                auto high = low;
                low[third] = -1.f;
                high[third] = 1.f;

                outwards[second] = other;
                builder.face({corner(axis, low),
                              corner(second, low),
                              corner(second, high),
                              corner(axis, high)},
                             outwards);
            }
        }
    }

    for (auto x: {-1.f, 1.f})
        for (auto y: {-1.f, 1.f})
            for (auto z: {-1.f, 1.f})
            {
                auto signs = Vec3 {x, y, z};
                builder.face({corner(0, signs), corner(1, signs), corner(2, signs)},
                             signs);
            }

    return builder.finish();
}

Primitive wedge(const Vec3& size, float edge)
{
    auto h = size * 0.5f;
    auto side = extrude({{-h.z, -h.y}, {h.z, -h.y}, {-h.z, h.y}},
                        size.x,
                        {.edge = edge});

    // The side view's right becomes the front.
    return transformed(std::move(side), at({}, turnY(-90.f)));
}

Primitive frame(const Vec2& outer, float border, float depth, float edge)
{
    auto half = outer * 0.5f;
    border = std::min(border, 0.499f * std::min(outer.x, outer.y));
    edge = std::clamp(edge, 0.f, 0.49f * std::min(border, depth));

    // The bar cut across: x is outwards from its middle, y the depth.
    auto section = Detail::contourPointsFrom(
        rectangleOutline({border, depth}, 0.f));

    for (auto& point: section)
        point.round = edge;

    auto contour = Detail::makeContour(section, true, 30.f, 3);
    auto builder = MeshBuilder {};

    auto addSide = [&](const Vec2& outwards, float reach, float halfLength)
    {
        // The bar's length runs so that outwards x depth points along it.
        auto along = Vec2 {outwards.y, -outwards.x};

        auto add = [&](const Detail::ContourVertex& vertex, float end)
        {
            auto out = vertex.position.x - 0.5f * border;
            auto place = outwards * (reach + out) + along * (end * (halfLength + out));
            auto normal = Vec3 {outwards.x * vertex.normal.x,
                                outwards.y * vertex.normal.x,
                                vertex.normal.y};
            return builder.vertex({place.x, place.y, vertex.position.y},
                                  normal,
                                  {end * (halfLength + out), -vertex.distance});
        };

        for (auto first: contour.segments)
        {
            const auto& low = contour.vertices[first];
            const auto& high = contour.vertices[first + 1];
            builder.quad(
                add(low, -1.f), add(high, -1.f), add(high, 1.f), add(low, 1.f));
        }
    };

    addSide({0.f, 1.f}, half.y, half.x);
    addSide({0.f, -1.f}, half.y, half.x);
    addSide({1.f, 0.f}, half.x, half.y);
    addSide({-1.f, 0.f}, half.x, half.y);
    return builder.finish();
}

Primitive cushion(const Vec3& size, const CushionSettings& settings)
{
    auto mesh =
        buildRoundedBox(size, settings.edge, 6, std::max(settings.detail, 2));
    auto half = size * 0.5f;

    for (auto& vertex: mesh.vertices)
    {
        auto x = vertex.position.x / half.x;
        auto z = vertex.position.z / half.z;
        auto swell = (1.f - x * x) * (1.f - z * z) * settings.puff;
        vertex.position.y += swell * vertex.position.y / half.y;
    }

    mesh.bounds = boundsOf(mesh);
    return withSmoothNormals(std::move(mesh), 180.f);
}
} // namespace Avenger::Shapes
