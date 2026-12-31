#pragma once

#include "Film/Core/StageBuilder.h"

#include <EACPModels/Model/Mesh.h>

#include <functional>

// What to do with a mesh once it is built. Everything returns a new mesh, so
// calls nest: mirrored(transformed(mesh, at({0.1f, 0.f, 0.f})), Axis::X).
// Tangents are kept right throughout. See docs/claude/kit-shapes.md.
namespace Avenger::Shapes
{
using EACPModels::Bounds;
using EACPModels::Primitive;
using EACPModels::Vector;
using EACPModels::Vertex;

enum class Axis
{
    X,
    Y,
    Z
};

// Placed with at(). A negative scale mirrors, and keeps the mesh right side out.
Primitive transformed(Primitive mesh, const TRS& placement);

// The other hand of a pair: `axis` changes sign.
Primitive mirrored(Primitive mesh, Axis axis);

// One mesh, drawn at once, in one material.
Primitive merged(const Vector<Primitive>& meshes);
void append(Primitive& target, const Primitive& addition);

// Inside out: a room from a box.
Primitive flipped(Primitive mesh);

// Both faces of a one-sided surface.
Primitive twoSided(const Primitive& mesh);

// Bends, tapers or squashes: moves every point, and turns the normals with it.
Primitive deformed(Primitive mesh, const std::function<Vec3(const Vec3&)>& move);

// Edges that turn by more than creaseDegrees stay sharp.
Primitive withSmoothNormals(Primitive mesh, float creaseDegrees = 40.f);
Primitive withFlatNormals(Primitive mesh);

// From the texture coordinates: the tangent runs along u, the bitangent along
// v. The builders and the other operations have already done it.
Primitive withTangents(Primitive mesh);

// A colour at each point, linear, that the material's is multiplied by: blush,
// dirt, a darker underside. Gets the position and the normal.
Primitive coloured(Primitive mesh,
                   const std::function<Vec3(const Vec3&, const Vec3&)>& colour);

// Texture coordinates anew, one unit to `metres`. Planar looks along the
// normal; box picks the nearest of six directions for each triangle; cylinder
// goes around +Y, its seam at the back.
Primitive mapPlanar(Primitive mesh, const Vec3& normal, float metres = 1.f);
Primitive mapBox(Primitive mesh, float metres = 1.f);
Primitive mapCylinder(Primitive mesh, float metres = 1.f);

// Stretches the texture coordinates to 0..1, for one picture over the mesh.
Primitive fitUvs(Primitive mesh);
Primitive scaledUvs(Primitive mesh, const Vec2& factor);

Bounds boundsOf(const Primitive& mesh);
int triangleCount(const Primitive& mesh);

// Positive for a closed mesh that is right side out.
float volumeOf(const Primitive& mesh);
float areaOf(const Primitive& mesh);
} // namespace Avenger::Shapes
