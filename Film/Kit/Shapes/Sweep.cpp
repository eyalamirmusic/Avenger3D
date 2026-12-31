#include "Film/Kit/Shapes/Sweep.h"

#include "Film/Kit/Shapes/Detail/Contour.h"
#include "Film/Kit/Shapes/Detail/MeshBuilder.h"
#include "Film/Kit/Shapes/Detail/Spline.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
using Detail::Index;
using Detail::MeshBuilder;

constexpr auto pi = std::numbers::pi_v<float>;

// One place along the path, with the section's axes there.
struct Station
{
    Vec3 centre;
    float scale = 1.f;
    float distance = 0.f;
    Vec3 forward, right, up;

    Vec3 place(const Vec2& point) const
    {
        return centre + right * point.x + up * point.y;
    }

    Vec3 direct(const Vec2& vector) const
    {
        return right * vector.x + up * vector.y;
    }
};

float scaleAt(const Vector<float>& scales, int index, int count)
{
    if (scales.empty())
        return 1.f;

    if (scales.size() == 1 || count < 2)
        return scales[0];

    auto place = static_cast<float>(index)
                 * static_cast<float>(scales.size() - 1)
                 / static_cast<float>(count - 1);
    auto low = std::min(static_cast<int>(place), scales.size() - 2);
    return lerp(Vec2 {scales[low], 0.f},
                Vec2 {scales[low + 1], 0.f},
                place - static_cast<float>(low))
        .x;
}

Vector<Vec4> samplePath(const Vector<Vec3>& path, const SweepSettings& settings)
{
    auto points = Vector<Vec4> {};

    for (int i = 0; i < path.size(); ++i)
    {
        const auto& point = path[i];

        if (points.empty() || length(points.back().xyz() - point) > 1e-6f)
            points.add({point.x,
                        point.y,
                        point.z,
                        scaleAt(settings.scales, i, path.size())});
    }

    if (settings.closed && points.size() > 2
        && length(points.back().xyz() - points[0].xyz()) < 1e-6f)
        points.pop_back();

    if (settings.smooth && (points.size() > 2 || !settings.scales.empty()))
        points = Detail::spline(points, settings.samplesPerSpan, settings.closed);

    if (settings.closed && !points.empty())
        points.add(Vec4 {points[0]});

    return points;
}

// Cuts `cut` metres off the start.
void trimStart(Vector<Vec4>& points, float cut)
{
    while (points.size() > 1 && cut > 0.f)
    {
        auto span = length(points[1].xyz() - points[0].xyz());

        if (span > cut + 1e-6f)
        {
            points[0] = lerp(points[0], points[1], cut / span);
            return;
        }

        if (points.size() == 2)
            return;

        points.removeAt(0);
        cut -= span;
    }
}

Vec3 firstUp(const Vec3& forward, const Vec3& wanted)
{
    auto up = wanted;

    if (length(up) < 1e-6f || std::abs(dot(normalize(up), forward)) > 0.999f)
        up = std::abs(forward.y) > 0.95f ? Vec3 {0.f, 0.f, 1.f}
                                         : Vec3 {0.f, 1.f, 0.f};

    return normalize(up - forward * dot(up, forward));
}

// `vector` turned by the smallest turn that takes `from` to `to`.
Vec3 carried(const Vec3& vector, const Vec3& from, const Vec3& to)
{
    auto axis = cross(from, to);
    auto cosine = dot(from, to);

    if (cosine < -0.9999f)
        return vector;

    return vector * cosine + cross(axis, vector)
           + axis * (dot(axis, vector) / (1.f + cosine));
}

void turnSection(Station& station, float angle)
{
    auto right = station.right * std::cos(angle) + station.up * std::sin(angle);
    station.up = cross(station.forward, right);
    station.right = right;
}

Vector<Station> stationsAlong(const Vector<Vec4>& points,
                              const SweepSettings& settings)
{
    auto stations = Vector<Station> {};
    auto count = points.size();
    auto distance = 0.f;

    auto spanAt = [&](int index)
    { return normalize(points[index + 1].xyz() - points[index].xyz()); };

    for (int i = 0; i < count; ++i)
    {
        auto isFirst = i == 0;
        auto isLast = i == count - 1;
        auto before = !isFirst ? spanAt(i - 1)
                      : settings.closed ? spanAt(count - 2)
                                        : spanAt(0);
        auto after = !isLast ? spanAt(i)
                     : settings.closed ? spanAt(0)
                                       : spanAt(count - 2);
        auto sum = before + after;

        auto station = Station {};
        station.centre = points[i].xyz();
        station.scale = std::max(points[i].w, 1e-3f);
        station.forward = length(sum) > 1e-4f ? normalize(sum) : after;

        if (isFirst)
        {
            station.up = firstUp(station.forward, settings.up);
        }
        else
        {
            const auto& previous = stations.back();
            distance += length(station.centre - previous.centre);
            auto up = carried(previous.up, previous.forward, station.forward);
            station.up =
                normalize(up - station.forward * dot(up, station.forward));
        }

        station.right = cross(station.up, station.forward);
        station.distance = distance;
        stations.add(station);
    }

    // A closed path comes back turned: spread that over its length.
    auto twist = settings.twistDegrees * pi / 180.f;

    if (settings.closed)
    {
        const auto& start = stations[0];
        const auto& end = stations.back();
        twist += std::atan2(dot(cross(end.up, start.up), start.forward),
                            dot(end.up, start.up));
    }

    if (twist != 0.f && distance > 0.f)
        for (auto& station: stations)
            turnSection(station, twist * station.distance / distance);

    return stations;
}

// Half the section's thickness: from the origin to its nearest side.
float reachOf(const Detail::Contour& contour)
{
    auto low = contour.outline[0];
    auto high = low;
    auto reach = 1e9f;

    for (const auto& point: contour.outline)
    {
        low = min(low, point);
        high = max(high, point);
    }

    for (auto first: contour.segments)
    {
        const auto& a = contour.vertices[first].position;
        const auto& b = contour.vertices[first + 1].position;
        auto run = normalize(b - a);
        reach = std::min(reach, a.x * run.y - a.y * run.x);
    }

    auto size = high - low;
    return reach > 0.f ? reach : 0.25f * std::min(size.x, size.y);
}

float cleaned(float value, float reach)
{
    return std::abs(value) < 1e-4f * reach ? 0.f : value;
}

class Sweeper
{
public:
    Sweeper(const Detail::Contour& contourToUse,
            const Vector<Station>& stationsToUse,
            const SweepSettings& settingsToUse)
        : contour(contourToUse)
        , stations(stationsToUse)
        , settings(settingsToUse)
        , reach(reachOf(contourToUse))
    {
        for (const auto& station: stations)
            widest = std::max(widest, station.scale);
    }

    Primitive build()
    {
        for (auto first: contour.segments)
            builder.grid(1,
                         stations.size() - 1,
                         [&](int column, int row)
                         { addSide(contour.vertices[first + column], row); });

        if (!settings.closed)
        {
            addCap(stations[0], settings.startCap, -1.f);
            addCap(stations.back(), settings.endCap, 1.f);
        }

        return builder.finish();
    }

private:
    Vec3 pointAt(int station, const Detail::ContourVertex& vertex) const
    {
        return stations[station].place(vertex.position * stations[station].scale);
    }

    // Square to the surface as it is, not as the path is: a widening limb's
    // leans back.
    void addSide(const Detail::ContourVertex& vertex, int row)
    {
        auto last = stations.size() - 1;
        const auto& station = stations[row];
        auto along = row < last ? pointAt(row + 1, vertex) - pointAt(row, vertex)
                                : pointAt(row, vertex) - pointAt(row - 1, vertex);

        if (row > 0 && row < last)
            along = normalize(along)
                    + normalize(pointAt(row, vertex) - pointAt(row - 1, vertex));
        else if (settings.closed)
            along = normalize(pointAt(1, vertex) - pointAt(0, vertex))
                    + normalize(pointAt(last, vertex) - pointAt(last - 1, vertex));

        auto plain = station.direct(vertex.normal);
        auto around = station.direct({-vertex.normal.y, vertex.normal.x});
        auto normal = cross(around, along);
        auto size = length(normal);

        if (size < 1e-12f || dot(normal, plain) < 0.1f * size)
            normal = plain;

        builder.vertex(pointAt(row, vertex),
                       normalize(normal),
                       {vertex.distance * widest, station.distance});
    }

    void addCap(const Station& station, Cap cap, float side)
    {
        if (cap == Cap::Open)
            return;

        // A section with small rounded corners can only shrink by their radius:
        // the rest of a round cap is flat.
        auto thickness = reach * station.scale;
        auto room = std::min(Detail::largestInset(contour) * station.scale, thickness);
        auto isRound = cap == Cap::Round && room > 0.98f * thickness;
        auto depth = cap == Cap::Round ? room : std::min(settings.capEdge, room);
        auto steps = depth > 0.f ? std::max(settings.capSegments, 1) : 0;

        auto placeAt = [&](const Vec2& position, const Vec2& inset, int step)
        {
            auto turn = angleAt(step, steps);
            auto point =
                position * station.scale - inset * (depth * (1.f - std::cos(turn)));
            point = {cleaned(point.x, thickness), cleaned(point.y, thickness)};
            return station.place(point)
                   + station.forward * (side * depth * std::sin(turn));
        };

        for (auto first: contour.segments)
            for (int step = 0; step < steps; ++step)
                builder.grid(
                    1,
                    1,
                    [&](int column, int row)
                    {
                        const auto& vertex = contour.vertices[first + column];
                        auto ring = side > 0.f ? step + row : step + 1 - row;
                        auto turn = angleAt(ring, steps);
                        auto normal =
                            station.direct(vertex.normal) * std::cos(turn)
                            + station.forward * (side * std::sin(turn));
                        builder.vertex(
                            placeAt(vertex.position, vertex.inset, ring),
                            normalize(normal),
                            {vertex.distance * widest,
                             station.distance + side * depth * turn});
                    });

        if (!isRound)
            addEnd(station, side, steps, placeAt);
    }

    template <typename PlaceAt>
    void addEnd(const Station& station, float side, int steps, PlaceAt&& placeAt)
    {
        auto corners = Vector<Index> {};

        for (int i = 0; i < contour.outline.size(); ++i)
        {
            const auto& point = contour.outline[i];
            corners.add(
                builder.vertex(placeAt(point, contour.outlineInsets[i], steps),
                               station.forward * side,
                               {point.x * side * station.scale,
                                point.y * station.scale}));
        }

        for (const auto& triangle: Detail::triangulate(contour.outline))
        {
            auto a = corners[triangle[0]];
            auto b = corners[triangle[1]];
            auto c = corners[triangle[2]];

            if (side > 0.f)
                builder.triangle(a, b, c);
            else
                builder.triangle(a, c, b);
        }
    }

    static float angleAt(int step, int steps)
    {
        return steps == 0 ? 0.f
                          : 0.5f * pi * static_cast<float>(step)
                                / static_cast<float>(steps);
    }

    const Detail::Contour& contour;
    const Vector<Station>& stations;
    const SweepSettings& settings;
    float reach = 0.f;
    float widest = 0.f;
    MeshBuilder builder;
};

Primitive sweepContour(const Vector<Vec3>& path,
                       const Detail::Contour& contour,
                       const SweepSettings& settings)
{
    auto points = samplePath(path, settings);

    if (points.size() < 2 || contour.segments.empty())
        return {};

    // The rounding of a flat end comes out of the path's own length.
    if (!settings.closed && settings.capEdge > 0.f)
    {
        auto reach = reachOf(contour);

        auto cutAt = [&](const Vec4& end)
        { return std::min(settings.capEdge, reach * std::max(end.w, 1e-3f)); };

        if (settings.startCap == Cap::Flat)
            trimStart(points, cutAt(points[0]));

        if (settings.endCap == Cap::Flat)
        {
            std::reverse(points.begin(), points.end());
            trimStart(points, cutAt(points[0]));
            std::reverse(points.begin(), points.end());
        }
    }

    auto stations = stationsAlong(points, settings);
    return Sweeper {contour, stations, settings}.build();
}
} // namespace

Primitive sweep(const Vector<Vec3>& path,
                float radius,
                const SweepSettings& settings)
{
    auto section =
        Detail::contourPointsFrom(circleOutline(radius, settings.around));

    for (auto& point: section)
        point.corner = Corner::Smooth;

    return sweepContour(
        path, Detail::makeContour(section, true, 180.f, 1), settings);
}

Primitive sweepSection(const Vector<Vec3>& path,
                       const Vector<Vec2>& section,
                       const SweepSettings& settings)
{
    auto points = Detail::contourPointsFrom(section);

    if (Detail::signedAreaTwice(section) < 0.f)
        std::reverse(points.begin(), points.end());

    return sweepContour(
        path,
        Detail::makeContour(points, true, settings.creaseDegrees, 1),
        settings);
}

Primitive strap(const Vector<Vec3>& path,
                float width,
                float thickness,
                const SweepSettings& settings)
{
    auto edge = 0.499f * std::min(width, thickness);
    return sweepSection(
        path, rectangleOutline({width, thickness}, edge, 3), settings);
}
} // namespace Avenger::Shapes
