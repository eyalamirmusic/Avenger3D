#include "Film/Kit/Canvas/GlyphPen.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger
{
using EACPModels::Vec2;

namespace
{
// How far a quarter oval's control points reach: 0.552 is an ellipse, and more
// gives the slightly squarer bowls of a grotesque.
constexpr auto roundness = 0.585f;

// Samples in a whole quarter: no corners show up to letters of 1000 pixels.
constexpr auto curveSteps = 24;

// How far a taper reaches along a stroke.
constexpr auto taperLength = 0.17f;

Vec2 between(Vec2 a, Vec2 b, float t)
{
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

Vec2 unit(Vec2 v)
{
    auto size = std::hypot(v.x, v.y);
    return size > 0.f ? Vec2 {v.x / size, v.y / size} : Vec2 {1.f, 0.f};
}

Vec2 leftOf(Vec2 direction)
{
    return {-direction.y, direction.x};
}

// From the middle of a stroke to its edge on the side of `normal`, for an oval
// pen.
Vec2 penReach(const GlyphPen& pen, Vec2 normal)
{
    auto x = pen.upright * normal.x;
    auto y = pen.level * normal.y;
    auto size = std::max(std::hypot(x, y), 1e-9f);
    return {pen.upright * x / size, pen.level * y / size};
}

// The same, measured square to the stroke.
float halfThickness(const GlyphPen& pen, Vec2 direction)
{
    return std::hypot(pen.upright * direction.y, pen.level * direction.x);
}

float signedArea(const Points& points)
{
    auto sum = 0.f;

    for (auto i = std::size_t {0}; i < points.size(); ++i)
    {
        auto a = points[i];
        auto b = points[(i + 1) % points.size()];
        sum += a.x * b.y - b.x * a.y;
    }

    return sum * 0.5f;
}

void quarterOf(const GlyphBox& oval, int quarter, Vec2 (&points)[4])
{
    auto centre =
        Vec2 {(oval.left + oval.right) * 0.5f, (oval.bottom + oval.top) * 0.5f};
    auto radius =
        Vec2 {(oval.right - oval.left) * 0.5f, (oval.top - oval.bottom) * 0.5f};

    // The first quarter, turned as many times as asked.
    const Vec2 first[4] = {{1.f, 0.f}, {1.f, roundness}, {roundness, 1.f}, {0.f, 1.f}};
    auto turns = ((quarter % 4) + 4) % 4;

    for (int i = 0; i < 4; ++i)
    {
        auto point = first[i];

        for (int turn = 0; turn < turns; ++turn)
            point = leftOf(point);

        points[i] = {centre.x + radius.x * point.x, centre.y + radius.y * point.y};
    }
}

// Keeps the part of a curve between two of its parameters.
void cutCurve(Vec2 (&points)[4], float from, float to)
{
    auto split = [](const Vec2(&curve)[4], float t, Vec2(&before)[4], Vec2(&after)[4])
    {
        auto a = between(curve[0], curve[1], t);
        auto b = between(curve[1], curve[2], t);
        auto c = between(curve[2], curve[3], t);
        auto d = between(a, b, t);
        auto e = between(b, c, t);
        auto middle = between(d, e, t);
        const Vec2 first[4] = {curve[0], a, d, middle};
        const Vec2 second[4] = {middle, e, c, curve[3]};
        std::copy(first, first + 4, before);
        std::copy(second, second + 4, after);
    };

    Vec2 before[4];
    Vec2 after[4];

    if (to < 1.f)
    {
        split(points, to, before, after);
        std::copy(before, before + 4, points);
        from /= std::max(to, 1e-6f);
    }

    if (from > 0.f)
    {
        split(points, from, before, after);
        std::copy(after, after + 4, points);
    }
}
} // namespace

GlyphBox GlyphBox::inset(const GlyphPen& pen) const
{
    return {left + pen.upright, bottom + pen.level, right - pen.upright, top - pen.level};
}

GlyphPath::GlyphPath(float x, float y)
    : last {x, y}
{
}

void GlyphPath::add(Vec2 position, Vec2 direction)
{
    samples.push_back({position, direction});
    last = position;
}

GlyphPath& GlyphPath::line(float x, float y)
{
    auto to = Vec2 {x, y};
    auto direction = unit(to - last);
    add(last, direction);
    add(to, direction);
    return *this;
}

void GlyphPath::addCubic(const Vec2 (&p)[4])
{
    for (int i = 0; i <= curveSteps; ++i)
    {
        auto t = static_cast<float>(i) / curveSteps;
        auto ab = between(p[0], p[1], t);
        auto bc = between(p[1], p[2], t);
        auto cd = between(p[2], p[3], t);
        auto abc = between(ab, bc, t);
        auto bcd = between(bc, cd, t);
        auto direction = Vec2 {bcd.x - abc.x, bcd.y - abc.y};

        // A control point that lies on its end leaves no direction there.
        if (std::hypot(direction.x, direction.y) < 1e-6f)
            direction = t < 0.5f ? p[2] - p[0] : p[3] - p[1];

        add(between(abc, bcd, t), unit(direction));
    }
}

GlyphPath& GlyphPath::cubic(Vec2 control1, Vec2 control2, Vec2 to)
{
    addCubic({last, control1, control2, to});
    return *this;
}

GlyphPath& GlyphPath::uprightToLevel(float x, float y)
{
    return cubic({last.x, last.y + (y - last.y) * roundness},
                 {x + (last.x - x) * (1.f - roundness), y},
                 {x, y});
}

GlyphPath& GlyphPath::levelToUpright(float x, float y)
{
    return cubic({last.x + (x - last.x) * roundness, last.y},
                 {x, y + (last.y - y) * (1.f - roundness)},
                 {x, y});
}

GlyphPath GlyphPath::arc(const GlyphBox& oval, float from, float to)
{
    auto path = GlyphPath {};
    path.along(oval, from, to);
    return path;
}

GlyphPath& GlyphPath::along(const GlyphBox& oval, float from, float to)
{
    auto low = std::min(from, to);
    auto high = std::max(from, to);
    auto pieces = std::vector<std::pair<float, float>> {};

    for (auto start = low; start < high - 1e-5f;)
    {
        auto end = std::min(std::floor(start + 1e-5f) + 1.f, high);
        pieces.push_back({start, end});
        start = end;
    }

    if (from > to)
        std::reverse(pieces.begin(), pieces.end());

    for (auto [start, end]: pieces)
    {
        auto quarter = std::floor(start + 1e-5f);
        Vec2 points[4];
        quarterOf(oval, static_cast<int>(quarter), points);
        cutCurve(points, std::max(start - quarter, 0.f), end - quarter);

        if (from > to)
            std::reverse(points, points + 4);

        addCubic(points);
    }

    return *this;
}

void GlyphDrawing::polygon(Points points)
{
    if (signedArea(points) < 0.f)
        std::reverse(points.begin(), points.end());

    outlines.push_back(std::move(points));
}

void GlyphDrawing::rectangle(const GlyphBox& box)
{
    polygon({{box.left, box.bottom},
             {box.right, box.bottom},
             {box.right, box.top},
             {box.left, box.top}});
}

void GlyphDrawing::upright(const GlyphPen& pen, float x, float bottom, float top)
{
    rectangle({x - pen.upright, bottom, x + pen.upright, top});
}

void GlyphDrawing::level(const GlyphPen& pen, float y, float left, float right)
{
    rectangle({left, y - pen.level, right, y + pen.level});
}

void GlyphDrawing::slanted(
    const GlyphPen& pen, Vec2 from, Vec2 to, GlyphCut fromCut, GlyphCut toCut)
{
    auto direction = unit(to - from);
    auto normal = leftOf(direction);
    auto half = halfThickness(pen, direction);

    auto edge = [&](GlyphCut cut) -> Vec2
    {
        switch (cut)
        {
            case GlyphCut::Level:
                return {half / normal.x, 0.f};
            case GlyphCut::Upright:
                return {0.f, half / normal.y};
            case GlyphCut::Square:
                break;
        }

        return {normal.x * half, normal.y * half};
    };

    auto a = edge(fromCut);
    auto b = edge(toCut);
    polygon({from + a, from - a, to - b, to + b});
}

void GlyphDrawing::stroke(const GlyphPen& pen, const GlyphPath& path, GlyphTaper taper)
{
    const auto& samples = path.getSamples();
    auto distances = std::vector<float>(samples.size());

    for (auto i = std::size_t {1}; i < samples.size(); ++i)
    {
        auto step = samples[i].position - samples[i - 1].position;
        distances[i] = distances[i - 1] + std::hypot(step.x, step.y);
    }

    auto thinned = [](float least, float distance)
    {
        auto t = std::clamp(distance / taperLength, 0.f, 1.f);
        return least + (1.f - least) * t * t * (3.f - 2.f * t);
    };

    auto edge = Points {};
    auto otherEdge = Points {};

    for (auto i = std::size_t {0}; i < samples.size(); ++i)
    {
        auto factor = thinned(taper.start, distances[i])
                      * thinned(taper.end, distances.back() - distances[i]);
        auto reach = penReach(pen.times(factor), leftOf(samples[i].direction));
        edge.push_back(samples[i].position + reach);
        otherEdge.push_back(samples[i].position - reach);
    }

    edge.insert(edge.end(), otherEdge.rbegin(), otherEdge.rend());
    polygon(std::move(edge));
}

void GlyphDrawing::ring(const GlyphPen& pen, const GlyphBox& outer)
{
    auto path = GlyphPath::arc(outer.inset(pen), 0.f, 4.f);
    auto rim = Points {};
    auto hole = Points {};

    for (const auto& sample: path.getSamples())
    {
        auto reach = penReach(pen, leftOf(sample.direction));
        rim.push_back(sample.position - reach);
        hole.push_back(sample.position + reach);
    }

    polygon(std::move(rim));
    std::reverse(hole.begin(), hole.end());
    outlines.push_back(std::move(hole));
}

void GlyphDrawing::disc(const GlyphBox& box)
{
    auto points = Points {};

    // Named, because a loop does not keep the path alive for its samples.
    auto path = GlyphPath::arc(box, 0.f, 4.f);

    for (const auto& sample: path.getSamples())
        points.push_back(sample.position);

    polygon(std::move(points));
}

void GlyphDrawing::vee(
    const GlyphPen& pen, float left, float right, float open, float apex, float flat)
{
    auto middle = (left + right) * 0.5f;
    auto half = flat * 0.5f;
    auto width = levelWidth(pen, {left, open}, {middle - half, apex});
    auto crotch =
        open + (middle - left - width) / (middle - half - left) * (apex - open);

    polygon({{left, open},
             {left + width, open},
             {middle, crotch},
             {right - width, open},
             {right, open},
             {middle + half, apex},
             {middle - half, apex}});
}

void GlyphDrawing::turnOver(float width, float height)
{
    for (auto& outline: outlines)
        for (auto& point: outline)
            point = {width - point.x, height - point.y};
}

void GlyphDrawing::add(const GlyphDrawing& other, float scale, Vec2 offset)
{
    for (auto outline: other.outlines)
    {
        for (auto& point: outline)
            point = {point.x * scale + offset.x, point.y * scale + offset.y};

        outlines.push_back(std::move(outline));
    }
}

float levelWidth(const GlyphPen& pen, Vec2 from, Vec2 to)
{
    auto direction = unit(to - from);
    return 2.f * halfThickness(pen, direction) / std::max(std::abs(direction.y), 1e-3f);
}
} // namespace Avenger
