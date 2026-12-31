#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

#include <cstdint>

// How the builders put their meshes together. Not for modellers.
namespace Avenger::Shapes::Detail
{
using Index = std::uint32_t;

// Right and up on a surface seen from outside, as on a wall for a level normal
// and as on a floor plan for an upright one.
struct SurfaceAxes
{
    Vec2 project(const Vec3& point) const
    {
        return {dot(point, across), dot(point, up)};
    }

    Vec3 across, up;
};

SurfaceAxes axesAround(const Vec3& normal);

// The one of the six axis directions closest to `direction`.
Vec3 nearestAxis(const Vec3& direction);

class MeshBuilder
{
public:
    Index vertex(const Vec3& position, const Vec3& normal, const Vec2& uv);

    // Counter-clockwise from outside. Leaves out triangles without an area.
    void triangle(Index a, Index b, Index c);
    void quad(Index a, Index b, Index c, Index d);

    // A flat convex face in any order, turned to face `outwards`, its texture
    // in metres.
    void face(const Vector<Vec3>& corners, const Vec3& outwards);

    // columns by rows of quads. `at(column, row)` adds a vertex; columns run
    // right and rows up, seen from outside.
    template <typename VertexAt>
    void grid(int columns, int rows, VertexAt&& at)
    {
        auto base = static_cast<Index>(mesh.vertices.size());
        auto stride = static_cast<Index>(columns + 1);

        for (int row = 0; row <= rows; ++row)
            for (int column = 0; column <= columns; ++column)
                at(column, row);

        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
            {
                auto low = base + static_cast<Index>(row) * stride
                           + static_cast<Index>(column);
                quad(low, low + 1, low + stride + 1, low + stride);
            }
    }

    // The mesh with its tangents and bounds.
    Primitive finish();

private:
    Primitive mesh;
};
} // namespace Avenger::Shapes::Detail
