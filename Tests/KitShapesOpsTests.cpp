#include "Film/Kit/Shapes/Shapes.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Shapes;

namespace
{
bool isNear(float a, float b)
{
    return std::abs(a - b) < 1e-3f;
}

bool isNear(const Vec3& a, const Vec3& b)
{
    return length(a - b) < 1e-3f;
}

int countInsideOut(const Primitive& mesh)
{
    auto wrong = 0;

    for (int i = 0; i < mesh.indices.size(); i += 3)
    {
        auto at = [&](int k) -> const Vertex&
        { return mesh.vertices[static_cast<int>(mesh.indices[i + k])]; };
        auto face = cross(at(1).position - at(0).position,
                          at(2).position - at(0).position);

        if (dot(face, at(0).normal + at(1).normal + at(2).normal) < 0.f)
            ++wrong;
    }

    return wrong;
}

Vec2 uvSpan(const Primitive& mesh, const Vec3& facing)
{
    auto low = Vec2 {1e9f, 1e9f};
    auto high = low * -1.f;

    for (const auto& vertex: mesh.vertices)
        if (dot(vertex.normal, facing) > 0.999f)
        {
            low = min(low, vertex.uv0);
            high = max(high, vertex.uv0);
        }

    return high - low;
}
} // namespace

auto placed = test("KitShapesOps/transformedKeepsTheMeshRightSideOut") = []
{
    auto box = roundedBox({0.4f, 0.2f, 0.2f}, 0.02f);
    auto placement = at({1.f, 0.f, 0.f}, turnZ(90.f));
    placement.scale = {2.f, 1.f, -1.f};

    auto moved = transformed(box, placement);
    check(countInsideOut(moved) == 0);
    check(isNear(volumeOf(moved), 2.f * volumeOf(box)));
    check(isNear(moved.bounds.minimum, {0.9f, -0.4f, -0.1f}));
    check(isNear(moved.bounds.maximum, {1.1f, 0.4f, 0.1f}));

    auto hand = mirrored(transformed(box, at({1.f, 0.f, 0.f})), Axis::X);
    check(countInsideOut(hand) == 0);
    check(isNear(hand.bounds.centre(), {-1.f, 0.f, 0.f}));
    check(hand.vertices[0].tangent.w == -box.vertices[0].tangent.w);
};

auto merging = test("KitShapesOps/mergedAddsUp") = []
{
    auto box = chamferedBox({0.2f, 0.2f, 0.2f}, 0.01f);
    auto both = merged({box, transformed(box, at({1.f, 0.f, 0.f}))});
    check(triangleCount(both) == 2 * triangleCount(box));
    check(isNear(both.bounds.size(), {1.2f, 0.2f, 0.2f}));
    check(isNear(volumeOf(both), 2.f * volumeOf(box)));
};

auto flipping = test("KitShapesOps/flippedTurnsInsideOut") = []
{
    auto box = chamferedBox({1.f, 1.f, 1.f}, 0.01f);
    auto room = flipped(box);
    check(isNear(volumeOf(room), -volumeOf(box)));
    check(countInsideOut(room) == 0);
    check(triangleCount(twoSided(box)) == 2 * triangleCount(box));
};

auto normals = test("KitShapesOps/normalsObeyTheCrease") = []
{
    auto box = roundedBox({1.f, 1.f, 1.f}, 0.f);
    auto creased = withSmoothNormals(box, 40.f);
    auto smooth = withSmoothNormals(box, 100.f);

    for (const auto& vertex: creased.vertices)
        check(isNear(
            std::max({std::abs(vertex.normal.x),
                      std::abs(vertex.normal.y),
                      std::abs(vertex.normal.z)}),
            1.f));

    for (const auto& vertex: smooth.vertices)
        check(isNear(vertex.normal, normalize(vertex.position)));

    auto facets = withFlatNormals(capsule(0.1f, 0.2f));
    check(countInsideOut(facets) == 0);
};

auto uvs = test("KitShapesOps/oneMetreIsOneTextureUnit") = []
{
    auto front = Vec3 {0.f, 0.f, 1.f};
    auto up = Vec3 {0.f, 1.f, 0.f};

    for (const auto& box: {roundedBox({1.f, 1.f, 1.f}, 0.f),
                           mapBox(roundedBox({1.f, 1.f, 1.f}, 0.f)),
                           extrude({{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}},
                                   1.f)})
        for (const auto& facing: {front, up, -front, -up})
        {
            auto span = uvSpan(box, facing);
            check(isNear(span.x, 1.f));
            check(isNear(span.y, 1.f));
        }

    auto half = uvSpan(mapPlanar(roundedBox({1.f, 1.f, 1.f}, 0.f), front, 2.f), front);
    check(isNear(half.x, 0.5f));

    auto drum = mapCylinder(tube(0.5f, 0.1f, 1.f));
    auto low = Vec2 {1e9f, 1e9f};
    auto high = low * -1.f;

    for (const auto& vertex: drum.vertices)
    {
        low = min(low, vertex.uv0);
        high = max(high, vertex.uv0);
    }

    check(std::abs(high.x - low.x - 3.1416f) < 0.01f);
    check(isNear(high.y - low.y, 1.f));

    auto fitted = fitUvs(roundedBox({3.f, 1.f, 1.f}, 0.f));

    for (const auto& vertex: fitted.vertices)
        check(vertex.uv0.x >= 0.f && vertex.uv0.x <= 1.f);
};

auto deforming = test("KitShapesOps/deformedTurnsNormalsToo") = []
{
    auto sheared = deformed(roundedBox({1.f, 1.f, 1.f}, 0.f),
                            [](const Vec3& point)
                            { return Vec3 {point.x + point.y, point.y, point.z}; });
    check(countInsideOut(sheared) == 0);

    auto leans = false;

    for (const auto& vertex: sheared.vertices)
        if (isNear(vertex.normal, normalize(Vec3 {1.f, -1.f, 0.f})))
            leans = true;

    check(leans);
};

auto colouring = test("KitShapesOps/colouredPaintsVertices") = []
{
    auto painted = coloured(capsule(0.1f, 0.3f),
                            [](const Vec3& position, const Vec3&)
                            { return Vec3 {position.y > 0.1f ? 1.f : 0.f, 0.f, 0.f}; });

    for (const auto& vertex: painted.vertices)
        check(vertex.colour.x == (vertex.position.y > 0.1f ? 1.f : 0.f));
};

auto curves = test("KitShapesOps/curvesPassThroughTheirPoints") = []
{
    auto points = Vector<Vec3> {
        {0.f, 0.f, 0.f}, {0.1f, 0.4f, 0.f}, {0.5f, 0.2f, 0.3f}, {0.6f, 0.f, 0.f}};
    auto curve = smoothCurve(points, 10);
    check(curve.size() == 31);

    for (int i = 0; i < points.size(); ++i)
        check(isNear(curve[i * 10], points[i]));

    auto cable = hangingCable({0.f, 1.f, 0.f}, {1.f, 1.f, 0.f}, 0.2f, 20);
    check(isNear(cable[10], {0.5f, 0.8f, 0.f}));

    auto corner = roundedPath({{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {1.f, 1.f, 0.f}}, 0.2f);

    for (const auto& point: corner)
        if (point.x > 0.8f && point.y < 0.2f)
            check(isNear(length(point - Vec3 {0.8f, 0.2f, 0.f}), 0.2f));

    auto rectangle = rectangleOutline({1.f, 0.6f}, 0.1f);
    check(isNear(areaOf(flatShape(rectangle)), 0.6f - 0.04f + 0.0314f));
};
