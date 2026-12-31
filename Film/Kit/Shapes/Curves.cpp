#include "Film/Kit/Shapes/Curves.h"

#include "Film/Kit/Shapes/Detail/Contour.h"
#include "Film/Kit/Shapes/Detail/Spline.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Shapes
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;
}

Vector<Vec4> Detail::spline(const Vector<Vec4>& points, int samples, bool closed)
{
    auto count = points.size();

    if (count < 2 || (closed && count < 3))
        return points;

    samples = std::max(samples, 1);
    auto spans = closed ? count : count - 1;

    auto pointAt = [&](int index)
    {
        if (closed)
            return points[(index + count) % count];

        // Past the ends the curve goes on as it came.
        if (index < 0)
            return points[0] * 2.f - points[1];

        if (index >= count)
            return points[count - 1] * 2.f - points[count - 2];

        return points[index];
    };

    auto knotAfter = [](float knot, const Vec4& a, const Vec4& b)
    { return knot + std::max(std::sqrt(length(b.xyz() - a.xyz())), 1e-4f); };

    auto blend = [](const Vec4& a, const Vec4& b, float from, float to, float t)
    { return a * ((to - t) / (to - from)) + b * ((t - from) / (to - from)); };

    auto result = Vector<Vec4> {};

    for (int span = 0; span < spans; ++span)
    {
        auto p0 = pointAt(span - 1);
        auto p1 = pointAt(span);
        auto p2 = pointAt(span + 1);
        auto p3 = pointAt(span + 2);

        auto t0 = 0.f;
        auto t1 = knotAfter(t0, p0, p1);
        auto t2 = knotAfter(t1, p1, p2);
        auto t3 = knotAfter(t2, p2, p3);

        result.add(p1);

        for (int i = 1; i < samples; ++i)
        {
            auto t = t1
                     + (t2 - t1) * static_cast<float>(i)
                           / static_cast<float>(samples);
            auto a1 = blend(p0, p1, t0, t1, t);
            auto a2 = blend(p1, p2, t1, t2, t);
            auto a3 = blend(p2, p3, t2, t3, t);
            auto b1 = blend(a1, a2, t0, t2, t);
            auto b2 = blend(a2, a3, t1, t3, t);
            result.add(blend(b1, b2, t1, t2, t));
        }
    }

    if (!closed)
        result.add(points.back());

    return result;
}

Vector<Vec3> smoothCurve(const Vector<Vec3>& points, int samplesPerSpan, bool closed)
{
    auto wide = Vector<Vec4> {};

    for (const auto& point: points)
        wide.add({point.x, point.y, point.z, 0.f});

    auto result = Vector<Vec3> {};

    for (const auto& point: Detail::spline(wide, samplesPerSpan, closed))
        result.add(point.xyz());

    return result;
}

Vector<Vec2> smoothCurve(const Vector<Vec2>& points, int samplesPerSpan, bool closed)
{
    auto wide = Vector<Vec4> {};

    for (const auto& point: points)
        wide.add({point.x, point.y, 0.f, 0.f});

    auto result = Vector<Vec2> {};

    for (const auto& point: Detail::spline(wide, samplesPerSpan, closed))
        result.add(point.xy());

    return result;
}

Vector<Vec2> smoothOutline(const Vector<Vec2>& points, int samplesPerSpan)
{
    return smoothCurve(points, samplesPerSpan, true);
}

Vector<Vec3>
    bezier(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, int samples)
{
    samples = std::max(samples, 1);
    auto result = Vector<Vec3> {};

    for (int i = 0; i <= samples; ++i)
    {
        auto t = static_cast<float>(i) / static_cast<float>(samples);
        auto s = 1.f - t;
        result.add(a * (s * s * s) + b * (3.f * s * s * t) + c * (3.f * s * t * t)
                   + d * (t * t * t));
    }

    return result;
}

Vector<Vec3> roundedPath(const Vector<Vec3>& points, float radius, int segments)
{
    auto result = Vector<Vec3> {};
    segments = std::max(segments, 1);

    for (int i = 0; i < points.size(); ++i)
    {
        const auto& point = points[i];

        if (i == 0 || i == points.size() - 1)
        {
            result.add(point);
            continue;
        }

        auto in = point - points[i - 1];
        auto out = points[i + 1] - point;
        auto cosine =
            std::clamp(dot(normalize(in), normalize(out)), -0.999f, 1.f);

        if (cosine > 0.9999f)
        {
            result.add(point);
            continue;
        }

        auto turn = std::acos(cosine);
        auto halfTan = std::tan(turn * 0.5f);
        auto room = 0.499f * std::min(length(in), length(out));
        auto cut = std::min(radius * halfTan, room);
        auto bend = cut / halfTan;
        auto start = point - normalize(in) * cut;
        auto towards = normalize(normalize(out) - normalize(in) * cosine);

        for (int k = 0; k <= segments; ++k)
        {
            auto angle =
                turn * static_cast<float>(k) / static_cast<float>(segments);
            result.add(start + normalize(in) * (bend * std::sin(angle))
                       + towards * (bend * (1.f - std::cos(angle))));
        }
    }

    return result;
}

Vector<Vec3>
    hangingCable(const Vec3& from, const Vec3& to, float sag, int samples)
{
    samples = std::max(samples, 2);
    auto result = Vector<Vec3> {};

    for (int i = 0; i <= samples; ++i)
    {
        auto t = static_cast<float>(i) / static_cast<float>(samples);
        auto point = lerp(from, to, t);
        point.y -= sag * 4.f * t * (1.f - t);
        result.add(point);
    }

    return result;
}

Vector<Vec2> circleOutline(float radius, int segments)
{
    auto result = Vector<Vec2> {};
    segments = std::max(segments, 3);

    for (int i = 0; i < segments; ++i)
    {
        auto angle =
            2.f * pi * static_cast<float>(i) / static_cast<float>(segments);
        result.add({radius * std::cos(angle), radius * std::sin(angle)});
    }

    return result;
}

Vector<Vec2>
    rectangleOutline(const Vec2& size, float cornerRadius, int segments)
{
    auto h = size * 0.5f;
    return roundedOutline({{-h.x, -h.y}, {h.x, -h.y}, {h.x, h.y}, {-h.x, h.y}},
                          cornerRadius,
                          segments);
}

Vector<Vec2>
    roundedOutline(const Vector<Vec2>& points, float radius, int segments)
{
    if (radius <= 0.f)
        return points;

    auto corners = Detail::contourPointsFrom(points);

    for (auto& corner: corners)
        corner.round = radius;

    return Detail::makeContour(corners, true, 30.f, segments).outline;
}
} // namespace Avenger::Shapes
