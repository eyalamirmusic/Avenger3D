#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger::Shapes::Detail
{
SurfaceAxes axesAround(const Vec3& normal)
{
    auto across = Vec3 {1.f, 0.f, 0.f};

    if (std::abs(normal.y) < 0.999f)
        across = normalize(cross(Vec3 {0.f, 1.f, 0.f}, normal));
    else
        across = normalize(across - normal * normal.x);

    return {across, cross(normal, across)};
}

Vec3 nearestAxis(const Vec3& direction)
{
    auto x = std::abs(direction.x);
    auto y = std::abs(direction.y);
    auto z = std::abs(direction.z);

    if (z >= x && z >= y)
        return {0.f, 0.f, direction.z < 0.f ? -1.f : 1.f};

    if (x >= y)
        return {direction.x < 0.f ? -1.f : 1.f, 0.f, 0.f};

    return {0.f, direction.y < 0.f ? -1.f : 1.f, 0.f};
}

Index MeshBuilder::vertex(const Vec3& position, const Vec3& normal, const Vec2& uv)
{
    auto added = Vertex {};
    added.position = position;
    added.normal = normal;
    added.uv0 = uv;
    mesh.vertices.add(added);
    return static_cast<Index>(mesh.vertices.size() - 1);
}

void MeshBuilder::triangle(Index a, Index b, Index c)
{
    const auto& origin = mesh.vertices[static_cast<int>(a)].position;
    auto edge1 = mesh.vertices[static_cast<int>(b)].position - origin;
    auto edge2 = mesh.vertices[static_cast<int>(c)].position - origin;
    auto longest = std::max({length(edge1), length(edge2), length(edge2 - edge1)});

    // Below a tenth of a micron it is only rounding that gives a triangle its
    // height, as where two corners meet in a pole.
    auto smallestHeight = std::max(1e-7f, longest * 3e-7f);

    if (length(cross(edge1, edge2)) > longest * smallestHeight)
        mesh.indices.add({a, b, c});
}

void MeshBuilder::quad(Index a, Index b, Index c, Index d)
{
    triangle(a, b, c);
    triangle(a, c, d);
}

void MeshBuilder::face(const Vector<Vec3>& corners, const Vec3& outwards)
{
    auto normal =
        normalize(cross(corners[1] - corners[0], corners[2] - corners[0]));
    auto isReversed = dot(normal, outwards) < 0.f;

    if (isReversed)
        normal = -normal;

    auto axes = axesAround(normal);
    auto base = static_cast<Index>(mesh.vertices.size());

    for (const auto& corner: corners)
        vertex(corner, normal, axes.project(corner));

    for (int i = 1; i + 1 < corners.size(); ++i)
    {
        auto next = base + static_cast<Index>(i);

        if (isReversed)
            triangle(base, next + 1, next);
        else
            triangle(base, next, next + 1);
    }
}

Primitive MeshBuilder::finish()
{
    mesh.bounds = boundsOf(mesh);
    return withTangents(std::move(mesh));
}
} // namespace Avenger::Shapes::Detail
