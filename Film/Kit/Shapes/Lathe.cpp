#include "Film/Kit/Shapes/Lathe.h"

#include "Film/Kit/Shapes/Detail/Contour.h"
#include "Film/Kit/Shapes/Detail/MeshBuilder.h"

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
constexpr auto onAxis = 1e-6f;

Vector<Detail::ContourPoint> contourPointsOf(const Vector<ProfilePoint>& profile,
                                             const LatheSettings& settings)
{
    auto points = Vector<Detail::ContourPoint> {};
    auto count = profile.size();

    auto isCrease = [&](int i)
    {
        auto isEnd = !settings.closed && (i == 0 || i == count - 1);

        if (isEnd || profile[i].corner == Corner::Smooth)
            return false;

        if (profile[i].corner == Corner::Sharp)
            return true;

        auto place = [&](int index)
        {
            const auto& point = profile[(index + count) % count];
            return Vec2 {point.radius, point.height};
        };

        auto in = place(i) - place(i - 1);
        auto out = place(i + 1) - place(i);
        auto turn = std::atan2(in.x * out.y - in.y * out.x, dot(in, out));
        return std::abs(turn) * 180.f / pi > settings.creaseDegrees;
    };

    for (int i = 0; i < count; ++i)
    {
        const auto& point = profile[i];
        auto round = point.round;

        if (round < 0.f)
            round = isCrease(i) ? settings.edge : 0.f;

        points.add({{std::max(point.radius, 0.f), point.height},
                    point.corner,
                    round});
    }

    return points;
}

// An end on the axis is a rounded tip, unless it is steep enough for a cone's.
void flattenTip(Detail::ContourVertex& vertex, const ProfilePoint& point)
{
    if (vertex.position.x > onAxis || point.corner == Corner::Sharp)
        return;

    if (point.corner == Corner::Smooth || std::abs(vertex.normal.y) > 0.86f)
        vertex.normal = {0.f, vertex.normal.y < 0.f ? -1.f : 1.f};
}

void addCutFace(MeshBuilder& builder,
                const Vector<Vec2>& outline,
                float angle,
                bool isStart)
{
    auto out = Vec3 {std::sin(angle), 0.f, std::cos(angle)};
    auto along = Vec3 {std::cos(angle), 0.f, -std::sin(angle)};
    auto normal = isStart ? -along : along;
    auto corners = Vector<Index> {};

    for (const auto& point: outline)
        corners.add(builder.vertex(out * point.x + Vec3 {0.f, point.y, 0.f},
                                   normal,
                                   {isStart ? point.x : -point.x, point.y}));

    for (const auto& triangle: Detail::triangulate(outline))
    {
        auto a = corners[triangle[0]];
        auto b = corners[triangle[1]];
        auto c = corners[triangle[2]];

        if (isStart)
            builder.triangle(a, b, c);
        else
            builder.triangle(a, c, b);
    }
}
} // namespace

Primitive lathe(const Vector<ProfilePoint>& given, const LatheSettings& settings)
{
    if (given.size() < 2)
        return {};

    auto profile = given;
    auto flat = Vector<Vec2> {};

    for (const auto& point: profile)
        flat.add({point.radius, point.height});

    auto isWhole =
        settings.closed || (flat[0].x <= onAxis && flat.back().x <= onAxis);

    if (isWhole && Detail::signedAreaTwice(flat) < 0.f)
        std::reverse(profile.begin(), profile.end());

    auto contour = Detail::makeContour(contourPointsOf(profile, settings),
                                       settings.closed,
                                       settings.creaseDegrees,
                                       settings.edgeSegments);

    if (contour.segments.empty())
        return {};

    if (!settings.closed)
    {
        flattenTip(contour.vertices[0], profile[0]);
        flattenTip(contour.vertices.back(), profile.back());
    }

    auto widest = 0.f;

    for (const auto& vertex: contour.vertices)
        widest = std::max(widest, vertex.position.x);

    auto sweep = std::clamp(settings.sweepDegrees, 0.1f, 360.f);
    auto isFullTurn = sweep > 359.99f;
    auto segments =
        std::max(isFullTurn ? 3 : 1,
                 static_cast<int>(std::lround(static_cast<float>(settings.segments)
                                              * sweep / 360.f)));
    auto start = settings.startDegrees * pi / 180.f;
    auto turn = sweep * pi / 180.f;

    auto angleAt = [&](int segment)
    {
        // Ends exactly where it began, so the seam is shut.
        if (isFullTurn && segment == segments)
            return start;

        return start
               + turn * static_cast<float>(segment) / static_cast<float>(segments);
    };

    auto builder = MeshBuilder {};

    for (auto first: contour.segments)
        builder.grid(
            segments,
            1,
            [&](int column, int row)
            {
                const auto& point = contour.vertices[first + row];
                auto angle = angleAt(column);
                auto out = Vec3 {std::sin(angle), 0.f, std::cos(angle)};
                auto share =
                    static_cast<float>(column) / static_cast<float>(segments);

                builder.vertex(
                    out * point.position.x + Vec3 {0.f, point.position.y, 0.f},
                    out * point.normal.x + Vec3 {0.f, point.normal.y, 0.f},
                    {share * turn * widest, point.distance});
            });

    if (!isFullTurn && settings.capEnds)
    {
        auto outline = contour.outline;

        if (!settings.closed)
        {
            if (outline.back().x > onAxis)
                outline.add({0.f, outline.back().y});

            if (outline[0].x > onAxis)
                outline.add({0.f, outline[0].y});
        }

        addCutFace(builder, outline, start, true);
        addCutFace(builder, outline, start + turn, false);
    }

    return builder.finish();
}

Vector<ProfilePoint> smoothProfile(const Vector<Vec2>& points, int samplesPerSpan)
{
    auto profile = Vector<ProfilePoint> {};

    for (const auto& point: smoothCurve(points, samplesPerSpan))
        profile.add({std::max(point.x, 0.f), point.y, Corner::Smooth});

    if (!profile.empty())
    {
        profile[0].corner = Corner::Auto;
        profile.back().corner = Corner::Auto;
    }

    return profile;
}
} // namespace Avenger::Shapes
