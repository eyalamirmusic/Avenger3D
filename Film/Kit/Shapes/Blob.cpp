#include "Film/Kit/Shapes/Blob.h"

#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
using Detail::MeshBuilder;

// Raised to this power, a sum of squares becomes a rounded box.
float powerFor(float boxiness)
{
    return 2.f / (1.f - 0.85f * std::clamp(boxiness, 0.f, 1.f));
}

class BlobSurface
{
public:
    BlobSurface(const Vec3& size, const BlobSettings& settingsToUse)
        : settings(settingsToUse)
        , half(size * 0.5f)
        , side(powerFor(settingsToUse.boxiness))
        , above(powerFor(settingsToUse.boxinessAbove))
    {
    }

    // Where the surface is, in a direction from the middle.
    Vec3 at(const Vec3& direction) const
    {
        auto x = std::abs(direction.x);
        auto y = std::abs(direction.y);
        auto z = std::abs(direction.z);
        auto across =
            std::pow(std::pow(x, above) + std::pow(z, above), 1.f / above);
        auto distance =
            std::pow(std::pow(across, side) + std::pow(y, side), 1.f / side);
        auto unit = direction / distance;

        auto rise = unit.y;
        const auto& end = rise > 0.f ? settings.top : settings.bottom;
        auto share = rise * rise;
        auto up = 0.5f * (rise + 1.f);

        auto point = unit * half;
        point.x *= 1.f + (end.x - 1.f) * share;
        point.z *= 1.f + (end.y - 1.f) * share;
        point += settings.lean * (up * up);

        return settings.deform ? settings.deform(point) : point;
    }

    Vec3 normalAt(const Vec3& direction) const
    {
        constexpr auto step = 2e-3f;
        auto axes = Detail::axesAround(direction);
        auto along = at(direction + axes.across * step)
                     - at(direction - axes.across * step);
        auto up = at(direction + axes.up * step) - at(direction - axes.up * step);
        auto normal = cross(along, up);
        auto size = length(normal);
        return size > 1e-14f ? normal / size : direction;
    }

private:
    const BlobSettings& settings;
    Vec3 half;
    float side = 2.f;
    float above = 2.f;
};
} // namespace

Primitive blob(const Vec3& size, const BlobSettings& settings)
{
    auto surface = BlobSurface {size, settings};
    auto detail = std::max(settings.detail, 2);
    auto builder = MeshBuilder {};

    auto spread = [&](int step)
    {
        auto share = 2.f * static_cast<float>(step) / static_cast<float>(detail);
        return std::tan(0.25f * std::numbers::pi_v<float> * (share - 1.f));
    };

    for (const auto& facing: {Vec3 {0.f, 0.f, 1.f},
                              Vec3 {0.f, 0.f, -1.f},
                              Vec3 {1.f, 0.f, 0.f},
                              Vec3 {-1.f, 0.f, 0.f},
                              Vec3 {0.f, 1.f, 0.f},
                              Vec3 {0.f, -1.f, 0.f}})
    {
        auto axes = Detail::axesAround(facing);

        builder.grid(detail,
                     detail,
                     [&](int column, int row)
                     {
                         auto direction =
                             normalize(facing + axes.across * spread(column)
                                       + axes.up * spread(row));
                         auto position = surface.at(direction);
                         builder.vertex(position,
                                        surface.normalAt(direction),
                                        axes.project(position));
                     });
    }

    return builder.finish();
}

BlendPart BlendPart::soft(float metres) const
{
    auto part = *this;
    part.softness = metres;
    return part;
}

BlendPart BlendPart::carved() const
{
    auto part = *this;
    part.carves = true;
    return part;
}

BlendPart ball(const Vec3& centre, const Vec3& radii, const Quat& rotation)
{
    auto part = BlendPart {};
    part.kind = BlendPart::Kind::Ball;
    part.a = centre;
    part.size = radii;
    part.rotation = rotation;
    return part;
}

BlendPart limb(const Vec3& a, const Vec3& b, float radiusA, float radiusB)
{
    auto part = BlendPart {};
    part.kind = BlendPart::Kind::Limb;
    part.a = a;
    part.b = b;
    part.radiusA = radiusA;
    part.radiusB = radiusB < 0.f ? radiusA : radiusB;
    return part;
}

BlendPart block(const Vec3& centre,
                const Vec3& size,
                float edge,
                const Quat& rotation)
{
    auto part = BlendPart {};
    part.kind = BlendPart::Kind::Block;
    part.a = centre;
    part.size = size * 0.5f;
    part.radiusA = std::min({edge, part.size.x, part.size.y, part.size.z});
    part.rotation = rotation;
    return part;
}

namespace
{
float distanceToBall(const Vec3& point, const Vec3& radii)
{
    auto scaled = length(point / radii);
    auto slope = length(point / (radii * radii));

    if (slope < 1e-9f)
        return -std::min({radii.x, radii.y, radii.z});

    return scaled * (scaled - 1.f) / slope;
}

// A cone between two balls that touches both.
float distanceToLimb(const Vec3& point, const BlendPart& part)
{
    auto axis = part.b - part.a;
    auto lengthSquared = dot(axis, axis);
    auto taper = part.radiusA - part.radiusB;
    auto toPoint = point - part.a;

    if (lengthSquared <= taper * taper + 1e-12f)
        return std::min(length(toPoint) - part.radiusA,
                        length(point - part.b) - part.radiusB);

    auto length2 = std::sqrt(lengthSquared);
    auto along = dot(toPoint, axis) / length2;
    auto beside = std::sqrt(std::max(dot(toPoint, toPoint) - along * along, 0.f));
    auto sine = taper / length2;
    auto cosine = std::sqrt(1.f - sine * sine);
    auto foot = along - beside * sine / cosine;

    if (foot <= 0.f)
        return length(toPoint) - part.radiusA;

    if (foot >= length2)
        return length(point - part.b) - part.radiusB;

    return beside * cosine + along * sine - part.radiusA;
}

float distanceToBlock(const Vec3& point, const Vec3& half, float edge)
{
    auto beyond = Vec3 {std::abs(point.x) - half.x + edge,
                        std::abs(point.y) - half.y + edge,
                        std::abs(point.z) - half.z + edge};
    auto outside = length(max(beyond, Vec3 {}));
    auto inside = std::min(std::max({beyond.x, beyond.y, beyond.z}), 0.f);
    return outside + inside - edge;
}

float distanceTo(const Vec3& point, const BlendPart& part)
{
    if (part.kind == BlendPart::Kind::Limb)
        return distanceToLimb(point, part);

    auto local = part.rotation.conjugate() * (point - part.a);
    return part.kind == BlendPart::Kind::Ball
               ? distanceToBall(local, part.size)
               : distanceToBlock(local, part.size, part.radiusA);
}

float smoothMinimum(float a, float b, float softness)
{
    if (softness <= 0.f)
        return std::min(a, b);

    auto overlap = std::max(softness - std::abs(a - b), 0.f) / softness;
    return std::min(a, b) - overlap * overlap * softness * 0.25f;
}

float reachOf(const BlendPart& part)
{
    return part.kind == BlendPart::Kind::Limb
               ? std::max(part.radiusA, part.radiusB)
               : length(part.size);
}

class Blender
{
public:
    Blender(const Vector<BlendPart>& partsToUse, const BlendSettings& settingsToUse)
        : parts(partsToUse)
        , settings(settingsToUse)
        , cell(std::max(settingsToUse.cell, 1e-4f))
    {
    }

    Primitive build()
    {
        if (!layOutGrid())
            return {};

        sampleGrid();
        placeVertices();
        joinVertices();
        return mapBox(builder.finish());
    }

private:
    float distanceAt(const Vec3& point) const
    {
        auto distance = 1e9f;

        for (const auto& part: parts)
        {
            auto softness =
                part.softness < 0.f ? settings.softness : part.softness;
            auto own = distanceTo(point, part);
            distance = part.carves ? -smoothMinimum(-distance, own, softness)
                                   : smoothMinimum(distance, own, softness);
        }

        return distance;
    }

    Vec3 slopeAt(const Vec3& point) const
    {
        auto step = 0.2f * cell;
        auto slope = Vec3 {};

        for (int axis = 0; axis < 3; ++axis)
        {
            auto offset = Vec3 {};
            offset[axis] = step;
            slope[axis] = (distanceAt(point + offset) - distanceAt(point - offset))
                          / (2.f * step);
        }

        return slope;
    }

    bool layOutGrid()
    {
        auto bounds = Bounds {};

        for (const auto& part: parts)
        {
            if (part.carves)
                continue;

            auto softness = std::max(part.softness, settings.softness);
            auto reach = reachOf(part) + 0.25f * softness;
            auto margin = Vec3 {reach, reach, reach};
            bounds.include(part.a - margin);
            bounds.include(part.a + margin);

            if (part.kind == BlendPart::Kind::Limb)
            {
                bounds.include(part.b - margin);
                bounds.include(part.b + margin);
            }
        }

        if (bounds.empty())
            return false;

        // Keeps a slip of the decimal point from taking all the memory.
        auto size = bounds.size();
        auto largest = std::max({size.x, size.y, size.z});
        cell = std::max(cell, largest / 400.f);

        origin = bounds.minimum - Vec3 {cell, cell, cell} * 1.5f;

        for (int axis = 0; axis < 3; ++axis)
            counts[axis] = static_cast<int>(size[axis] / cell) + 5;

        return true;
    }

    int indexOf(int x, int y, int z) const
    {
        return (z * counts[1] + y) * counts[0] + x;
    }

    Vec3 pointAt(int x, int y, int z) const
    {
        return origin
               + Vec3 {static_cast<float>(x),
                       static_cast<float>(y),
                       static_cast<float>(z)}
                     * cell;
    }

    void sampleGrid()
    {
        distances.resize(counts[0] * counts[1] * counts[2]);

        for (int z = 0; z < counts[2]; ++z)
            for (int y = 0; y < counts[1]; ++y)
                for (int x = 0; x < counts[0]; ++x)
                    distances[indexOf(x, y, z)] = distanceAt(pointAt(x, y, z));
    }

    // One vertex in each cell the surface passes through, moved onto it.
    void placeVertices()
    {
        vertexOfCell.resize(distances.size(), -1);

        for (int z = 0; z + 1 < counts[2]; ++z)
            for (int y = 0; y + 1 < counts[1]; ++y)
                for (int x = 0; x + 1 < counts[0]; ++x)
                    placeVertex(x, y, z);
    }

    void placeVertex(int x, int y, int z)
    {
        auto sum = Vec3 {};
        auto crossings = 0;

        auto valueAt = [&](int corner)
        {
            return distances[indexOf(
                x + (corner & 1), y + ((corner >> 1) & 1), z + ((corner >> 2) & 1))];
        };

        for (int corner = 0; corner < 8; ++corner)
            for (int axis = 0; axis < 3; ++axis)
            {
                if ((corner >> axis) & 1)
                    continue;

                auto low = valueAt(corner);
                auto high = valueAt(corner | (1 << axis));

                if ((low < 0.f) == (high < 0.f))
                    continue;

                auto crossing = Vec3 {static_cast<float>(corner & 1),
                                      static_cast<float>((corner >> 1) & 1),
                                      static_cast<float>((corner >> 2) & 1)};
                crossing[axis] = low / (low - high);
                sum += crossing;
                ++crossings;
            }

        if (crossings == 0)
            return;

        auto start =
            pointAt(x, y, z) + sum * (cell / static_cast<float>(crossings));
        auto point = start;

        for (int i = 0; i < 3; ++i)
        {
            auto slope = slopeAt(point);
            auto steepness = std::max(dot(slope, slope), 0.05f);
            point -= slope * (distanceAt(point) / steepness);
        }

        auto moved = point - start;

        if (length(moved) > 0.5f * cell)
            point = start + normalize(moved) * (0.5f * cell);

        auto slope = slopeAt(point);
        auto normal =
            length(slope) > 1e-5f ? normalize(slope) : Vec3 {0.f, 1.f, 0.f};
        vertexOfCell[indexOf(x, y, z)] = positions.size();
        positions.add(point);
        normals.add(normal);
        builder.vertex(point, normal, {});
    }

    // A quad around every grid line that goes through the surface.
    void joinVertices()
    {
        for (int z = 1; z + 1 < counts[2]; ++z)
            for (int y = 1; y + 1 < counts[1]; ++y)
                for (int x = 1; x + 1 < counts[0]; ++x)
                    for (int axis = 0; axis < 3; ++axis)
                        joinAround(x, y, z, axis);
    }

    void joinAround(int x, int y, int z, int axis)
    {
        auto stepTo = [&](int along) -> int
        {
            return along == 0   ? 1
                   : along == 1 ? counts[0]
                                : counts[0] * counts[1];
        };

        auto here = indexOf(x, y, z);
        auto low = distances[here] < 0.f;
        auto high = distances[here + stepTo(axis)] < 0.f;

        if (low == high)
            return;

        auto second = stepTo((axis + 1) % 3);
        auto third = stepTo((axis + 2) % 3);
        auto corners = EACPModels::Array<int, 4> {vertexOfCell[here - second - third],
                                                  vertexOfCell[here - third],
                                                  vertexOfCell[here],
                                                  vertexOfCell[here - second]};

        if (!low)
            std::swap(corners[1], corners[3]);

        // The shorter diagonal folds the least.
        auto isFirstShorter =
            length(positions[corners[0]] - positions[corners[2]])
            <= length(positions[corners[1]] - positions[corners[3]]);
        auto shift = isFirstShorter ? 0 : 1;

        addTriangle(corners[shift], corners[shift + 1], corners[shift + 2]);
        addTriangle(corners[shift], corners[shift + 2], corners[(shift + 3) % 4]);
    }

    void addTriangle(int a, int b, int c)
    {
        auto face = cross(positions[b] - positions[a], positions[c] - positions[a]);
        auto facing = normals[a] + normals[b] + normals[c];

        auto index = [](int vertex) { return static_cast<Detail::Index>(vertex); };

        if (dot(face, facing) >= 0.f || length(face) < 1e-11f)
        {
            builder.triangle(index(a), index(b), index(c));
            return;
        }

        // In a crease too tight for the cells: shaded flat.
        auto normal = normalize(face);
        builder.triangle(builder.vertex(positions[a], normal, {}),
                         builder.vertex(positions[b], normal, {}),
                         builder.vertex(positions[c], normal, {}));
    }

    const Vector<BlendPart>& parts;
    const BlendSettings& settings;
    float cell = 0.f;
    Vec3 origin;
    EACPModels::Array<int, 3> counts {};
    Vector<float> distances;
    Vector<int> vertexOfCell;
    Vector<Vec3> positions, normals;
    MeshBuilder builder;
};
} // namespace

Primitive blend(const Vector<BlendPart>& parts, const BlendSettings& settings)
{
    return Blender {parts, settings}.build();
}
} // namespace Avenger::Shapes
