#include "Film/Props/GuitarParts.h"

#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>
#include <utility>

namespace Avenger::Props::GuitarKit
{
namespace
{
using Shapes::Detail::Index;
using Shapes::Detail::MeshBuilder;

constexpr auto pi = std::numbers::pi_v<float>;

float radians(float degrees)
{
    return degrees * pi / 180.f;
}

float areaTwice(const Vector<Vec2>& outline)
{
    auto area = 0.f;

    for (int i = 0; i < outline.size(); ++i)
    {
        const auto& a = outline[i];
        const auto& b = outline[(i + 1) % outline.size()];
        area += a.x * b.y - b.x * a.y;
    }

    return area;
}

Vec2 rightOf(const Vec2& direction)
{
    return {direction.y, -direction.x};
}
} // namespace

OutlineField::OutlineField(Vector<Vec2> outlineToUse)
    : outline(std::move(outlineToUse))
{
    if (areaTwice(outline) < 0.f)
        std::reverse(outline.begin(), outline.end());

    auto count = outline.size();

    for (int i = 0; i < count; ++i)
    {
        auto before = normalize(outline[i] - outline[(i + count - 1) % count]);
        auto after = normalize(outline[(i + 1) % count] - outline[i]);
        normals.add(normalize(rightOf(before) + rightOf(after)));
    }
}

NearestPoint OutlineField::nearestTo(const Vec2& point) const
{
    auto best = NearestPoint {};
    auto bestSquared = 1e9f;
    auto isInside = false;

    for (int i = 0; i < outline.size(); ++i)
    {
        auto next = (i + 1) % outline.size();
        const auto& a = outline[i];
        const auto& b = outline[next];
        auto side = b - a;
        auto along = std::clamp(
            dot(point - a, side) / std::max(dot(side, side), 1e-12f), 0.f, 1.f);
        auto position = a + side * along;
        auto squared = dot(point - position, point - position);

        if (squared < bestSquared)
        {
            bestSquared = squared;
            best.position = position;
            best.outwards = normalize(lerp(normals[i], normals[next], along));
        }

        if ((a.y > point.y) != (b.y > point.y)
            && point.x < a.x + side.x * (point.y - a.y) / side.y)
            isInside = !isInside;
    }

    best.depth = std::sqrt(bestSquared) * (isInside ? 1.f : -1.f);
    return best;
}

HeightGrid::HeightGrid(const OutlineField& field,
                       float cellToUse,
                       const Height& height,
                       int blurs)
    : cell(cellToUse)
{
    low = {1e9f, 1e9f};
    auto high = Vec2 {-1e9f, -1e9f};

    for (const auto& point: field.getOutline())
    {
        low = min(low, point);
        high = max(high, point);
    }

    low = low - Vec2 {cell, cell} * 2.f;
    columns = static_cast<int>(std::ceil((high.x - low.x) / cell)) + 3;
    rows = static_cast<int>(std::ceil((high.y - low.y) / cell)) + 3;

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto point = pointAt(column, row);
            auto depth = field.nearestTo(point).depth;
            depths.add(depth);
            heights.add(height(point, std::max(depth, 0.f)));
        }

    auto around = [&](const Vector<float>& values, int column, int row)
    {
        return values[indexOf(std::clamp(column, 0, columns - 1),
                              std::clamp(row, 0, rows - 1))];
    };

    for (int blur = 0; blur < blurs; ++blur)
    {
        auto before = heights;

        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
                heights[indexOf(column, row)] =
                    0.5f * around(before, column, row)
                    + 0.125f
                          * (around(before, column - 1, row)
                             + around(before, column + 1, row)
                             + around(before, column, row - 1)
                             + around(before, column, row + 1));
    }

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            slopesX.add((around(heights, column + 1, row)
                         - around(heights, column - 1, row))
                        / (2.f * cell));
            slopesY.add((around(heights, column, row + 1)
                         - around(heights, column, row - 1))
                        / (2.f * cell));
        }
}

Vec2 HeightGrid::pointAt(int column, int row) const
{
    return {low.x + static_cast<float>(column) * cell,
            low.y + static_cast<float>(row) * cell};
}

float HeightGrid::depthAt(int column, int row) const
{
    return depths[indexOf(column, row)];
}

float HeightGrid::sample(const Vector<float>& values, const Vec2& point) const
{
    auto x = std::clamp(
        (point.x - low.x) / cell, 0.f, static_cast<float>(columns) - 1.001f);
    auto y =
        std::clamp((point.y - low.y) / cell, 0.f, static_cast<float>(rows) - 1.001f);
    auto column = static_cast<int>(x);
    auto row = static_cast<int>(y);
    auto across = x - static_cast<float>(column);
    auto up = y - static_cast<float>(row);

    auto lower = std::lerp(
        values[indexOf(column, row)], values[indexOf(column + 1, row)], across);
    auto upper = std::lerp(values[indexOf(column, row + 1)],
                           values[indexOf(column + 1, row + 1)],
                           across);
    return std::lerp(lower, upper, up);
}

float HeightGrid::heightAt(const Vec2& point) const
{
    return sample(heights, point);
}

float HeightGrid::depthAt(const Vec2& point) const
{
    return sample(depths, point);
}

Vec3 HeightGrid::normalAt(const Vec2& point) const
{
    return normalize(Vec3 {-sample(slopesX, point), -sample(slopesY, point), 1.f});
}

namespace
{
// Triangles that always face the way their normals do.
class SkinBuilder
{
public:
    Index vertex(const Vec3& position, const Vec3& normal, const Vec2& uv)
    {
        positions.add(position);
        normals.add(normal);
        return mesh.vertex(position, normal, uv);
    }

    void triangle(Index a, Index b, Index c)
    {
        auto i = static_cast<int>(a);
        auto j = static_cast<int>(b);
        auto k = static_cast<int>(c);
        auto face = cross(positions[j] - positions[i], positions[k] - positions[i]);

        if (dot(face, normals[i] + normals[j] + normals[k]) < 0.f)
            std::swap(b, c);

        mesh.triangle(a, b, c);
    }

    void quad(Index a, Index b, Index c, Index d)
    {
        triangle(a, b, c);
        triangle(a, c, d);
    }

    bool isEmpty() const { return positions.empty(); }
    Primitive finish() { return mesh.finish(); }

private:
    MeshBuilder mesh;
    Vector<Vec3> positions, normals;
};

// A place on the line where the face ends and the rim begins.
struct RimPoint
{
    Vec2 inner, outer, outwards;
};

// The part of a plan deeper inside than `inset`, in triangles, and the line
// around it.
struct Plan
{
    Vector<Vec2> points;
    Vector<std::array<int, 3>> triangles;
    Vector<RimPoint> rim;
};

// More points where the outline turns quickly, as round the tip of a horn, whose
// few points inside the face lie close together.
Vector<RimPoint> refinedRim(const OutlineField& field, const Vector<RimPoint>& rim)
{
    constexpr auto largestTurn = 8.f;
    auto refined = Vector<RimPoint> {};

    for (int i = 0; i < rim.size(); ++i)
    {
        const auto& a = rim[i];
        const auto& b = rim[(i + 1) % rim.size()];
        auto turn = std::acos(std::clamp(dot(a.outwards, b.outwards), -1.f, 1.f));
        auto steps = std::clamp(
            static_cast<int>(std::ceil(turn / radians(largestTurn))), 1, 12);
        refined.add(a);

        for (int step = 1; step < steps; ++step)
        {
            auto along = static_cast<float>(step) / static_cast<float>(steps);
            auto nearest = field.nearestTo(lerp(a.outer, b.outer, along));
            refined.add({lerp(a.inner, b.inner, along), nearest.position, nearest.outwards});
        }
    }

    return refined;
}

Plan makePlan(const OutlineField& field, const HeightGrid& grid, float inset)
{
    auto plan = Plan {};
    auto corners = std::map<int, int> {};
    auto crossings = std::map<std::pair<int, int>, int> {};
    auto rimPoints = std::map<int, RimPoint> {};
    auto nextOnRim = std::map<int, int> {};

    auto depthOf = [&](int column, int row)
    { return grid.depthAt(column, row) - inset; };

    auto idOf = [&](int column, int row) { return row * grid.getColumns() + column; };

    auto cornerAt = [&](int column, int row)
    {
        auto [entry, isNew] = corners.try_emplace(idOf(column, row), plan.points.size());

        if (isNew)
            plan.points.add(grid.pointAt(column, row));

        return entry->second;
    };

    auto crossingBetween = [&](int columnA, int rowA, int columnB, int rowB)
    {
        auto idA = idOf(columnA, rowA);
        auto idB = idOf(columnB, rowB);
        auto key = std::pair {std::min(idA, idB), std::max(idA, idB)};
        auto [entry, isNew] = crossings.try_emplace(key, plan.points.size());

        if (!isNew)
            return entry->second;

        auto from = depthOf(columnA, rowA);
        auto along = std::clamp(from / (from - depthOf(columnB, rowB)), 0.04f, 0.96f);
        auto point =
            lerp(grid.pointAt(columnA, rowA), grid.pointAt(columnB, rowB), along);
        auto nearest = field.nearestTo(point);

        for (int step = 0; step < 2 && nearest.depth > 1e-5f; ++step)
        {
            auto inwards = (point - nearest.position) / nearest.depth;
            point = point + inwards * (inset - nearest.depth);
            nearest = field.nearestTo(point);
        }

        rimPoints[entry->second] = {point, nearest.position, nearest.outwards};
        plan.points.add(point);
        return entry->second;
    };

    for (int row = 0; row + 1 < grid.getRows(); ++row)
        for (int column = 0; column + 1 < grid.getColumns(); ++column)
        {
            constexpr int stepsX[] {0, 1, 1, 0};
            constexpr int stepsY[] {0, 0, 1, 1};
            auto polygon = Vector<int> {};
            auto exits = Vector<int> {};
            auto entries = Vector<int> {};
            auto isFirstCrossingAnEntry = false;

            for (int i = 0; i < 4; ++i)
            {
                auto columnA = column + stepsX[i];
                auto rowA = row + stepsY[i];
                auto columnB = column + stepsX[(i + 1) % 4];
                auto rowB = row + stepsY[(i + 1) % 4];
                auto isIn = depthOf(columnA, rowA) > 0.f;
                auto willBeIn = depthOf(columnB, rowB) > 0.f;

                if (isIn)
                    polygon.add(cornerAt(columnA, rowA));

                if (isIn == willBeIn)
                    continue;

                auto crossing = crossingBetween(columnA, rowA, columnB, rowB);
                polygon.add(crossing);

                if (exits.empty() && entries.empty())
                    isFirstCrossingAnEntry = willBeIn;

                (willBeIn ? entries : exits).add(crossing);
            }

            for (int i = 0; i < exits.size(); ++i)
            {
                auto entry = isFirstCrossingAnEntry ? (i + 1) % entries.size() : i;
                nextOnRim[exits[i]] = entries[entry];
            }

            for (int i = 1; i + 1 < polygon.size(); ++i)
                plan.triangles.add({polygon[0], polygon[i], polygon[i + 1]});
        }

    if (nextOnRim.empty())
        return plan;

    auto start = nextOnRim.begin()->first;
    auto current = start;

    do
    {
        plan.rim.add(rimPoints[current]);
        current = nextOnRim[current];
    } while (current != start
             && plan.rim.size() <= static_cast<int>(nextOnRim.size()));

    plan.rim = refinedRim(field, plan.rim);

    return plan;
}
} // namespace

Slab makeSlab(const Vector<Vec2>& outline, const SlabSettings& settings)
{
    auto field = OutlineField {outline};
    auto front = HeightGrid {field, settings.cell, settings.front, settings.blurs};
    auto back = HeightGrid {field, settings.cell, settings.back, settings.blurs};
    auto plan = makePlan(field, front, settings.frontRim[0].inset);
    auto inset = settings.frontRim[0].inset;

    auto partCount = 1;

    for (const auto& ring: settings.frontRim)
        partCount = std::max(partCount, ring.part + 1);

    auto skins = Vector<SkinBuilder>(partCount);

    auto addFace = [&](const HeightGrid& grid, float facing)
    {
        auto vertices = Vector<Index> {};

        for (const auto& point: plan.points)
            vertices.add(skins[0].vertex({point.x, point.y, grid.heightAt(point)},
                                         grid.normalAt(point) * facing,
                                         point));

        for (const auto& [a, b, c]: plan.triangles)
            skins[0].triangle(vertices[a], vertices[b], vertices[c]);
    };

    addFace(front, 1.f);
    addFace(back, -1.f);

    auto addRingVertex = [&](SkinBuilder& skin,
                             const HeightGrid& grid,
                             float facing,
                             const RimPoint& point,
                             const RimRing& ring)
    {
        auto place = lerp(point.outer, point.inner, ring.inset / inset);
        auto turn = radians(ring.turn);
        auto out = Vec3 {point.outwards.x, point.outwards.y, 0.f};
        auto normal = normalize(grid.normalAt(point.inner) * (facing * std::cos(turn))
                                + out * std::sin(turn));
        return skin.vertex(
            {place.x, place.y, grid.heightAt(point.inner) - ring.down * facing},
            normal,
            {place.x, place.y + ring.down * facing});
    };

    auto addRim = [&](const HeightGrid& grid, float facing, const Vector<RimRing>& rim)
    {
        for (int band = 0; band + 1 < rim.size(); ++band)
        {
            auto& skin = skins[rim[band + 1].part];

            for (int i = 0; i < plan.rim.size(); ++i)
            {
                const auto& a = plan.rim[i];
                const auto& b = plan.rim[(i + 1) % plan.rim.size()];
                skin.quad(addRingVertex(skin, grid, facing, a, rim[band]),
                          addRingVertex(skin, grid, facing, b, rim[band]),
                          addRingVertex(skin, grid, facing, b, rim[band + 1]),
                          addRingVertex(skin, grid, facing, a, rim[band + 1]));
            }
        }
    };

    addRim(front, 1.f, settings.frontRim);
    addRim(back, -1.f, settings.backRim);

    const auto& high = settings.frontRim.back();
    const auto& deep = settings.backRim.back();

    for (int i = 0; i < plan.rim.size(); ++i)
    {
        const auto& a = plan.rim[i];
        const auto& b = plan.rim[(i + 1) % plan.rim.size()];
        skins[0].quad(addRingVertex(skins[0], front, 1.f, a, high),
                      addRingVertex(skins[0], front, 1.f, b, high),
                      addRingVertex(skins[0], back, -1.f, b, deep),
                      addRingVertex(skins[0], back, -1.f, a, deep));
    }

    auto slab = Slab {{}, front, back};

    for (auto& skin: skins)
        slab.parts.add(skin.isEmpty() ? Primitive {} : skin.finish());

    return slab;
}

Vector<RimRing> roundRim(float radius, int segments)
{
    auto rings = Vector<RimRing> {};

    for (int i = 0; i <= segments; ++i)
    {
        auto turn = 90.f * static_cast<float>(i) / static_cast<float>(segments);
        auto angle = radians(turn);
        rings.add({radius * std::max(0.f, 1.f - std::sin(angle)),
                   radius * (1.f - std::cos(angle)),
                   turn,
                   0});
    }

    rings.back().inset = 0.f;
    return rings;
}

Primitive loft(const Vector<Vector<Vec3>>& sections, float creaseDegrees)
{
    auto mesh = Primitive {};
    auto count = sections[0].size();

    auto centreOf = [&](const Vector<Vec3>& section)
    {
        auto sum = Vec3 {};

        for (const auto& point: section)
            sum += point;

        return sum / static_cast<float>(section.size());
    };

    auto add = [&](const Vec3& position, const Vec2& uv)
    {
        auto vertex = Shapes::Vertex {};
        vertex.position = position;
        vertex.uv0 = uv;
        mesh.vertices.add(vertex);
    };

    auto addTriangle = [&](int a, int b, int c)
    {
        const auto& origin = mesh.vertices[a].position;
        auto area = length(cross(mesh.vertices[b].position - origin,
                                 mesh.vertices[c].position - origin));

        if (area > 1e-11f)
            mesh.indices.add({static_cast<Index>(a),
                              static_cast<Index>(b),
                              static_cast<Index>(c)});
    };

    auto travelled = 0.f;

    for (int s = 0; s < sections.size(); ++s)
    {
        if (s > 0)
            travelled += length(centreOf(sections[s]) - centreOf(sections[s - 1]));

        auto around = 0.f;

        for (int i = 0; i <= count; ++i)
        {
            if (i > 0)
                around += length(sections[s][i % count] - sections[s][i - 1]);

            add(sections[s][i % count], {travelled, around});
        }
    }

    auto stride = count + 1;

    for (int s = 0; s + 1 < sections.size(); ++s)
        for (int i = 0; i < count; ++i)
        {
            auto a = s * stride + i;
            addTriangle(a, a + 1, a + stride + 1);
            addTriangle(a, a + stride + 1, a + stride);
        }

    auto addEnd = [&](const Vector<Vec3>& section, bool isLast)
    {
        auto centre = mesh.vertices.size();
        auto middle = centreOf(section);
        add(middle, {0.f, 0.f});

        for (const auto& point: section)
            add(point, {point.y - middle.y + point.x - middle.x, point.z - middle.z});

        for (int i = 0; i < count; ++i)
        {
            auto a = centre + 1 + i;
            auto b = centre + 1 + (i + 1) % count;

            if (isLast)
                addTriangle(centre, a, b);
            else
                addTriangle(centre, b, a);
        }
    };

    addEnd(sections[0], false);
    addEnd(sections.back(), true);

    if (Shapes::volumeOf(mesh) < 0.f)
        for (int i = 0; i + 2 < mesh.indices.size(); i += 3)
            std::swap(mesh.indices[i + 1], mesh.indices[i + 2]);

    mesh = Shapes::withSmoothNormals(std::move(mesh), creaseDegrees);
    return Shapes::transformed(std::move(mesh), {});
}

void Batch::add(MaterialHandle material, Primitive mesh, const TRS& placement)
{
    auto placed = Shapes::transformed(std::move(mesh), placement);

    for (auto& entry: entries)
        if (entry.material.index == material.index)
        {
            Shapes::append(entry.mesh, placed);
            return;
        }

    entries.add({material, std::move(placed)});
}

void Batch::addTo(StageBuilder& builder, const std::string& name, NodeHandle parent)
{
    for (auto& entry: entries)
        builder.add(name, std::move(entry.mesh), entry.material, {}, parent);

    entries.clear();
}

Quat standingAlong(const Vec3& direction)
{
    auto unit = normalize(direction);
    auto axis = cross(Vec3 {0.f, 1.f, 0.f}, unit);

    if (length(axis) < 1e-5f)
        return unit.y > 0.f ? Quat {} : turnX(180.f);

    return Quat::fromAxisAngle(normalize(axis), std::acos(std::clamp(unit.y, -1.f, 1.f)));
}

void addScrew(Batch& batch,
              MaterialHandle metal,
              MaterialHandle slot,
              const TRS& placement,
              float radius)
{
    auto height = radius * 0.42f;
    auto head = Shapes::lathe({{radius, 0.f},
                               {radius * 0.97f, height * 0.35f},
                               {radius * 0.7f, height * 0.85f},
                               {radius * 0.35f, height},
                               {0.f, height}},
                              {.segments = 16, .creaseDegrees = 60.f});
    batch.add(metal, std::move(head), placement);

    for (auto degrees: {20.f, 110.f})
    {
        auto bar = Shapes::chamferedBox(
            {radius * 1.15f, height * 0.3f, radius * 0.26f}, radius * 0.03f);
        auto inHead = Shapes::transformed(
            std::move(bar), at({0.f, height * 0.94f, 0.f}, turnY(degrees)));
        batch.add(slot, std::move(inHead), placement);
    }
}

Primitive fretWire(float halfWidth,
                   float height,
                   const std::function<float(float)>& surface)
{
    constexpr auto steps = 12;
    constexpr auto sides = 7;
    auto sections = Vector<Vector<Vec3>> {};

    for (int step = -1; step <= steps + 1; ++step)
    {
        auto isEnd = step < 0 || step > steps;
        auto along = static_cast<float>(std::clamp(step, 0, steps)) / steps;
        auto reach = halfWidth - (isEnd ? 0.f : 0.0009f);
        auto y = std::lerp(-reach, reach, along);
        auto section = Vector<Vec3> {};

        for (int side = 0; side <= sides; ++side)
        {
            auto angle = pi * static_cast<float>(side) / sides;
            auto rise = height * std::sin(angle) * (isEnd ? 0.25f : 1.f);
            section.add({0.0012f * std::cos(angle), y, surface(y) - 0.0003f + rise});
        }

        sections.add(section);
    }

    return loft(sections, 50.f);
}
} // namespace Avenger::Props::GuitarKit
