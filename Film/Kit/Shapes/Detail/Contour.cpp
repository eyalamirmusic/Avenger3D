#include "Film/Kit/Shapes/Detail/Contour.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>

namespace Avenger::Shapes::Detail
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

struct Node
{
    Vec2 position;
    Corner corner = Corner::Auto;
    std::optional<Vec2> normal;
};

float turnBetween(const Vec2& from, const Vec2& to)
{
    return std::atan2(from.x * to.y - from.y * to.x, dot(from, to));
}

Vec2 rotated(const Vec2& vector, float angle)
{
    auto c = std::cos(angle);
    auto s = std::sin(angle);
    return {vector.x * c - vector.y * s, vector.x * s + vector.y * c};
}

Vec2 rightOf(const Vec2& direction)
{
    return {direction.y, -direction.x};
}

void addNode(Vector<Node>& nodes, const Node& node)
{
    if (!nodes.empty() && length(nodes.back().position - node.position) < 1e-7f)
        return;

    nodes.add(node);
}

// An arc from one side of the corner to the other, with the normals of a true
// arc rather than of its chords.
void addRounded(Vector<Node>& nodes,
                const ContourPoint& point,
                const Vec2& before,
                const Vec2& after,
                int roundSegments)
{
    auto in = point.position - before;
    auto out = after - point.position;
    auto room = 0.5f * std::min(length(in), length(out));
    auto turn = turnBetween(normalize(in), normalize(out));
    auto halfTan = std::tan(std::abs(turn) * 0.5f);

    if (std::abs(turn) < 0.02f || halfTan > 50.f)
    {
        addNode(nodes, {point.position, point.corner, {}});
        return;
    }

    auto cut = std::min(point.round * halfTan, room);
    auto radius = cut / halfTan;
    auto side = turn > 0.f ? 1.f : -1.f;
    auto normal = rightOf(normalize(in));
    auto start = point.position - normalize(in) * cut;
    auto centre = start - normal * (radius * side);
    auto steps = std::max(1,
                          static_cast<int>(std::ceil(
                              static_cast<float>(roundSegments) * std::abs(turn)
                                  / (0.5f * pi)
                              - 0.01f)));

    for (int i = 0; i <= steps; ++i)
    {
        auto share = static_cast<float>(i) / static_cast<float>(steps);
        auto facing = rotated(normal, turn * share);
        addNode(nodes,
                {centre + facing * (radius * side), Corner::Smooth, facing});
    }
}

Vector<Node>
    expand(const Vector<ContourPoint>& points, bool closed, int roundSegments)
{
    auto nodes = Vector<Node> {};
    auto count = points.size();

    for (int i = 0; i < count; ++i)
    {
        const auto& point = points[i];
        auto isEnd = !closed && (i == 0 || i == count - 1);

        if (point.round <= 0.f || isEnd)
        {
            addNode(nodes, {point.position, point.corner, {}});
            continue;
        }

        addRounded(nodes,
                   point,
                   points[(i + count - 1) % count].position,
                   points[(i + 1) % count].position,
                   roundSegments);
    }

    while (closed && nodes.size() > 1
           && length(nodes.back().position - nodes[0].position) < 1e-7f)
        nodes.pop_back();

    return nodes;
}

struct Sides
{
    Vec2 before, after, inset;
    bool sharp = false;
};
} // namespace

Contour makeContour(const Vector<ContourPoint>& points,
                    bool closed,
                    float creaseDegrees,
                    int roundSegments)
{
    auto nodes = expand(points, closed, std::max(roundSegments, 1));
    auto count = nodes.size();
    auto contour = Contour {};

    if (count < 2)
        return contour;

    auto segmentCount = closed ? count : count - 1;
    auto normals = Vector<Vec2> {};

    for (int i = 0; i < segmentCount; ++i)
        normals.add(rightOf(
            normalize(nodes[(i + 1) % count].position - nodes[i].position)));

    auto sides = Vector<Sides> {};

    for (int i = 0; i < count; ++i)
    {
        const auto& node = nodes[i];
        auto isEnd = !closed && (i == 0 || i == count - 1);
        auto before = normals[isEnd && i == 0 ? 0
                                              : (i + segmentCount - 1)
                                                    % segmentCount];
        auto after = normals[isEnd && i > 0 ? segmentCount - 1 : i];
        auto turn = std::abs(turnBetween(before, after)) * 180.f / pi;
        auto side = Sides {before, after, {}, false};

        side.sharp = !node.normal
                     && (node.corner == Corner::Sharp
                         || (node.corner == Corner::Auto && turn > creaseDegrees));
        side.inset = (before + after) / std::max(1.f + dot(before, after), 0.1f);

        if (!side.sharp)
        {
            auto sum = before + after;
            auto smooth = node.normal              ? *node.normal
                          : length(sum) > 1e-4f ? normalize(sum)
                                                   : after;
            side.before = smooth;
            side.after = smooth;
        }

        sides.add(side);
        contour.outline.add(node.position);
        contour.outlineInsets.add(side.inset);
    }

    for (int i = 0; i < segmentCount; ++i)
    {
        auto next = (i + 1) % count;

        if (i == 0 || sides[i].sharp)
            contour.vertices.add({nodes[i].position,
                                  sides[i].after,
                                  sides[i].inset,
                                  contour.length});

        contour.segments.add(contour.vertices.size() - 1);
        contour.length += length(nodes[next].position - nodes[i].position);
        contour.vertices.add({nodes[next].position,
                              sides[next].before,
                              sides[next].inset,
                              contour.length});
    }

    return contour;
}

namespace
{
// How far segment i can move inwards until its ends meet.
float roomBehind(const Contour& contour, int segment)
{
    const auto& from = contour.vertices[contour.segments[segment]];
    const auto& to = contour.vertices[contour.segments[segment] + 1];
    auto run = to.position - from.position;
    auto size = length(run);
    auto shrinking = dot(to.inset - from.inset, run / size);
    return shrinking > 1e-6f ? size / shrinking : 1e9f;
}
} // namespace

float largestInset(const Contour& contour)
{
    auto room = 1e9f;

    for (int i = 0; i < contour.segments.size(); ++i)
        room = std::min(room, roomBehind(contour, i));

    return room;
}

void limitInsets(Contour& contour, float depth)
{
    auto count = contour.outline.size();
    auto rooms = Vector<float> {};
    rooms.resize(count, 1e9f);

    if (depth <= 0.f || contour.segments.size() != count)
        return;

    for (int i = 0; i < count; ++i)
    {
        auto room = 0.85f * roomBehind(contour, i);
        auto next = (i + 1) % count;
        rooms[i] = std::min(rooms[i], room);
        rooms[next] = std::min(rooms[next], room);
    }

    // Eases from the tight places to the rest, once around in each direction
    // and a second time over the seam.
    auto ease = [&](int from, int to)
    {
        auto gap = length(contour.outline[to] - contour.outline[from]);
        rooms[to] = std::min(rooms[to], rooms[from] + 0.4f * gap);
    };

    for (int i = 0; i < 2 * count; ++i)
        ease(i % count, (i + 1) % count);

    for (int i = 2 * count; i > 0; --i)
        ease(i % count, (i - 1) % count);

    auto shareAt = [&](int point) { return std::min(rooms[point] / depth, 1.f); };

    for (int i = 0; i < count; ++i)
    {
        contour.outlineInsets[i] *= shareAt(i);

        // Smooth points share one vertex between two segments, so each segment
        // sets its end, and its start only where that is a vertex of its own.
        auto start = contour.segments[i];
        contour.vertices[start + 1].inset *= shareAt((i + 1) % count);

        if (i == 0 || contour.segments[i - 1] + 1 != start)
            contour.vertices[start].inset *= shareAt(i);
    }
}

Vector<ContourPoint> contourPointsFrom(const Vector<Vec2>& points)
{
    auto result = Vector<ContourPoint> {};

    for (const auto& point: points)
        result.add({point, Corner::Auto, 0.f});

    return result;
}

float signedAreaTwice(const Vector<Vec2>& outline)
{
    auto area = 0.0;

    for (int i = 0; i < outline.size(); ++i)
    {
        const auto& a = outline[i];
        const auto& b = outline[(i + 1) % outline.size()];
        area += static_cast<double>(a.x) * b.y - static_cast<double>(a.y) * b.x;
    }

    return static_cast<float>(area);
}

namespace
{
double turnOf(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return (static_cast<double>(b.x) - a.x) * (static_cast<double>(c.y) - a.y)
           - (static_cast<double>(b.y) - a.y) * (static_cast<double>(c.x) - a.x);
}

// Clips one ear at a time, the best shaped first, which keeps slivers out.
class EarClipper
{
public:
    explicit EarClipper(const Vector<Vec2>& outlineToUse)
        : outline(outlineToUse)
    {
        auto count = outline.size();
        auto isClockwise = signedAreaTwice(outline) < 0.f;

        for (int i = 0; i < count; ++i)
            ring.add(isClockwise ? count - 1 - i : i);

        for (const auto& point: outline)
            for (const auto& other: outline)
                largest = std::max(largest,
                                   static_cast<double>(
                                       EACPModels::length(point - other)));

        smallestTurn = largest * largest * 1e-10;
    }

    Vector<Triangle2D> clip()
    {
        auto triangles = Vector<Triangle2D> {};
        scoreAll();

        while (ring.size() > 3)
        {
            auto best = findBest();

            // Clipping one ear may have opened others that it was blocking.
            if (scores[best] <= 0.0)
            {
                scoreAll();
                best = findBest();
            }

            if (scores[best] <= 0.0)
                best = findFlattest();
            else
                triangles.add(cornersAt(best));

            ring.removeAt(best);
            scores.removeAt(best);
            score(wrapped(best - 1));
            score(wrapped(best));
        }

        if (ring.size() == 3 && turnAt(1) > smallestTurn)
            triangles.add(cornersAt(1));

        return triangles;
    }

private:
    int wrapped(int index) const { return (index + ring.size()) % ring.size(); }

    Triangle2D cornersAt(int index) const
    {
        return {ring[wrapped(index - 1)], ring[index], ring[wrapped(index + 1)]};
    }

    double turnAt(int index) const
    {
        auto corners = cornersAt(index);
        return turnOf(
            outline[corners[0]], outline[corners[1]], outline[corners[2]]);
    }

    bool isBlocked(const Triangle2D& ear) const
    {
        const auto& a = outline[ear[0]];
        const auto& b = outline[ear[1]];
        const auto& c = outline[ear[2]];

        for (auto index: ring)
        {
            if (index == ear[0] || index == ear[1] || index == ear[2])
                continue;

            const auto& point = outline[index];

            if (turnOf(a, b, point) >= 0.0 && turnOf(b, c, point) >= 0.0
                && turnOf(c, a, point) >= 0.0)
                return true;
        }

        return false;
    }

    void score(int index)
    {
        auto turn = turnAt(index);
        auto corners = cornersAt(index);
        scores[index] = 0.0;

        if (turn <= smallestTurn || isBlocked(corners))
            return;

        auto longest = 0.0;

        for (int i = 0; i < 3; ++i)
            longest = std::max(
                longest,
                static_cast<double>(EACPModels::length(
                    outline[corners[i]] - outline[corners[(i + 1) % 3]])));

        scores[index] = turn / (longest * longest);
    }

    void scoreAll()
    {
        scores.resize(ring.size());

        for (int i = 0; i < ring.size(); ++i)
            score(i);
    }

    int findBest() const
    {
        auto best = 0;

        for (int i = 1; i < scores.size(); ++i)
            if (scores[i] > scores[best])
                best = i;

        return best;
    }

    int findFlattest() const
    {
        auto best = 0;

        for (int i = 1; i < ring.size(); ++i)
            if (std::abs(turnAt(i)) < std::abs(turnAt(best)))
                best = i;

        return best;
    }

    const Vector<Vec2>& outline;
    Vector<int> ring;
    Vector<double> scores;
    double largest = 0.0;
    double smallestTurn = 0.0;
};
} // namespace

Vector<Triangle2D> triangulate(const Vector<Vec2>& outline)
{
    if (outline.size() < 3)
        return {};

    return EarClipper {outline}.clip();
}
} // namespace Avenger::Shapes::Detail
