#include "Film/Characters/HandDetail.h"

#include "Film/Kit/Materials/Noise.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace Avenger::Characters
{
namespace
{
using EACPModels::Primitive;
using EACPModels::Vec2;
using Points = std::vector<Vec2>;

constexpr auto pi = 3.14159265f;

float smooth(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float bell(float distance, float width)
{
    return std::exp(-distance * distance / (width * width));
}

float mix(float from, float to, float share)
{
    return from + (to - from) * share;
}

// A point of the skin, found from its place in the picture.
struct Spot
{
    // About where it is, in the part's space.
    Vec3 position;

    // 1 on the back of the hand, -1 on the palm's side.
    float facing = 1.f;

    // 1 on the part's sides, 0 at the tips of its rounded ends, where the
    // chart is pinched together.
    float girth = 1.f;
};

// The skin of a part unrolled: round a flat core `core` wide on either side of
// its middle, `radius` thick, and over its ends, which are half balls. It is cut
// open along the middle of the palm's side.
struct Chart
{
    float coreAt(float z) const { return mix(core.x, core.y, share(z)); }
    float middleAt(float z) const { return mix(middle.x, middle.y, share(z)); }
    float share(float z) const { return std::clamp((z - start) / (end - start), 0.f, 1.f); }
    float halfRound(float z) const { return 2.f * coreAt(z) + pi * radius; }

    float halfWidth() const { return 2.f * std::max(core.x, core.y) + pi * radius; }
    float firstAlong() const { return start - 0.5f * pi * radius; }
    float lastAlong() const { return end + 0.5f * pi * radius; }

    // Metres round the part from the middle of its back, and along it.
    Vec2 unrolled(const Vec3& point) const
    {
        auto half = coreAt(point.z);
        auto across = point.x - middleAt(point.z);
        auto inside = std::clamp(across, -half, half);
        auto beside = across - inside;
        auto sign = across < 0.f ? -1.f : 1.f;
        auto around = 0.f;

        if (half > 0.f && std::abs(across) < half)
            around = point.y >= 0.f ? across
                                    : sign * (halfRound(point.z) - std::abs(across));
        else
            around = sign * (half + radius * std::atan2(std::abs(beside), point.y));

        auto fromAxis = std::sqrt(beside * beside + point.y * point.y);
        auto along = point.z;

        if (along < start)
            along = start - radius * std::atan2(start - point.z, fromAxis);
        else if (along > end)
            along = end + radius * std::atan2(point.z - end, fromAxis);

        return {around, along};
    }

    Spot rolled(Vec2 flat) const
    {
        auto spot = Spot {};
        auto z = flat.y;

        if (flat.y < start || flat.y > end)
        {
            auto from = flat.y < start ? start : end;
            auto angle = std::clamp((flat.y - from) / radius, -0.5f * pi, 0.5f * pi);
            z = from + radius * std::sin(angle);
            spot.girth = std::cos(angle);
        }

        auto half = coreAt(z);
        auto round = halfRound(z);

        if (std::abs(flat.x) > round)
            flat.x -= flat.x < 0.f ? -2.f * round : 2.f * round;

        auto sign = flat.x < 0.f ? -1.f : 1.f;
        auto way = std::abs(flat.x);
        auto x = way;
        auto angle = 0.f;

        if (way > half + pi * radius)
        {
            x = round - way;
            angle = pi;
        }
        else if (way > half)
        {
            x = half;
            angle = (way - half) / radius;
        }

        spot.facing = std::cos(angle);
        spot.position = {middleAt(z) + sign * (x + radius * spot.girth * std::sin(angle)),
                         radius * spot.girth * spot.facing,
                         z};
        return spot;
    }

    Vec2 core;
    Vec2 middle;
    float radius = 0.01f;
    float start = 0.f;
    float end = 0.f;

    // Where its back's middle and its first end are in the picture, in metres.
    Vec2 place;
};

// All charts in one picture, row by row.
struct Atlas
{
    static constexpr auto gutter = 0.0025f;
    static constexpr auto size = Vec2 {0.36f, 0.36f};

    Atlas()
    {
        for (size_t finger = 0; finger < 5; ++finger)
            for (size_t part = 0; part < 3; ++part)
            {
                const auto& digit = skeleton.digits[finger];
                auto& chart = charts[size_t(handChart(finger, part))];
                chart.radius = 0.5f * (digit.radii[part] + digit.radii[part + 1]);
                chart.end = digit.lengths[part] - (part == 2 ? digit.radii[3] : 0.f);
            }

        charts[palmChart] = {.core = {0.0125f, 0.026f},
                             .middle = {0.f, -0.002f},
                             .radius = 0.0145f,
                             .start = 0.f,
                             .end = 0.082f};
        charts[webChart] = {
            .core = {0.003f, 0.003f}, .radius = 0.0115f, .start = 0.f, .end = 0.034f};

        startRow();
        put(palmChart);
        put(handChart(0, 0));

        for (size_t part = 0; part < 3; ++part)
        {
            startRow();
            put(part == 0 ? webChart : handChart(0, part));

            for (size_t finger = 1; finger < 5; ++finger)
                put(handChart(finger, part));
        }
    }

    void startRow()
    {
        cursor = {gutter, cursor.y + rowHeight + gutter};
        rowHeight = 0.f;
    }

    void put(int number)
    {
        auto& chart = charts[size_t(number)];
        chart.place = {cursor.x + chart.halfWidth(), cursor.y};
        cursor.x += 2.f * chart.halfWidth() + 2.f * gutter;
        rowHeight = std::max(rowHeight, chart.lastAlong() - chart.firstAlong() + gutter);
    }

    // The chart round a place in the picture, or -1.
    int chartAt(const Vec2& metres) const
    {
        for (size_t i = 0; i < charts.size(); ++i)
        {
            const auto& chart = charts[i];
            auto along = metres.y - chart.place.y;

            if (std::abs(metres.x - chart.place.x) < chart.halfWidth() + gutter
                && along > -gutter
                && along < chart.lastAlong() - chart.firstAlong() + gutter)
                return static_cast<int>(i);
        }

        return -1;
    }

    HandSkeleton skeleton = makeHandSkeleton();
    std::array<Chart, 17> charts;
    Vec2 cursor;
    float rowHeight = 0.f;
};

const Atlas& atlas()
{
    static const auto result = Atlas {};
    return result;
}

// A curve through the points.
Points curved(const Points& points)
{
    constexpr auto steps = 7;
    auto result = Points {};
    auto count = static_cast<int>(points.size());
    auto at = [&](int i) { return points[size_t(std::clamp(i, 0, count - 1))]; };

    for (int i = 0; i + 1 < count; ++i)
        for (int step = 0; step < steps; ++step)
        {
            auto t = static_cast<float>(step) / static_cast<float>(steps);
            auto a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
            auto along = [t](float p, float q, float r, float s)
            {
                return 0.5f
                       * (2.f * q + (r - p) * t + (2.f * p - 5.f * q + 4.f * r - s) * t * t
                          + (3.f * q - p - 3.f * r + s) * t * t * t);
            };
            result.push_back({along(a.x, b.x, c.x, d.x), along(a.y, b.y, c.y, d.y)});
        }

    result.push_back(points.back());
    return result;
}

struct Nearest
{
    float distance = 1.f;

    // 0 at the curve's start, 1 at its end.
    float along = 0.f;
};

Nearest nearestOn(const Points& curve, const Vec2& point)
{
    auto result = Nearest {};
    auto pieces = curve.size() - 1;

    for (size_t i = 0; i < pieces; ++i)
    {
        auto a = curve[i];
        auto b = curve[i + 1];
        auto dx = b.x - a.x, dy = b.y - a.y;
        auto share = std::clamp(((point.x - a.x) * dx + (point.y - a.y) * dy)
                                    / std::max(dx * dx + dy * dy, 1e-12f),
                                0.f,
                                1.f);
        auto distance =
            std::hypot(point.x - a.x - dx * share, point.y - a.y - dy * share);

        if (distance < result.distance)
            result = {distance,
                      (static_cast<float>(i) + share) / static_cast<float>(pieces)};
    }

    return result;
}

// Seen from above the back of a right hand: x towards the thumb, y towards the
// fingers. They drain into two that cross the wrist.
struct Vein
{
    Points curve;
    float strength = 1.f;
};

const std::vector<Vein>& veinsOfTheBack()
{
    static const auto veins = std::vector<Vein> {
        {curved({{-0.0215f, 0.0745f}, {-0.0215f, 0.062f}, {-0.0165f, 0.048f},
                 {-0.0145f, 0.033f}, {-0.0095f, 0.018f}, {-0.0105f, 0.004f}}),
         1.f},
        {curved({{-0.0030f, 0.0785f}, {-0.0045f, 0.068f}, {-0.0095f, 0.057f},
                 {-0.0165f, 0.048f}}),
         0.8f},
        {curved({{0.0175f, 0.0770f}, {0.0160f, 0.066f}, {0.0170f, 0.054f},
                 {0.0125f, 0.040f}, {0.0150f, 0.025f}, {0.0175f, 0.008f}}),
         0.9f},
        {curved({{-0.0045f, 0.068f}, {0.0020f, 0.0570f}, {0.0050f, 0.049f},
                 {0.0125f, 0.040f}}),
         0.6f}};
    return veins;
}

const std::vector<Points>& linesOfThePalm()
{
    static const auto lines = std::vector<Points> {
        curved({{0.0350f, 0.066f}, {0.0170f, 0.063f}, {0.0040f, 0.047f}, {0.0030f, 0.022f}}),
        curved({{0.0350f, 0.067f}, {0.0120f, 0.060f}, {-0.0080f, 0.051f}, {-0.0230f, 0.040f}}),
        curved({{-0.0390f, 0.056f}, {-0.0220f, 0.063f}, {-0.0040f, 0.068f}, {0.0100f, 0.080f}})};
    return lines;
}

// What the relief is made of, all in metres or 0 to 1.
struct Relief
{
    float height = 0.f;
    float crease = 0.f;
    float vein = 0.f;
    float fold = 0.f;
};

class ReliefMaker
{
public:
    explicit ReliefMaker(const HandDetailSettings& settingsToUse)
        : settings(settingsToUse)
    {
    }

    Relief at(int chart, const Vec2& flat, const Vec2& metres) const
    {
        auto spot = atlas().charts[size_t(chart)].rolled(flat);
        auto relief = Relief {};

        if (chart == palmChart)
        {
            addBack(relief, spot, metres);
            addPalmLines(relief, spot, metres);
        }
        else if (chart != webChart)
            addFinger(relief, size_t(chart / 3), size_t(chart % 3), spot, flat, metres);

        relief.height *= smooth(0.1f, 0.5f, spot.girth);
        return relief;
    }

private:
    // Slow wandering, -1 to 1, so that no line is ruled.
    static float wander(const Vec2& metres, float feature, std::uint32_t seed)
    {
        auto tile = Vec2 {0.36f, 0.36f};
        return Noise::fractal({metres.x / tile.x, metres.y / tile.y},
                              Noise::cellsOf(tile, feature),
                              2,
                              seed);
    }

    static float grain(const Vec2& metres, const Vec2& feature, std::uint32_t seed)
    {
        auto tile = Vec2 {0.36f, 0.36f};
        return Noise::fractal({metres.x / tile.x, metres.y / tile.y},
                              Noise::cellsOf(tile, feature),
                              2,
                              seed);
    }

    void addBack(Relief& relief, const Spot& spot, const Vec2& metres) const
    {
        auto back = smooth(0.05f, 0.6f, spot.facing);

        if (back <= 0.f)
            return;

        auto place = Vec2 {spot.position.x + 0.0016f * wander(metres, 0.014f, 301),
                           spot.position.z + 0.0016f * wander(metres, 0.014f, 302)};
        const auto& digits = atlas().skeleton.digits;

        // The tendons fan out from the middle of the wrist, and flatten where
        // they run over the knuckles.
        static constexpr auto starts =
            std::array {0.f, 0.0065f, 0.0025f, -0.0020f, -0.0075f};
        static constexpr auto strengths = std::array {0.f, 0.9f, 1.f, 0.9f, 0.65f};
        auto tendons = 0.f;

        for (size_t i = 1; i < digits.size(); ++i)
        {
            auto end = digits[i].origin;
            auto share = (place.y - 0.012f) / (end.z - 0.012f);
            auto x = mix(starts[i], end.x, share);
            auto shown = smooth(0.12f, 0.6f, share) * smooth(1.04f, 0.86f, share);
            auto width = mix(0.0019f, 0.0025f, share);
            tendons = std::max(tendons,
                               strengths[i] * shown * bell(place.x - x, width));
        }

        relief.height += 0.0015f * settings.boniness * tendons * back;

        auto vein = 0.f;

        for (const auto& each: veinsOfTheBack())
        {
            auto nearest = nearestOn(each.curve, place);
            auto shown = smooth(0.f, 0.15f, nearest.along) * smooth(0.f, 0.012f, place.y)
                         * (0.75f + 0.5f * wander(metres, 0.02f, 303));
            vein = std::max(
                vein, each.strength * shown * bell(nearest.distance, 0.00135f));
        }

        relief.vein = vein * back;
        relief.height += 0.00062f * settings.veins * relief.vein;

        // Loose skin over the knuckles.
        for (size_t i = 1; i < digits.size(); ++i)
        {
            auto away = std::hypot(1.1f * (spot.position.x - digits[i].origin.x),
                                   spot.position.z - digits[i].origin.z - 0.001f);
            auto loose = bell(away, 0.0085f) * back;
            auto lines = std::abs(grain(metres, {0.009f, 0.0022f}, 304));
            auto crease = loose * smooth(0.11f, 0.f, lines);
            relief.crease = std::max(relief.crease, 0.35f * crease);
            relief.height -= 0.00008f * crease;
        }
    }

    void addPalmLines(Relief& relief, const Spot& spot, const Vec2& metres) const
    {
        auto front = smooth(0.f, -0.5f, spot.facing);

        if (front <= 0.f)
            return;

        auto place = Vec2 {spot.position.x + 0.0012f * wander(metres, 0.012f, 311),
                           spot.position.z + 0.0012f * wander(metres, 0.012f, 312)};

        for (const auto& line: linesOfThePalm())
        {
            auto nearest = nearestOn(line, place);

            // They begin at the edge of the hand, and from the back would look
            // like a cut in it.
            auto shown = smooth(1.f, 0.7f, nearest.along)
                         * smooth(0.02f, 0.3f, nearest.along);
            cut(relief, front * shown * bell(nearest.distance, 0.0007f), 0.00035f);
        }
    }

    static void cut(Relief& relief, float line, float depth)
    {
        relief.crease = std::max(relief.crease, line);
        relief.height -= depth * line;
    }

    void addFinger(Relief& relief,
                   size_t finger,
                   size_t part,
                   const Spot& spot,
                   const Vec2& flat,
                   const Vec2& metres) const
    {
        const auto& digit = atlas().skeleton.digits[finger];
        auto isThumb = finger == 0;

        // Its joints: the thumb's first is hidden in the wrist, the others'
        // first are the knuckles, whose skin is the palm's.
        if (part < 2)
            addJoint(relief,
                     spot,
                     flat,
                     metres,
                     digit.lengths[part],
                     digit.radii[part + 1],
                     jointStrength(isThumb, part + 1));

        if (part > 0)
            addJoint(relief,
                     spot,
                     flat,
                     metres,
                     0.f,
                     digit.radii[part],
                     jointStrength(isThumb, part));

        auto front = smooth(0.1f, -0.5f, spot.facing);

        // Where the finger leaves the palm.
        if (!isThumb && part == 0)
        {
            auto line = flat.y - 0.45f * digit.lengths[0]
                        + 0.001f * wander(metres, 0.008f, 321);
            cut(relief, front * bell(line, 0.00055f), 0.0003f);
        }

        if (part == 2)
            addNailFold(relief, digit, isThumb, spot);
    }

    static float jointStrength(bool isThumb, size_t joint)
    {
        if (isThumb)
            return joint == 1 ? 0.45f : 0.85f;

        return joint == 1 ? 1.f : 0.6f;
    }

    // Lines over a joint, bent away from its middle like brackets, and one or
    // two straight folds under it.
    void addJoint(Relief& relief,
                  const Spot& spot,
                  const Vec2& flat,
                  const Vec2& metres,
                  float centre,
                  float radius,
                  float strength) const
    {
        auto along = (flat.y - centre) / radius;

        if (std::abs(along) > 1.6f)
            return;

        auto across = flat.x / radius;
        auto back = smooth(-0.05f, 0.5f, spot.facing);
        auto front = smooth(0.1f, -0.4f, spot.facing);
        auto wavy = along + 0.13f * wander(metres, 0.0045f, 331)
                    + 0.05f * wander(metres, 0.0016f, 332);

        struct Line
        {
            float place, depth, width;
        };
        static constexpr auto lines = std::array {Line {-0.62f, 0.45f, 0.050f},
                                                  Line {-0.36f, 0.85f, 0.055f},
                                                  Line {-0.12f, 1.f, 0.060f},
                                                  Line {0.13f, 0.9f, 0.055f},
                                                  Line {0.36f, 0.7f, 0.050f},
                                                  Line {0.60f, 0.35f, 0.050f}};
        auto depth = 0.00010f * strength * (0.6f + 0.5f * settings.boniness);

        for (const auto& line: lines)
        {
            auto bent = line.place * (1.f + 0.22f * across * across);
            auto broken = smooth(-0.55f, 0.1f, wander(metres, 0.004f, 333) + 0.3f);
            auto shown = line.depth * back * broken * smooth(1.15f, 0.55f, std::abs(across));
            auto here = shown * bell(wavy - bent, line.width);

            // Fine lines: they shade the skin less than a deep fold does.
            relief.crease = std::max(relief.crease, 0.4f * strength * here);
            relief.height -= depth * here;
        }

        // The loose skin between them.
        auto loose = back * strength * bell(along, 0.75f) * smooth(1.2f, 0.5f, std::abs(across));
        relief.height += 0.00005f * loose * grain(metres, {0.004f, 0.0012f}, 334);

        auto under = front * strength;
        cut(relief, under * bell(wavy + 0.02f, 0.06f), 0.00032f);
        cut(relief, 0.55f * under * bell(wavy - 0.27f, 0.05f), 0.0002f);
    }

    void addNailFold(Relief& relief,
                     const HandSkeleton::Digit& digit,
                     bool isThumb,
                     const Spot& spot) const
    {
        if (spot.facing < -0.2f)
            return;

        auto nail = nailOutline(digit, isThumb);
        auto corner = 0.5f * nail.halfWidth;
        auto x = std::abs(spot.position.x) - nail.halfWidth + corner;
        auto z = nail.root + corner - spot.position.z;
        auto outside = std::hypot(std::max(x, 0.f), std::max(z, 0.f))
                       + std::min(std::max(x, z), 0.f) - corner;
        auto shown = smooth(nail.edge + 0.001f, nail.edge - 0.002f, spot.position.z);
        relief.fold = shown * bell(outside - 0.0006f, 0.0008f);
        relief.height += 0.00034f * shown * bell(outside - 0.0010f, 0.0008f);
        cut(relief, 0.8f * shown * bell(outside, 0.00035f), 0.00012f);
    }

    HandDetailSettings settings;
};

SurfaceTexel handTexel(const ReliefMaker& maker, float veins, float variation, const Vec2& uv)
{
    auto metres = Vec2 {uv.x * Atlas::size.x, uv.y * Atlas::size.y};
    auto texel = Materials::skinTexel(metres, variation);
    auto number = atlas().chartAt(metres);

    if (number < 0)
        return texel;

    const auto& chart = atlas().charts[size_t(number)];
    auto flat = Vec2 {metres.x - chart.place.x,
                      metres.y - chart.place.y + chart.firstAlong()};
    auto relief = maker.at(number, flat, metres);

    // The pores are squeezed where a chart ends in a point.
    texel.height *= smooth(0.15f, 0.6f, chart.rolled(flat).girth);
    texel.height += relief.height;

    auto blue = relief.vein * veins;
    auto crease = relief.crease;
    texel.colour = texel.colour
                   * Vec3 {1.f - 0.26f * blue, 1.f - 0.10f * blue, 1.f - 0.02f * blue}
                   * Vec3 {1.f - 0.16f * crease, 1.f - 0.30f * crease, 1.f - 0.32f * crease}
                   * Vec3 {1.f, 1.f - 0.10f * relief.fold, 1.f - 0.10f * relief.fold};
    texel.roughness += 0.1f * crease;
    texel.occlusion *= 1.f - 0.35f * crease;
    return texel;
}
} // namespace

NailOutline nailOutline(const HandSkeleton::Digit& digit, bool isThumb)
{
    auto outline = NailOutline {};
    outline.root = (isThumb ? 0.37f : 0.41f) * digit.lengths[2];
    outline.edge = digit.lengths[2] - 0.4f * digit.radii[3];
    outline.halfWidth = (isThumb ? 0.86f : 0.8f) * digit.radii[3];
    return outline;
}

Primitive withHandUvs(Primitive mesh,
                      int number,
                      const std::function<Vec3(const Vec3&)>& toChart)
{
    using Index = std::remove_cvref_t<decltype(mesh.indices[0])>;
    const auto& chart = atlas().charts[size_t(number)];
    auto old = mesh.vertices;
    auto known = std::map<std::tuple<Index, bool>, Index> {};
    mesh.vertices.clear();

    for (int first = 0; first + 2 < mesh.indices.size(); first += 3)
    {
        auto points = std::array<Vec3, 3> {};
        auto flat = std::array<Vec2, 3> {};
        auto least = 1.f;
        auto most = -1.f;

        for (size_t i = 0; i < 3; ++i)
        {
            auto source = static_cast<int>(mesh.indices[first + int(i)]);
            points[i] = toChart(old[source].position);
            flat[i] = chart.unrolled(points[i]);
            least = std::min(least, flat[i].x);
            most = std::max(most, flat[i].x);
        }

        // Across the cut the picture goes on beyond the chart's side.
        auto isCut = most - least > chart.halfRound(points[0].z);

        for (size_t i = 0; i < 3; ++i)
        {
            auto& index = mesh.indices[first + int(i)];
            auto isMoved = isCut && flat[i].x < 0.f;
            auto next = static_cast<Index>(mesh.vertices.size());
            auto [found, isNew] = known.try_emplace({index, isMoved}, next);

            if (isNew)
            {
                auto vertex = old[static_cast<int>(index)];
                auto half = chart.halfRound(points[i].z);
                auto x = isMoved ? std::min(flat[i].x + 2.f * half, half + Atlas::gutter)
                                 : flat[i].x;
                vertex.uv0 = {x + chart.place.x,
                              flat[i].y - chart.firstAlong() + chart.place.y};
                mesh.vertices.add(vertex);
            }

            index = found->second;
        }
    }

    return Shapes::withTangents(std::move(mesh));
}

EACPModels::Material handSkin(StageBuilder& builder,
                              const Materials::SkinSettings& skin,
                              const HandDetailSettings& detail)
{
    auto recipe = SurfaceRecipe {};
    recipe.size = Atlas::size;
    recipe.width = 2048;
    recipe.height = 2048;
    recipe.isTinted = true;
    recipe.texel = [maker = ReliefMaker {detail},
                    veins = detail.veins,
                    variation = skin.variation](const Vec2& uv)
    { return handTexel(maker, veins, variation, uv); };

    auto material = Materials::skin(builder, skin);
    setTextures(
        material,
        surfaceTextures(
            builder,
            textureKey("hand-skin", detail.boniness, detail.veins, skin.variation),
            recipe));
    material.name = "HandSkin";
    return material;
}
} // namespace Avenger::Characters
