#include "Film/Kit/Shapes/MeshOps.h"

#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

#include <EACPModels/Geometry/MeshProcessing.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>
#include <tuple>

namespace Avenger::Shapes
{
namespace
{
using Index = std::uint32_t;

void swapWinding(Primitive& mesh)
{
    for (int i = 0; i + 2 < mesh.indices.size(); i += 3)
        std::swap(mesh.indices[i + 1], mesh.indices[i + 2]);
}

void refreshBounds(Primitive& mesh)
{
    mesh.bounds = boundsOf(mesh);
}

const Vertex& corner(const Primitive& mesh, int index)
{
    return mesh.vertices[static_cast<int>(mesh.indices[index])];
}

Vec3 faceOf(const Primitive& mesh, int first)
{
    const auto& origin = corner(mesh, first).position;
    return cross(corner(mesh, first + 1).position - origin,
                 corner(mesh, first + 2).position - origin);
}

using TriangleUvs = std::array<Vec2, 3>;

// Gives each corner its own coordinates, and splits the vertices that need two.
template <typename Mapping>
Primitive remapped(Primitive mesh, Mapping&& mapping)
{
    auto vertices = Vector<Vertex> {};
    auto known = std::map<std::tuple<Index, float, float>, Index> {};

    for (int first = 0; first + 2 < mesh.indices.size(); first += 3)
    {
        TriangleUvs uvs = mapping(mesh, first);

        for (int i = 0; i < 3; ++i)
        {
            auto source = mesh.indices[first + i];
            auto uv = uvs[static_cast<std::size_t>(i)];
            auto next = static_cast<Index>(vertices.size());
            auto [found, isNew] = known.try_emplace({source, uv.x, uv.y}, next);

            if (isNew)
            {
                auto vertex = mesh.vertices[static_cast<int>(source)];
                vertex.uv0 = uv;
                vertices.add(vertex);
            }

            mesh.indices[first + i] = found->second;
        }
    }

    mesh.vertices = vertices;
    return withTangents(std::move(mesh));
}
} // namespace

Primitive transformed(Primitive mesh, const TRS& placement)
{
    const auto& scale = placement.scale;
    auto mirrors = scale.x * scale.y * scale.z < 0.f;

    for (auto& vertex: mesh.vertices)
    {
        vertex.position =
            placement.rotation * (vertex.position * scale) + placement.translation;
        vertex.normal = normalize(placement.rotation * (vertex.normal / scale));

        auto along = normalize(placement.rotation * (vertex.tangent.xyz() * scale));
        auto hand = mirrors ? -vertex.tangent.w : vertex.tangent.w;
        vertex.tangent = {along.x, along.y, along.z, hand};
    }

    if (mirrors)
        swapWinding(mesh);

    refreshBounds(mesh);
    return mesh;
}

Primitive mirrored(Primitive mesh, Axis axis)
{
    auto placement = TRS {};
    placement.scale[static_cast<int>(axis)] = -1.f;
    return transformed(std::move(mesh), placement);
}

void append(Primitive& target, const Primitive& addition)
{
    auto base = static_cast<Index>(target.vertices.size());

    target.vertices.reserve(target.vertices.size() + addition.vertices.size());
    target.indices.reserve(target.indices.size() + addition.indices.size());

    for (const auto& vertex: addition.vertices)
        target.vertices.add(vertex);

    for (auto index: addition.indices)
        target.indices.add(base + index);

    target.bounds.include(addition.bounds);
}

Primitive merged(const Vector<Primitive>& meshes)
{
    auto result = Primitive {};

    for (const auto& mesh: meshes)
        append(result, mesh);

    return result;
}

Primitive flipped(Primitive mesh)
{
    swapWinding(mesh);

    for (auto& vertex: mesh.vertices)
    {
        vertex.normal = -vertex.normal;
        vertex.tangent.w = -vertex.tangent.w;
    }

    return mesh;
}

Primitive twoSided(const Primitive& mesh)
{
    return merged({mesh, flipped(mesh)});
}

Primitive deformed(Primitive mesh, const std::function<Vec3(const Vec3&)>& move)
{
    constexpr auto step = 1e-3f;

    for (auto& vertex: mesh.vertices)
    {
        auto [across, up] = Detail::axesAround(vertex.normal);
        auto position = vertex.position;
        auto alongAcross =
            move(position + across * step) - move(position - across * step);
        auto alongUp = move(position + up * step) - move(position - up * step);
        auto normal = cross(alongAcross, alongUp);

        if (length(normal) > 1e-14f)
            vertex.normal = normalize(normal);

        vertex.position = move(position);
    }

    refreshBounds(mesh);
    return withTangents(std::move(mesh));
}

Primitive withSmoothNormals(Primitive mesh, float creaseDegrees)
{
    EACPModels::replaceNormalsWithSmoothNormalsByAngle(mesh, creaseDegrees);
    return withTangents(std::move(mesh));
}

Primitive withFlatNormals(Primitive mesh)
{
    EACPModels::replaceNormalsWithFaceNormals(mesh);
    return withTangents(std::move(mesh));
}

Primitive withTangents(Primitive mesh)
{
    auto alongU = Vector<Vec3>(mesh.vertices.size());
    auto alongV = Vector<Vec3>(mesh.vertices.size());

    for (int first = 0; first + 2 < mesh.indices.size(); first += 3)
    {
        const auto& a = corner(mesh, first);
        auto edge1 = corner(mesh, first + 1).position - a.position;
        auto edge2 = corner(mesh, first + 2).position - a.position;
        auto uv1 = corner(mesh, first + 1).uv0 - a.uv0;
        auto uv2 = corner(mesh, first + 2).uv0 - a.uv0;

        // Left undivided, so big triangles count for more, but for its sign.
        auto turn = uv1.x * uv2.y - uv2.x * uv1.y < 0.f ? -1.f : 1.f;
        auto u = (edge1 * uv2.y - edge2 * uv1.y) * turn;
        auto v = (edge2 * uv1.x - edge1 * uv2.x) * turn;

        for (int i = 0; i < 3; ++i)
        {
            auto index = static_cast<int>(mesh.indices[first + i]);
            alongU[index] += u;
            alongV[index] += v;
        }
    }

    for (int i = 0; i < mesh.vertices.size(); ++i)
    {
        auto& vertex = mesh.vertices[i];
        const auto& normal = vertex.normal;
        auto tangent = alongU[i] - normal * dot(normal, alongU[i]);
        auto size = length(tangent);

        // Nothing to go by, as where the texture is a single point.
        tangent = size > 1e-20f ? tangent / size
                                : Detail::axesAround(normal).across;

        auto hand = dot(cross(normal, tangent), alongV[i]) < 0.f ? -1.f : 1.f;
        vertex.tangent = {tangent.x, tangent.y, tangent.z, hand};
    }

    return mesh;
}

Primitive coloured(Primitive mesh,
                   const std::function<Vec3(const Vec3&, const Vec3&)>& colour)
{
    for (auto& vertex: mesh.vertices)
    {
        auto tint = colour(vertex.position, vertex.normal);
        vertex.colour = {tint.x, tint.y, tint.z, 1.f};
    }

    return mesh;
}

Primitive mapPlanar(Primitive mesh, const Vec3& normal, float metres)
{
    auto axes = Detail::axesAround(normalize(normal));

    for (auto& vertex: mesh.vertices)
        vertex.uv0 = axes.project(vertex.position) / metres;

    return withTangents(std::move(mesh));
}

Primitive mapBox(Primitive mesh, float metres)
{
    return remapped(std::move(mesh),
                    [metres](const Primitive& source, int first)
                    {
                        auto facing = Detail::nearestAxis(faceOf(source, first));
                        auto axes = Detail::axesAround(facing);
                        auto uvs = TriangleUvs {};

                        for (int i = 0; i < 3; ++i)
                            uvs[static_cast<std::size_t>(i)] =
                                axes.project(corner(source, first + i).position)
                                / metres;

                        return uvs;
                    });
}

Primitive mapCylinder(Primitive mesh, float metres)
{
    auto radius = 0.f;

    for (const auto& vertex: mesh.vertices)
        radius = std::max(radius, std::hypot(vertex.position.x, vertex.position.z));

    return remapped(
        std::move(mesh),
        [radius, metres](const Primitive& source, int first)
        {
            constexpr auto pi = std::numbers::pi_v<float>;
            auto middle = (corner(source, first).position
                           + corner(source, first + 1).position
                           + corner(source, first + 2).position)
                          / 3.f;
            auto middleAngle = std::atan2(middle.x, middle.z);
            auto uvs = TriangleUvs {};

            for (int i = 0; i < 3; ++i)
            {
                const auto& position = corner(source, first + i).position;
                auto onAxis = std::hypot(position.x, position.z) < 1e-6f;
                auto angle =
                    onAxis ? middleAngle : std::atan2(position.x, position.z);

                if (angle - middleAngle > pi)
                    angle -= 2.f * pi;
                else if (angle - middleAngle < -pi)
                    angle += 2.f * pi;

                uvs[static_cast<std::size_t>(i)] = {(angle + pi) * radius / metres,
                                                    position.y / metres};
            }

            return uvs;
        });
}

Primitive fitUvs(Primitive mesh)
{
    if (mesh.vertices.empty())
        return mesh;

    auto low = mesh.vertices[0].uv0;
    auto high = low;

    for (const auto& vertex: mesh.vertices)
    {
        low = min(low, vertex.uv0);
        high = max(high, vertex.uv0);
    }

    auto size = max(high - low, Vec2 {1e-9f, 1e-9f});

    for (auto& vertex: mesh.vertices)
        vertex.uv0 = (vertex.uv0 - low) / size;

    return mesh;
}

Primitive scaledUvs(Primitive mesh, const Vec2& factor)
{
    for (auto& vertex: mesh.vertices)
        vertex.uv0 = vertex.uv0 * factor;

    return withTangents(std::move(mesh));
}

Bounds boundsOf(const Primitive& mesh)
{
    auto bounds = Bounds {};

    for (const auto& vertex: mesh.vertices)
        bounds.include(vertex.position);

    return bounds;
}

int triangleCount(const Primitive& mesh)
{
    return mesh.indices.size() / 3;
}

float volumeOf(const Primitive& mesh)
{
    auto middle = boundsOf(mesh).centre();
    auto volume = 0.0;

    for (int first = 0; first + 2 < mesh.indices.size(); first += 3)
        volume +=
            dot(corner(mesh, first).position - middle, faceOf(mesh, first)) / 6.0;

    return static_cast<float>(volume);
}

float areaOf(const Primitive& mesh)
{
    auto area = 0.0;

    for (int first = 0; first + 2 < mesh.indices.size(); first += 3)
        area += length(faceOf(mesh, first)) / 2.0;

    return static_cast<float>(area);
}
} // namespace Avenger::Shapes
