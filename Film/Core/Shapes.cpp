#include "Film/Core/Shapes.h"

#include <EACPModels/Procedural/Quads.h>
#include <EACPModels/Procedural/Sphere.h>

#include <cmath>
#include <numbers>

namespace Avenger
{
using namespace EACPModels;

namespace
{
std::uint32_t addVertex(Primitive& primitive, const Vertex& vertex)
{
    primitive.vertices.add(vertex);
    primitive.bounds.include(vertex.position);
    return static_cast<std::uint32_t>(primitive.vertices.size() - 1);
}

void addTriangle(Primitive& primitive,
                 std::uint32_t a,
                 std::uint32_t b,
                 std::uint32_t c)
{
    primitive.indices.add(a);
    primitive.indices.add(b);
    primitive.indices.add(c);
}

Vec3 aroundY(int segment, int segments)
{
    auto turn = static_cast<float>(segment) / static_cast<float>(segments);
    auto angle = 2.f * std::numbers::pi_v<float> * turn;
    return {std::sin(angle), 0.f, std::cos(angle)};
}

// A disk facing up or down.
void addCap(Primitive& primitive, float radius, float y, float facing, int segments)
{
    auto vertex = Vertex {};
    vertex.normal = {0.f, facing, 0.f};
    vertex.tangent = {1.f, 0.f, 0.f, 1.f};
    vertex.position = {0.f, y, 0.f};
    vertex.uv0 = {0.5f, 0.5f};
    auto centre = addVertex(primitive, vertex);

    for (int i = 0; i <= segments; ++i)
    {
        auto out = aroundY(i, segments);
        vertex.position = out * radius + Vec3 {0.f, y, 0.f};
        vertex.uv0 = {0.5f + out.x * 0.5f, 0.5f + out.z * facing * 0.5f};
        addVertex(primitive, vertex);
    }

    for (int i = 0; i < segments; ++i)
    {
        auto here = centre + 1 + static_cast<std::uint32_t>(i);

        if (facing > 0.f)
            addTriangle(primitive, centre, here, here + 1);
        else
            addTriangle(primitive, centre, here + 1, here);
    }
}
} // namespace

Primitive makeBox(const Vec3& size)
{
    auto h = size * 0.5f;
    auto right = Vec3 {size.x, 0.f, 0.f};
    auto up = Vec3 {0.f, size.y, 0.f};
    auto front = Vec3 {0.f, 0.f, size.z};

    auto box = Primitive {};
    appendParallelogram(box, {-h.x, -h.y, h.z}, right, up);
    appendParallelogram(box, {h.x, -h.y, -h.z}, right * -1.f, up);
    appendParallelogram(box, {h.x, -h.y, h.z}, front * -1.f, up);
    appendParallelogram(box, {-h.x, -h.y, -h.z}, front, up);
    appendParallelogram(box, {-h.x, h.y, h.z}, right, front * -1.f);
    appendParallelogram(box, {-h.x, -h.y, -h.z}, right, front);
    return box;
}

Primitive makeSphere(float radius, int segments)
{
    return makeUvSphere(
        {.radius = radius, .segments = segments, .rings = segments / 2});
}

Primitive makeFloor(float width, float depth)
{
    auto floor = Primitive {};
    appendParallelogram(floor,
                        {-width * 0.5f, 0.f, depth * 0.5f},
                        {width, 0.f, 0.f},
                        {0.f, 0.f, -depth});
    return floor;
}

Primitive makeCylinder(float radius, float height, int segments, float topRadius)
{
    auto rimRadius = topRadius < 0.f ? radius : topRadius;
    auto cylinder = Primitive {};

    for (int i = 0; i <= segments; ++i)
    {
        auto out = aroundY(i, segments);
        auto u = static_cast<float>(i) / static_cast<float>(segments);

        auto vertex = Vertex {};
        vertex.normal = normalize(out * height + Vec3 {0.f, radius - rimRadius, 0.f});
        vertex.tangent = {out.z, 0.f, -out.x, 1.f};

        vertex.position = out * radius;
        vertex.uv0 = {u, 0.f};
        addVertex(cylinder, vertex);

        vertex.position = out * rimRadius + Vec3 {0.f, height, 0.f};
        vertex.uv0 = {u, 1.f};
        addVertex(cylinder, vertex);
    }

    for (int i = 0; i < segments; ++i)
    {
        auto foot = static_cast<std::uint32_t>(i) * 2;
        addTriangle(cylinder, foot, foot + 2, foot + 3);
        addTriangle(cylinder, foot, foot + 3, foot + 1);
    }

    if (rimRadius > 0.f)
        addCap(cylinder, rimRadius, height, 1.f, segments);

    if (radius > 0.f)
        addCap(cylinder, radius, 0.f, -1.f, segments);

    return cylinder;
}
} // namespace Avenger
