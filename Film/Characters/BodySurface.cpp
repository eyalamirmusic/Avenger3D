#include "Film/Characters/BodySurface.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>
#include <vector>

namespace Avenger::Characters
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

float radians(float degrees)
{
    return degrees * pi / 180.f;
}

// A curve through points that never overshoots them.
float monotone(float before, float from, float to, float after, float share)
{
    auto slope = [](float a, float b)
    { return a * b <= 0.f ? 0.f : 2.f * a * b / (a + b); };

    auto run = to - from;
    auto start = slope(from - before, run);
    auto end = slope(run, after - to);
    auto s2 = share * share;
    auto s3 = s2 * share;
    return from * (2.f * s3 - 3.f * s2 + 1.f) + start * (s3 - 2.f * s2 + share)
           + to * (3.f * s2 - 2.f * s3) + end * (s3 - s2);
}

Section sectionAt(const Vector<Section>& sections, float y)
{
    auto last = sections.size() - 1;

    if (y <= sections[0].y)
        return sections[0];

    if (y >= sections[last].y)
        return sections[last];

    auto next = 1;

    while (sections[next].y < y)
        ++next;

    const auto& a = sections[next - 1];
    const auto& b = sections[next];
    const auto& before = sections[std::max(next - 2, 0)];
    const auto& after = sections[std::min(next + 1, last)];
    auto share = (y - a.y) / (b.y - a.y);

    auto between = [&](float Section::*field)
    {
        return monotone(
            before.*field, a.*field, b.*field, after.*field, share);
    };

    return {.y = y,
            .halfWidth = between(&Section::halfWidth),
            .halfDepth = between(&Section::halfDepth),
            .x = between(&Section::x),
            .z = between(&Section::z),
            .power = between(&Section::power)};
}

float bell(float value)
{
    return std::exp(-value * value);
}

float reliefOf(const Fold& fold, float angle, float y, float radius)
{
    auto wrapped = [](float degrees)
    { return std::remainder(degrees, 360.f); };

    auto metres = radians(1.f) * radius;
    auto endX = wrapped(fold.endAngle - fold.angle) * metres;
    auto endY = fold.endY - fold.y;
    auto x = wrapped(angle - fold.angle) * metres;
    auto up = y - fold.y;

    auto size = std::max(std::hypot(endX, endY), 1e-4f);
    auto along = (x * endX + up * endY) / size;
    auto across = (x * endY - up * endX) / size;

    // Fades out over a third of its length at either end.
    auto middle = (along / size - 0.5f) * 2.f;
    auto fade = std::clamp((1.25f - std::abs(middle)) / 0.75f, 0.f, 1.f);

    if (fade <= 0.f || std::abs(across) > 5.f * fold.width)
        return 0.f;

    auto ridge = bell(across / fold.width)
                 - 0.55f * bell((across - 1.7f * fold.width) / fold.width);
    return fold.height * fade * fade * (3.f - 2.f * fade) * ridge;
}

// One ring of points: a section, moved along Y and drawn in.
struct Ring
{
    // The folds it has are those of the height it ends up at: a dome so has its
    // neighbour's, and stays under them.
    float level() const { return y + rise; }

    float y = 0.f;
    float rise = 0.f;
    float squeeze = 1.f;
    float inset = 0.f;
    bool isInside = false;
};

class Cutter
{
public:
    Cutter(const Stack& stackToCut, const StackRange& rangeToUse)
        : stack(stackToCut)
        , range(rangeToUse)
    {
        layOutRings();
    }

    const std::vector<Ring>& getRings() const { return rings; }

    // At rest and scaled, going on over the domes, where the neighbour's part of
    // the cloth appears when a joint opens.
    float heightOf(const Ring& ring) const
    {
        auto bulge = sectionAt(stack.sections, ring.y).halfDepth * range.domeHeight;
        auto turn = std::asin(std::clamp(ring.rise / bulge, -1.f, 1.f));
        return (ring.y + bulge * turn) * stack.scale.y;
    }

    float foldsAt(float angle, const Ring& ring, const Section& section) const
    {
        auto radius = 0.5f * (section.halfWidth + section.halfDepth);
        auto sum = 0.f;

        for (const auto& fold: stack.folds)
            sum += reliefOf(fold, angle, ring.level(), radius);

        return stack.foldShare ? sum * stack.foldShare(angle, ring.level()) : sum;
    }

    Vec3 pointAt(float angle,
                 const Ring& ring,
                 float lift = 0.f,
                 bool isIroned = false) const
    {
        auto section = sectionAt(stack.sections, ring.level());
        auto x = std::sin(radians(angle));
        auto z = std::cos(radians(angle));
        auto radius =
            1.f
            / std::pow(std::pow(std::abs(x) / section.halfWidth, section.power)
                           + std::pow(std::abs(z) / section.halfDepth, section.power),
                       1.f / section.power);

        auto relief = isIroned ? 0.f : foldsAt(angle, ring, section);

        if (stack.relief && !isIroned)
            relief += stack.relief(angle, ring.level());

        // Ridges flatten out over a dome, so that they do not come through.
        auto flat = std::max(0.f, 4.f * ring.squeeze - 3.f);
        relief *= relief > 0.f ? flat * flat : ring.squeeze;

        auto outwards = relief - ring.inset + lift;
        auto distance = radius * ring.squeeze + outwards;
        auto point = Vec3 {section.x + x * distance,
                           ring.y + ring.rise,
                           section.z + z * distance};

        if (stack.deform)
            point = stack.deform(point);

        return (point - stack.origin) * stack.scale;
    }

    // Where a part meets its neighbour both take this one, which knows nothing of
    // the domes beyond: any difference would show as a line across the skin.
    Vec3 normalAtSeam(float angle, float y) const
    {
        auto lowest = stack.sections[0].y;
        auto highest = stack.sections[stack.sections.size() - 1].y;
        auto at = [&](float turn, float height)
        { return pointAt(turn, {.y = std::clamp(height, lowest, highest)}); };

        auto along = at(angle + 2.f, y) - at(angle - 2.f, y);
        auto up = at(angle, y + 0.004f) - at(angle, y - 0.004f);
        return normalize(cross(along * 100.f, up * 100.f));
    }

    bool isSeam(const Ring& ring) const
    {
        auto isBare = ring.rise == 0.f && ring.inset == 0.f && ring.squeeze == 1.f;
        return isBare
               && ((ring.y == range.from && range.start == StackEnd::Dome)
                   || (ring.y == range.to && range.end == StackEnd::Dome));
    }

    float shadeAt(float angle, const Ring& ring) const
    {
        if (ring.isInside)
            return 0.55f;

        auto section = sectionAt(stack.sections, ring.level());
        auto depth = foldsAt(angle, ring, section) * ring.squeeze;
        return std::clamp(1.f + 75.f * std::min(depth, 0.f), 0.6f, 1.f);
    }

private:
    void layOutRings()
    {
        addEnd(range.start, range.from, -1.f);
        auto firstSide = static_cast<int>(rings.size());
        std::reverse(rings.begin(), rings.begin() + firstSide);

        auto rows = std::max(
            1, static_cast<int>(std::ceil((range.to - range.from) / range.rowHeight)));

        for (int row = 0; row <= rows; ++row)
            rings.push_back(
                {.y = std::lerp(range.from,
                                range.to,
                                static_cast<float>(row) / static_cast<float>(rows))});

        addEnd(range.end, range.to, 1.f);
    }

    // The rings beyond an end, from the one next to it on.
    void addEnd(StackEnd kind, float y, float direction)
    {
        if (kind == StackEnd::Dome)
        {
            auto height = sectionAt(stack.sections, y).halfDepth * range.domeHeight;
            auto steps = std::max(
                6, static_cast<int>(0.65f * height / range.rowHeight));

            for (int step = 1; step <= steps; ++step)
            {
                auto turn = 0.5f * pi * static_cast<float>(step)
                            / static_cast<float>(steps);
                auto isTip = step == steps;

                // Below the part it goes into, whose surface it meets, by more
                // than that one's valleys move when the joint bends. Limbs have
                // hardly any and stay round.
                auto dent = stack.folds.size() == 0 ? 0.f : 0.16f * height;
                auto inset = 0.0004f + dent * std::sin(turn);
                rings.push_back({.y = y,
                                 .rise = direction * height * std::sin(turn),
                                 .squeeze = isTip ? 0.f : std::cos(turn),
                                 .inset = isTip ? 0.f : inset * std::cos(turn)});
            }
        }

        if (kind == StackEnd::Hem)
        {
            auto half = 0.5f * range.thickness;

            for (int step = 1; step <= 4; ++step)
            {
                auto turn = 0.25f * pi * static_cast<float>(step);
                rings.push_back({.y = y,
                                 .rise = direction * half * std::sin(turn),
                                 .inset = half * (1.f - std::cos(turn)),
                                 .isInside = step > 3});
            }

            auto steps = std::max(
                2, static_cast<int>(range.hollow / (2.f * range.rowHeight)));

            for (int step = 1; step <= steps; ++step)
                rings.push_back({.y = y
                                      - direction * range.hollow
                                            * static_cast<float>(step)
                                            / static_cast<float>(steps),
                                 .inset = range.thickness,
                                 .isInside = true});
        }
    }

    const Stack& stack;
    const StackRange& range;
    std::vector<Ring> rings;
};

// The way around one ring from an angle, in metres, to lay a picture on without
// stretching it. Without the folds, which would make neighbouring rows differ.
class Walk
{
public:
    Walk() = default;

    Walk(const Cutter& cutter, const Ring& ring, float startAngle)
        : start(startAngle)
    {
        for (auto direction: {-1.f, 1.f})
        {
            auto& way = direction < 0.f ? toLeft : toRight;
            auto here = cutter.pointAt(start, ring, 0.f, true);
            way.push_back(0.f);

            for (int degree = 1; degree <= farthest; ++degree)
            {
                auto next = cutter.pointAt(
                    start + direction * static_cast<float>(degree), ring, 0.f, true);
                way.push_back(way.back()
                              + std::hypot(next.x - here.x, next.z - here.z));
                here = next;
            }
        }
    }

    float metresTo(float angle) const
    {
        const auto& way = angle < start ? toLeft : toRight;
        auto degrees = std::min(std::abs(angle - start), farthest - 0.001f);
        auto whole = static_cast<std::size_t>(degrees);
        auto metres = std::lerp(
            way[whole], way[whole + 1], degrees - static_cast<float>(whole));
        return angle < start ? -metres : metres;
    }

    float angleAfter(float metres) const
    {
        const auto& way = metres < 0.f ? toLeft : toRight;
        auto after = std::size_t {1};

        while (after + 1 < way.size() && way[after] < std::abs(metres))
            ++after;

        auto part = (std::abs(metres) - way[after - 1]) / (way[after] - way[after - 1]);
        auto degrees = static_cast<float>(after - 1) + std::min(part, 1.f);
        return start + (metres < 0.f ? -degrees : degrees);
    }

private:
    static constexpr auto farthest = 100;

    float start = 0.f;
    std::vector<float> toLeft, toRight;
};

// Rows of points, each row `columns` + 1 long, into a mesh.
class Net
{
public:
    explicit Net(int columnsToUse)
        : stride(columnsToUse + 1)
    {
    }

    // Finds the normal by itself where none is given.
    void add(const Vec3& position,
             const Vec2& uv0,
             const Vec2& uv1,
             float shade,
             const Vec3& normal = {})
    {
        auto vertex = EACPModels::Vertex {};
        vertex.position = position;
        vertex.normal = normal;
        vertex.uv0 = uv0;
        vertex.uv1 = uv1;
        vertex.colour = {shade, shade, shade, 1.f};
        mesh.vertices.add(vertex);
        mesh.bounds.include(position);
    }

    // No triangle may touch the point added last.
    void leaveOut() { left.insert(mesh.vertices.size() - 1); }

    Primitive finish(bool isClosedAround)
    {
        auto rows = mesh.vertices.size() / stride;

        if (rows < 2)
            return {};

        findNormals(rows, isClosedAround);

        for (int row = 0; row + 1 < rows; ++row)
            for (int column = 0; column + 1 < stride; ++column)
            {
                auto low = row * stride + column;
                auto high = low + stride;
                addTriangle(low, low + 1, high + 1);
                addTriangle(low, high + 1, high);
            }

        return Shapes::withTangents(std::move(mesh));
    }

private:
    const Vec3& positionAt(int row, int column) const
    {
        return mesh.vertices[row * stride + column].position;
    }

    void findNormals(int rows, bool isClosedAround)
    {
        auto last = stride - 1;

        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < stride; ++column)
            {
                const auto& given = mesh.vertices[row * stride + column].normal;

                if (dot(given, given) > 0.5f)
                    continue;

                auto left = column - 1;
                auto right = column + 1;

                if (left < 0)
                    left = isClosedAround ? last - 1 : 0;

                if (right > last)
                    right = isClosedAround ? 1 : last;

                auto normalIn = [&](int at)
                {
                    auto along = positionAt(at, right) - positionAt(at, left);
                    auto up = positionAt(std::min(row + 1, rows - 1), column)
                              - positionAt(std::max(row - 1, 0), column);
                    return cross(along, up);
                };

                auto normal = normalIn(row);

                // The tip of a dome is a single point: look at the ring beside.
                if (length(normal) < 1e-9f)
                    normal = normalIn(row == 0 ? 1 : std::max(row - 1, 0));

                auto size = length(normal);
                mesh.vertices[row * stride + column].normal =
                    size > 1e-12f ? normal / size : Vec3 {0.f, 1.f, 0.f};
            }
    }

    void addTriangle(int a, int b, int c)
    {
        if (left.contains(a) || left.contains(b) || left.contains(c))
            return;

        const auto& first = mesh.vertices[a];
        const auto& second = mesh.vertices[b];
        const auto& third = mesh.vertices[c];
        auto face = cross(second.position - first.position,
                          third.position - first.position);

        // Too small to see, or folded over itself: it would face inwards.
        if (length(face) < 1e-10f
            || dot(face, first.normal + second.normal + third.normal) <= 0.f)
            return;

        mesh.indices.add(static_cast<std::uint32_t>(a));
        mesh.indices.add(static_cast<std::uint32_t>(b));
        mesh.indices.add(static_cast<std::uint32_t>(c));
    }

    Primitive mesh;
    std::set<int> left;
    int stride = 1;
};

// The same for all of a stack's parts, so that the cloth runs on.
float textureWidthOf(const Stack& stack)
{
    auto around = 0.f;

    for (const auto& section: stack.sections)
        around += pi
                  * (section.halfWidth * stack.scale.x
                     + section.halfDepth * stack.scale.z)
                  / static_cast<float>(stack.sections.size());

    return around;
}
} // namespace

SurfacePoint pointOn(const Stack& stack, float angle, float y)
{
    auto range = StackRange {
        .from = y, .to = y, .start = StackEnd::Open, .end = StackEnd::Open};
    auto cutter = Cutter {stack, range};
    auto ring = Ring {.y = y};
    return {.position = cutter.pointAt(angle, ring),
            .uv = {(angle + 180.f) / 360.f * textureWidthOf(stack), y * stack.scale.y},
            .shade = cutter.shadeAt(angle, ring)};
}

Primitive cutFrom(const Stack& stack, const StackRange& range)
{
    auto cutter = Cutter {stack, range};
    auto net = Net {range.columns};
    auto around = textureWidthOf(stack);

    for (const auto& ring: cutter.getRings())
    {
        auto up = cutter.heightOf(ring);

        for (int column = 0; column <= range.columns; ++column)
        {
            auto share =
                static_cast<float>(column) / static_cast<float>(range.columns);
            auto angle = 360.f * share - 180.f;
            auto wrapped = column == range.columns ? -180.f : angle;
            net.add(cutter.pointAt(wrapped, ring),
                    {share * around, up},
                    {},
                    cutter.shadeAt(wrapped, ring),
                    cutter.isSeam(ring) ? cutter.normalAtSeam(wrapped, ring.y)
                                        : Vec3 {});

            if (range.hole && !ring.isInside && range.hole(wrapped, ring.level()))
                net.leaveOut();
        }
    }

    return net.finish(true);
}

Primitive pictureOn(const Stack& stack,
                    const StackRange& range,
                    const PictureArea& area)
{
    struct Row
    {
        Ring ring;
        float fromTop = 0.f;
        Walk walk;
        float left = 0.f;
        float right = 0.f;
    };

    auto cutter = Cutter {stack, range};
    auto rows = std::vector<Row> {};
    auto top = area.top * stack.scale.y;


    for (const auto& ring: cutter.getRings())
    {
        auto fromTop = (top - cutter.heightOf(ring)) / area.size.y;
        auto rowsOutside =
            0.6f * range.rowHeight * stack.scale.y / area.size.y;

        auto isHem = ring.squeeze == 1.f && ring.inset > 0.001f;

        if (ring.isInside || isHem || ring.squeeze < 0.8f
            || fromTop < -rowsOutside || fromTop > 1.f + rowsOutside)
            continue;

        auto walk = Walk {cutter, ring, area.angle};
        rows.push_back({.ring = ring,
                        .fromTop = std::clamp(fromTop, 0.f, 1.f),
                        .walk = walk,
                        .left = walk.angleAfter(-0.5f * area.size.x),
                        .right = walk.angleAfter(0.5f * area.size.x)});
    }

    if (rows.size() < 2)
        return {};

    // The cloth's own columns wherever the picture covers them in every row, so
    // that its triangles are the cloth's and never dip under them.
    auto step = 360.f / static_cast<float>(range.columns);
    auto left = -1e9f;
    auto right = 1e9f;

    for (const auto& row: rows)
    {
        left = std::max(left, row.left);
        right = std::min(right, row.right);
    }

    auto shared = std::vector<float> {};

    for (auto angle = std::ceil(left / step + 0.3f) * step; angle < right - 0.3f * step;
         angle += step)
        shared.push_back(angle);

    auto net = Net {static_cast<int>(shared.size()) + 1};

    for (const auto& row: rows)
    {
        auto add = [&](float angle)
        {
            auto across = 0.5f + row.walk.metresTo(angle) / area.size.x;
            auto uv = Vec2 {std::clamp(across, 0.f, 1.f), 1.f - row.fromTop};
            net.add(cutter.pointAt(angle, row.ring, area.lift),
                    {uv.x * area.size.x, uv.y * area.size.y},
                    uv,
                    cutter.shadeAt(angle, row.ring),
                    cutter.isSeam(row.ring)
                        ? cutter.normalAtSeam(angle, row.ring.y)
                        : Vec3 {});
        };

        add(row.left);

        for (auto angle: shared)
            add(angle);

        add(row.right);
    }

    return net.finish(false);
}
} // namespace Avenger::Characters
