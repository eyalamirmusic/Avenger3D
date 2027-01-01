#include "Film/Characters/WristSkin.h"

#include "Film/Kit/Shapes/Blob.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

namespace Avenger::Characters
{
namespace
{
using EACPModels::Mat4;
using EACPModels::Primitive;
using EACPModels::Vertex;

// Along the arm in wrist space, for a hand of 0.19 m: the skin's ends, and where
// the rigid parts are cut off under it.
constexpr auto skinStart = -0.036f;
constexpr auto forearmEnd = -0.031f;
constexpr auto palmStart = 0.0105f;
constexpr auto skinEnd = 0.0155f;

// It bends between these.
constexpr auto bendStart = -0.027f;
constexpr auto bendEnd = 0.0115f;

// Up to here it follows the forearm's surface, from there the palm's.
constexpr auto handover = -0.003f;

constexpr auto columns = 48;
constexpr auto rows = 24;

// Over what it lies on, and under it at its very edges.
constexpr auto lift = 0.0004f;

// Traced light sees a skin as it was built, not as it is posed: so it is built
// as a speck inside the forearm, which its joints blow up again.
constexpr auto speck = 0.05f;

// It comes down to its edges slowly, or a step would catch the light.
float liftAt(int row)
{
    auto fromEdge = std::min(row, rows - 1 - row);
    return lift * std::array {-0.5f, 0.15f, 0.4f, 0.7f, 1.f}[static_cast<std::size_t>(
                      std::min(fromEdge, 4))];
}

float smooth(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

struct Hit
{
    float radius = 0.f;
    Vec2 uv;
    Vec3 colour {1.f, 1.f, 1.f};
};

// The outermost point of a mesh in one direction from the arm's axis.
std::optional<Hit> outermost(const Primitive& mesh, float angle, float z)
{
    auto way = Vec3 {std::sin(angle), std::cos(angle), 0.f};
    auto across = Vec3 {way.y, -way.x, 0.f};
    auto best = std::optional<Hit> {};

    for (int i = 0; i + 2 < mesh.indices.size(); i += 3)
    {
        auto corner = [&](int k) -> const Vertex&
        { return mesh.vertices[static_cast<int>(mesh.indices[i + k])]; };
        auto flat = [&](int k)
        {
            const auto& p = corner(k).position;
            return Vec2 {dot(p, across), p.z - z};
        };
        auto a = flat(0);
        auto b = flat(1);
        auto c = flat(2);

        if (std::min({a.y, b.y, c.y}) > 0.f || std::max({a.y, b.y, c.y}) < 0.f)
            continue;

        auto area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);

        if (std::abs(area) < 1e-14f)
            continue;

        auto second = (-a.x * (c.y - a.y) + (c.x - a.x) * a.y) / area;
        auto third = (-(b.x - a.x) * a.y + a.x * (b.y - a.y)) / area;
        auto first = 1.f - second - third;

        if (std::min({first, second, third}) < -1e-3f)
            continue;

        auto radius = first * dot(corner(0).position, way)
                      + second * dot(corner(1).position, way)
                      + third * dot(corner(2).position, way);

        if (radius <= 0.f || (best && best->radius >= radius))
            continue;

        auto hit = Hit {.radius = radius};
        hit.uv = corner(0).uv0 * first + corner(1).uv0 * second + corner(2).uv0 * third;
        auto colourOf = [&](int k)
        {
            const auto& colour = corner(k).colour;
            return Vec3 {colour.x, colour.y, colour.z};
        };
        hit.colour = colourOf(0) * first + colourOf(1) * second + colourOf(2) * third;
        best = hit;
    }

    return best;
}

const Primitive& meshOf(StageBuilder& builder,NodeHandle node)
{
    const auto& model = builder.getModel();
    return model.meshes[model.nodes[node.index].meshIndex].primitives[0];
}

// Gives a node its mesh without the triangles that `isCut` finds. The mesh
// itself stays whole: another hand on the stage may share it.
template <typename IsCut>
void cutMesh(StageBuilder& builder, NodeHandle node, const IsCut& isCut)
{
    auto& model = builder.getModel();
    auto whole = model.nodes[node.index].meshIndex;
    auto name = model.meshes[whole].name + "/cut";

    auto mesh = model.meshes[whole].primitives[0];
    auto material = MaterialHandle {mesh.materialIndex};
    auto indices = mesh.indices;
    mesh.indices.clear();

    for (int i = 0; i + 2 < indices.size(); i += 3)
    {
        auto isGone = true;

        for (int k = 0; k < 3; ++k)
            isGone = isGone
                     && isCut(mesh.vertices[static_cast<int>(indices[i + k])].position);

        if (!isGone)
            for (int k = 0; k < 3; ++k)
                mesh.indices.add(indices[i + k]);
    }

    model.nodes[node.index].meshIndex =
        builder.mesh(name, std::move(mesh), material).index;
}

class WristMaker
{
public:
    WristMaker(const Primitive& forearmToUse, const Primitive& palmToUse, float scaleToUse)
        : forearm(forearmToUse)
        , palm(palmToUse)
        , scale(scaleToUse)
    {
    }

    // In the space of a straight wrist.
    Primitive make()
    {
        measure();

        auto mesh = Primitive {};

        for (int row = 0; row + 1 < rows; ++row)
            for (int column = 0; column < columns; ++column)
                addQuad(mesh, column, row);

        return Shapes::withTangents(std::move(mesh));
    }

private:
    // One row more at either end, for the normals.
    static constexpr auto stored = rows + 2;

    float zOf(int row) const
    {
        return scale
               * std::lerp(skinStart,
                           skinEnd,
                           static_cast<float>(row) / static_cast<float>(rows - 1));
    }

    static float angleOf(int column)
    {
        return 2.f * std::numbers::pi_v<float> * static_cast<float>(column)
               / static_cast<float>(columns);
    }

    static int wrapped(int column) { return (column + columns) % columns; }

    Hit& at(int column, int row)
    {
        return hits[static_cast<std::size_t>((row + 1) * columns + wrapped(column))];
    }

    Vec3 placeOf(int column, int row)
    {
        auto angle = angleOf(column);
        auto radius = at(column, row).radius;
        return {radius * std::sin(angle), radius * std::cos(angle), zOf(row)};
    }

    void measure()
    {
        hits.resize(static_cast<std::size_t>(stored * columns));

        for (int column = 0; column < columns; ++column)
        {
            auto angle = angleOf(column);
            auto last = Hit {.radius = 0.022f * scale};

            for (int row = -1; row <= rows; ++row)
            {
                auto isForearm = zOf(row) < handover * scale;
                auto found = outermost(isForearm ? forearm : palm, angle, zOf(row));
                last = found.value_or(last);
                at(column, row) = last;
            }

            smoothHandover(column);
            continueTexture(column);
        }
    }

    // The two surfaces differ by a few tenths of a millimetre, and the forearm's
    // ends in a dome.
    void smoothHandover(int column)
    {
        auto isNear = [&](int row)
        { return zOf(row) > -0.012f * scale && zOf(row) < 0.008f * scale; };

        for (int pass = 0; pass < 6; ++pass)
        {
            auto before = std::array<Hit, stored> {};

            for (int row = -1; row <= rows; ++row)
                before[static_cast<std::size_t>(row + 1)] = at(column, row);

            for (int row = 0; row < rows; ++row)
            {
                if (!isNear(row))
                    continue;

                auto i = static_cast<std::size_t>(row + 1);
                auto& hit = at(column, row);
                hit.radius = 0.25f * before[i - 1].radius + 0.5f * before[i].radius
                             + 0.25f * before[i + 1].radius;
                hit.colour = before[i - 1].colour * 0.25f + before[i].colour * 0.5f
                             + before[i + 1].colour * 0.25f;
            }
        }
    }

    // The forearm's texture goes on over the wrist, as far as the skin is long.
    void continueTexture(int column)
    {
        auto last = -1;

        while (zOf(last + 1) < -0.006f * scale)
            ++last;

        auto along = at(column, last).uv.y > at(column, -1).uv.y ? 1.f : -1.f;

        for (int row = last + 1; row <= rows; ++row)
        {
            auto step = length(placeOf(column, row) - placeOf(column, row - 1));
            at(column, row).uv = at(column, row - 1).uv + Vec2 {0.f, along * step};
        }
    }

    void addQuad(Primitive& mesh, int column, int row)
    {
        auto left = at(column, row).uv.x;
        auto right = at(column + 1, row).uv.x;

        // Over the texture's own seam, as wide as the piece is.
        constexpr auto seam = 0.03f;
        auto isSeam = std::abs(right - left) > seam;
        auto before = left - at(column - 1, row).uv.x;
        auto first = static_cast<std::uint32_t>(mesh.vertices.size());

        for (auto [x, y]: {std::pair {0, 0}, {1, 0}, {1, 1}, {0, 1}})
        {
            auto vertex = vertexAt(column + x, row + y);

            if (isSeam && x == 1)
                vertex.uv0.x = at(column, row + y).uv.x + before;

            mesh.vertices.add(vertex);
        }

        // The angle runs clockwise seen from the hand.
        for (auto corner: {0u, 2u, 1u, 0u, 3u, 2u})
            mesh.indices.add(first + corner);
    }

    Vertex vertexAt(int column, int row)
    {
        auto around = placeOf(column + 1, row) - placeOf(column - 1, row);
        auto along = placeOf(column, row + 1) - placeOf(column, row - 1);
        const auto& hit = at(column, row);

        auto vertex = Vertex {};
        vertex.normal = normalize(cross(along, around));
        vertex.position = placeOf(column, row) + vertex.normal * (scale * liftAt(row));
        vertex.uv0 = hit.uv;
        vertex.colour = {hit.colour.x, hit.colour.y, hit.colour.z, 1.f};

        auto share = smooth(bendStart * scale, bendEnd * scale, zOf(row));
        vertex.joints[0] = 0;
        vertex.joints[1] = 1;
        vertex.weights = {1.f - share, share, 0.f, 0.f};
        return vertex;
    }

    const Primitive& forearm;
    const Primitive& palm;
    float scale = 1.f;
    std::vector<Hit> hits;
};
} // namespace

void addWristSkin(StageBuilder& builder, const std::string& name, const WristSkin& wrist)
{
    auto toWrist = wrist.wrist.rotation.conjugate();
    auto inWrist = TRS {};
    inWrist.rotation = toWrist;
    inWrist.translation = toWrist * (wrist.wrist.translation * -1.f);

    auto forearm = Shapes::transformed(meshOf(builder, wrist.lowerForearm), inWrist);
    auto palm = meshOf(builder, wrist.palm);
    auto material = MaterialHandle {forearm.materialIndex};
    auto mesh = WristMaker {forearm, palm, wrist.scale}.make();

    for (auto& vertex: mesh.vertices)
        vertex.position = vertex.position * speck;

    mesh.bounds = Shapes::boundsOf(mesh);

    cutMesh(builder,
            wrist.lowerForearm,
            [&](const Vec3& point)
            {
                auto z = (inWrist.translation + inWrist.rotation * point).z;
                return z > forearmEnd * wrist.scale;
            });
    cutMesh(builder,
            wrist.palm,
            [&](const Vec3& point) { return point.z < palmStart * wrist.scale; });

    // Traced light would find a gap instead of the wrist.
    auto core = Vec3 {0.034f, 0.024f, 0.05f} * wrist.scale;
    auto coreMesh = Shapes::blob(core, {.detail = 6});
    auto middle = wrist.wrist;
    middle.translation =
        middle.translation + middle.rotation * Vec3 {0.f, 0.f, -0.011f * wrist.scale};
    builder.add(name + "Core", std::move(coreMesh), material, middle, wrist.lowerForearm);

    auto node =
        builder.add(name + "Skin", std::move(mesh), material, {}, wrist.lowerForearm);

    auto skin = EACPModels::Skin {};
    skin.name = name;
    auto grown = Mat4::scale(1.f / speck);
    skin.joints.add(wrist.lowerForearm.index);
    skin.inverseBindMatrices.add(
        Mat4::fromTRS(wrist.wrist.translation, wrist.wrist.rotation, {1.f, 1.f, 1.f})
        * grown);
    skin.joints.add(wrist.palm.index);
    skin.inverseBindMatrices.add(grown);

    auto& model = builder.getModel();
    model.nodes[node.index].skinIndex = model.skins.size();
    model.skins.add(std::move(skin));
}
} // namespace Avenger::Characters
