#include "Film/Characters/HeadStyles.h"

#include "Film/Core/Shapes.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Materials/Noise.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
using namespace Shapes;

namespace
{
constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto radians = pi / 180.f;
using Index = std::uint32_t;

// The same numbers every time, one after the other.
class Dice
{
public:
    explicit Dice(int seedToUse)
        : seed(seedToUse)
    {
    }

    // -1 to 1.
    float swing() { return 2.f * share() - 1.f; }
    float share() { return Noise::randomAt(++count, seed, 77); }

private:
    int seed = 0;
    int count = 0;
};

template <int count>
float alongAngles(const float (&angles)[count], const float (&values)[count], float angle)
{
    for (int i = 0; i + 1 < count; ++i)
        if (angle <= angles[i + 1])
        {
            auto t = smoothStep(angles[i], angles[i + 1], angle);
            return values[i] + (values[i + 1] - values[i]) * t;
        }

    return values[count - 1];
}

// The height where hair starts, by the angle from the front: forehead, temple,
// sideburn, over the ear, nape.
float hairline(HairStyle style, float azimuth)
{
    static constexpr float angles[] = {0.f, 30.f, 50.f, 62.f, 74.f, 84.f, 108.f, 124.f, 180.f};
    static constexpr float neat[] = {
        0.139f, 0.137f, 0.126f, 0.108f, 0.056f, 0.078f, 0.080f, 0.032f, 0.010f};
    static constexpr float low[] = {
        0.136f, 0.133f, 0.120f, 0.092f, 0.040f, 0.050f, 0.050f, 0.012f, -0.012f};
    static constexpr float tossed[] = {
        0.126f, 0.122f, 0.106f, 0.084f, 0.045f, 0.052f, 0.050f, 0.012f, -0.012f};
    auto turn = std::abs(azimuth);

    if (style == HairStyle::Shaggy)
    {
        // Uneven over the forehead and the temples, where a clean edge looks like a wig's.
        auto uneven = 0.002f + 0.008f * Noise::fractal({azimuth / 360.f + 0.5f, 0.5f}, {44, 4}, 2, 53);
        return alongAngles(angles, tossed, turn) + uneven * smoothStep(68.f, 54.f, turn);
    }

    // Shorn but never trimmed: it runs down in front of the ear and into the nape.
    static constexpr float shorn[] = {
        0.139f, 0.137f, 0.126f, 0.104f, 0.040f, 0.030f, 0.040f, 0.022f, 0.012f};

    if (style == HairStyle::Bald)
    {
        auto frayed = Noise::fractal({azimuth / 360.f + 0.5f, 0.5f}, {40, 4}, 3, 54);
        return alongAngles(angles, shorn, turn) + 0.008f * frayed;
    }

    auto isLong = style == HairStyle::BigCurls || style == HairStyle::SideFringe;
    return isLong ? alongAngles(angles, low, turn) : alongAngles(angles, neat, turn);
}

struct Root
{
    SkinSpot spot;
    Vec3 place;
    Vec3 out;
};

// Evenly over the scalp, `spacing` apart, each strewn about a little.
Vector<Root> scalpRoots(const HeadSurface& surface,
                        HairStyle style,
                        float spacing,
                        float margin,
                        int seed)
{
    auto dice = Dice {seed};
    auto roots = Vector<Root> {};
    auto heights = Vector<float> {};

    for (auto h = -0.01f; h < HeadSurface::domeStart; h += spacing)
        heights.add(h);

    auto step = spacing / 0.085f / radians;

    for (auto degrees = 0.5f * step; degrees < 90.f; degrees += step)
        heights.add(surface.domeHeight(degrees));

    for (auto height: heights)
    {
        auto beside = surface.point({90.f, height});
        auto before = surface.point({150.f, height});
        auto reach = std::max(length(Vec3 {beside.x, 0.f, beside.z}),
                              length(Vec3 {before.x, 0.f, before.z}));
        auto count = std::max(3, static_cast<int>(2.f * pi * reach / spacing));

        for (int i = 0; i < count; ++i)
        {
            auto turn = (static_cast<float>(i) + 0.8f * dice.share()) / static_cast<float>(count);
            auto spot = SkinSpot {turn * 360.f - 180.f, height + 0.35f * spacing * dice.swing()};
            spot.height = std::min(spot.height, surface.domeHeight(89.f));

            if (spot.height < hairline(style, spot.azimuth) + margin)
                continue;

            roots.add({spot, surface.point(spot), surface.normal(spot)});
        }
    }

    return roots;
}

// Where a surface bends sharply back, leans its normals until they are in front
// of every face.
Primitive leanedOut(Primitive mesh)
{
    // A cross product of millimetres is too short for normalize().
    constexpr auto large = 1e4f;

    for (int attempt = 0; attempt < 40; ++attempt)
    {
        auto isDone = true;

        for (int i = 0; i < mesh.indices.size(); i += 3)
        {
            auto& a = mesh.vertices[static_cast<int>(mesh.indices[i])];
            auto& b = mesh.vertices[static_cast<int>(mesh.indices[i + 1])];
            auto& c = mesh.vertices[static_cast<int>(mesh.indices[i + 2])];
            auto face = normalize(
                cross((b.position - a.position) * large, (c.position - a.position) * large));

            if (dot(face, face) < 0.5f || dot(face, a.normal + b.normal + c.normal) >= 0.f)
                continue;

            isDone = false;

            for (auto* vertex: {&a, &b, &c})
                vertex->normal = normalize(vertex->normal + face * 0.2f);
        }

        if (isDone)
            break;
    }

    return mesh;
}

struct ScalpPlace
{
    SkinSpot spot;

    // From the hairline, in metres.
    float along = 0.f;
};

// `rise` goes from 0 at the hairline to 1 on the crown.
ScalpPlace scalpAt(const HeadSurface& surface, HairStyle style, float azimuth, float rise)
{
    auto from = hairline(style, azimuth);
    auto arc = HeadSurface::domeStart - from;
    auto dome = 0.128f;
    auto along = rise * (std::max(arc, 0.f) + dome);

    if (arc > 0.f && along < arc)
        return {{azimuth, from + along}, along};

    if (arc > 0.f)
        return {{azimuth, surface.domeHeight(90.f * (along - arc) / dome)}, along};

    auto start = std::asin(std::clamp((from - HeadSurface::domeStart)
                                          / (surface.domeHeight(90.f) - HeadSurface::domeStart),
                                      0.f,
                                      1.f))
                 / radians;
    return {{azimuth, surface.domeHeight(start + (90.f - start) * rise)}, along};
}

// A grid whose last row is one point.
void addGridTriangles(Primitive& mesh, int columns, int rows)
{
    auto index = [&](int column, int row)
    { return static_cast<Index>(row * (columns + 1) + column); };

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            for (auto corner:
                 {index(column, row), index(column + 1, row), index(column + 1, row + 1)})
                mesh.indices.add(corner);

            if (row + 1 < rows)
                for (auto corner:
                     {index(column, row), index(column + 1, row + 1), index(column, row + 1)})
                    mesh.indices.add(corner);
        }
}

// How much thicker hair is on the crown than at the sides, 0 to 1.
float topShare(const Vec3& place)
{
    return smoothStep(0.085f, 0.155f, place.y);
}

// A cap over the scalp that fills the gaps between the locks.
Primitive makeCap(const HeadSurface& surface,
                  HairStyle style,
                  float thickness,
                  float roughness,
                  float shade,
                  float strandScale = 1.f,
                  float moreOnTop = 0.f)
{
    constexpr auto columns = 72;
    constexpr auto rows = 22;
    auto mesh = Primitive {};

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column <= columns; ++column)
        {
            auto azimuth = 360.f * static_cast<float>(column) / columns - 180.f;
            auto t = static_cast<float>(row) / rows;

            // Rows close together at the hairline, where the cap comes out of
            // the skin.
            auto rise = std::pow(t, 1.35f);
            auto [spot, along] = scalpAt(surface, style, azimuth, rise);
            auto out = surface.normal(spot);
            auto uv = Vec2 {azimuth / 360.f + 0.5f, along / 0.3f};
            auto bumps = Noise::fractal({uv.x, uv.y}, {40, 22}, 3, 41);
            auto grown = smoothStep(0.f, 0.05f, rise);
            auto place = surface.point(spot);
            auto deep = thickness;

            // Only gradually, or the fringe would start as a step.
            if (moreOnTop > 0.f)
                deep += moreOnTop * topShare(place) * smoothStep(0.f, 0.2f, rise);

            auto lift = -0.0012f + grown * (deep + 0.0012f + roughness * bumps);
            auto vertex = Vertex {};
            vertex.position = place + out * lift;
            vertex.uv0 = {azimuth * radians * 0.085f, -along * strandScale};
            vertex.colour = {shade, shade, shade, 1.f};
            mesh.vertices.add(vertex);
        }

    addGridTriangles(mesh, columns, rows);
    return withTangents(leanedOut(withSmoothNormals(std::move(mesh), 180.f)));
}

struct Flow
{
    // Which way a hair at this root lies along the head.
    std::function<Vec3(const Root&)> direction;

    float length = 0.03f;
    float unevenness = 0.25f;

    // How steeply it leaves the skin, 0 to 1, and how it bends down over its
    // length.
    float lift = 0.35f;
    float weight = 0.3f;

    // How far it stays from the skin, and how wildly it wanders.
    float clearance = 0.004f;
    float farthest = 0.f;
    float mess = 0.1f;

    float width = 0.009f;
    float thickness = 0.003f;
    int steps = 5;
};

Primitive growLocks(const HeadSurface& surface,
                    const Vector<Root>& roots,
                    const Flow& flow,
                    int seed)
{
    auto dice = Dice {seed};
    auto result = Primitive {};

    for (const auto& root: roots)
    {
        auto along = flow.direction(root);
        along = normalize(along - root.out * dot(along, root.out));
        auto aside = cross(root.out, along);
        along = normalize(along + aside * (flow.mess * 2.2f * dice.swing()));
        auto heading = normalize(along + root.out * (flow.lift * (0.7f + 0.6f * dice.share())));
        auto reach = flow.length * (1.f + flow.unevenness * dice.swing());
        auto step = reach / static_cast<float>(flow.steps);
        auto place = root.place - root.out * 0.002f;
        auto layer = flow.clearance * (0.5f + dice.share());
        auto wander = flow.mess * dice.swing();
        auto path = Vector<Vec3> {};
        path.add(place);

        for (int i = 0; i < flow.steps; ++i)
        {
            place += heading * step;
            place = surface.pushedOut(place, layer, flow.farthest);
            path.add(place);
            heading = normalize(heading + Vec3 {0.f, -flow.weight, 0.f} + aside * (0.35f * wander)
                                - root.out * (0.25f * flow.lift));
        }

        auto shade = 0.75f + 0.6f * dice.share();
        // Drawn one by one: compilers disagree on the order of a call's arguments.
        auto width = flow.width * (0.7f + 0.6f * dice.share());
        auto seed = dice.share();
        append(result, makeLock(path, width, flow.thickness, root.out, shade, seed));
    }

    return result;
}

Vec3 fromCrown(const Root& root)
{
    return root.place - Vec3 {0.012f, 0.19f, -0.045f};
}

// Combed forward from the crown and a little to one side, down at the sides
// and back.
Vec3 combedForward(const Root& root)
{
    auto top = smoothStep(0.10f, 0.15f, root.place.y);
    auto forward = Vec3 {-0.25f, 0.f, 1.f} * (top * smoothStep(-0.06f, -0.02f, root.place.z));
    return normalize(fromCrown(root)) + forward + Vec3 {0.f, -0.25f, 0.25f};
}

Vec3 brushedAside(const Root& root)
{
    auto top = smoothStep(0.125f, 0.155f, root.place.y);
    return normalize(fromCrown(root)) * (1.f - 0.8f * top) + Vec3 {-0.9f, 0.1f, 0.55f} * top
           + Vec3 {0.f, -0.35f, 0.f};
}

// Over the head's left eye.
constexpr auto partingX = 0.030f;

// The outline of a thick head of curls: out from the scalp all round, and down
// over the ears and the neck. The loose ends hang to the shoulders below it.
Vec3 mopPoint(const HeadSurface& surface, float azimuth, float rise)
{
    static constexpr float angles[] = {0.f, 35.f, 62.f, 88.f, 130.f, 180.f};
    static constexpr float sides[] = {0.025f, 0.030f, 0.043f, 0.056f, 0.054f, 0.045f};
    static constexpr float drops[] = {0.f, 0.f, 0.070f, 0.128f, 0.112f, 0.080f};
    auto turn = std::abs(azimuth);
    auto spot = scalpAt(surface, HairStyle::BigCurls, azimuth, rise).spot;

    // Round at its lower edge.
    auto missing = 1.f - std::min(rise / 0.22f, 1.f);
    auto grown = std::sqrt(std::max(0.f, 1.f - missing * missing));
    auto side = alongAngles(angles, sides, turn);
    auto thickness = side + (0.038f - side) * smoothStep(0.35f, 0.8f, rise);
    auto drop = alongAngles(angles, drops, turn) * smoothStep(0.55f, 0.05f, rise);
    return surface.point(spot) + surface.normal(spot) * (grown * thickness - 0.0015f)
           - Vec3 {0.f, grown * drop, 0.f};
}

Vec3 mopNormal(const HeadSurface& surface, float azimuth, float rise)
{
    constexpr auto large = 1e3f;
    auto low = std::clamp(rise - 0.02f, 0.f, 0.94f);
    auto across =
        mopPoint(surface, azimuth + 3.f, rise) - mopPoint(surface, azimuth - 3.f, rise);
    auto up = mopPoint(surface, azimuth, low + 0.04f) - mopPoint(surface, azimuth, low);
    return normalize(cross(across * large, up * large));
}

// How far the locks of a mop stand out of it, -1 to 1.
float mopLumps(float azimuth, float rise)
{
    auto calm = smoothStep(0.f, 0.08f, rise) * smoothStep(1.f, 0.9f, rise);
    return calm * Noise::fractal({azimuth / 360.f + 0.5f, rise}, {17, 8}, 3, 43, 0.6f);
}

constexpr auto mopLumpHeight = 0.019f;

// How loose the curls are, 0 to 1: small and tight on the head, long waves below
// the ears.
float mopLooseness(const Vec3& place)
{
    return smoothStep(0.060f, -0.040f, place.y);
}

// The dark, lumpy inside of a mop, which no skin shows through.
Primitive makeMop(const HeadSurface& surface)
{
    constexpr auto columns = 76;
    constexpr auto rows = 26;
    auto mesh = Primitive {};

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column <= columns; ++column)
        {
            auto azimuth = 360.f * static_cast<float>(column) / columns - 180.f;
            auto rise = std::pow(static_cast<float>(row) / rows, 1.25f);
            auto lumps = mopLumps(azimuth, rise);
            auto shade = 0.42f + 0.5f * lumps;
            auto sunk = 0.004f * smoothStep(0.f, 0.08f, rise);
            auto vertex = Vertex {};
            vertex.position =
                mopPoint(surface, azimuth, rise)
                + mopNormal(surface, azimuth, rise) * (mopLumpHeight * lumps - sunk);
            vertex.uv0 = {azimuth * radians * 0.12f, -0.26f * rise};
            vertex.colour = {shade, shade, shade, 1.f};
            mesh.vertices.add(vertex);
        }

    addGridTriangles(mesh, columns, rows);
    return withTangents(leanedOut(withSmoothNormals(std::move(mesh), 180.f)));
}

// Evenly over a mop, `spacing` apart on average and farther where the locks are
// long. The spots' heights are the rise, 0 to 1.
Vector<Root> mopRoots(const HeadSurface& surface, float spacing, int seed)
{
    constexpr auto bands = 48;
    constexpr auto parts = 24;
    auto dice = Dice {seed};
    auto roots = Vector<Root> {};
    auto due = 0.f;

    for (int band = 0; band < bands; ++band)
    {
        auto from = static_cast<float>(band) / bands;
        auto area = 0.f;

        for (int i = 0; i < parts; ++i)
        {
            auto azimuth = 360.f * static_cast<float>(i) / parts - 180.f;
            auto here = mopPoint(surface, azimuth, from);
            area += length(mopPoint(surface, azimuth + 360.f / parts, from) - here)
                    * length(mopPoint(surface, azimuth, from + 1.f / bands) - here)
                    * (1.f - 0.45f * mopLooseness(here));
        }

        due += area / (spacing * spacing);
        auto count = static_cast<int>(due);
        due -= static_cast<float>(count);
        auto start = dice.share();

        for (int i = 0; i < count; ++i)
        {
            auto turn =
                start + (static_cast<float>(i) + 0.9f * dice.share()) / static_cast<float>(count);
            auto azimuth = 360.f * (turn - std::floor(turn)) - 180.f;
            auto rise = std::min(from + dice.share() / bands, 0.99f);
            auto out = mopNormal(surface, azimuth, rise);
            auto place = mopPoint(surface, azimuth, rise)
                         + out * (mopLumpHeight * mopLumps(azimuth, rise));
            roots.add({{azimuth, rise}, place, out});
        }
    }

    return roots;
}

struct RibbonLook
{
    // The less spread and the lighter the root, the smoother the mass.
    float spread = 0.6f;
    float rootTone = 0.45f;

    // Runs out to a fine point.
    bool isPointed = false;

    // For ribbons that bend round the head: the way out at each point of the path.
    Vector<Vec3> outs;
};

// A thin ribbon of hair, its face turned outwards, give or take `roll` radians.
// Its normals are those of the whole mop there, spread a little across it, so
// many of them are shaded as one soft mass and not as wires.
Primitive makeRibbon(const Vector<Vec3>& path,
                     float width,
                     const Vec3& middleOut,
                     float roll,
                     float shade,
                     float seed,
                     const RibbonLook& look = {})
{
    auto mesh = Primitive {};
    auto last = path.size() - 1;
    auto along = 0.f;
    auto before = Vec3 {};

    for (int i = 0; i <= last; ++i)
    {
        auto out = look.outs.empty() ? middleOut : look.outs[i];
        auto heading = normalize(path[std::min(i + 1, last)] - path[std::max(i - 1, 0)]);
        auto side = cross(heading, out);

        if (length(side) < 0.25f)
            side = i > 0? before - heading * dot(before, heading)
                         : cross(heading, Vec3 {out.y, out.z, out.x});

        side = normalize(side);
        before = side;

        if (i > 0)
            along += length(path[i] - path[i - 1]);

        auto up = cross(side, heading);
        auto across = side * std::cos(roll) + up * std::sin(roll);
        auto t = static_cast<float>(i) / static_cast<float>(last);
        auto taper = look.isPointed ? 1.f - 0.95f * smoothStep(0.25f, 1.f, t)
                                    : std::sqrt(std::max(0.f, 1.f - t * t * t));
        auto reach = 0.5f * width * taper;

        // Lit from outside, dark near the roots.
        auto tone = shade * (look.rootTone + (1.f - look.rootTone) * smoothStep(0.f, 0.5f, t));

        for (auto edge: {-1.f, 1.f})
        {
            if (i == last && edge > 0.f)
                break;

            auto vertex = Vertex {};
            vertex.position = path[i] + across * (edge * reach);
            vertex.normal = normalize(out + up * 0.5f + across * (look.spread * edge));
            vertex.uv0 = {seed + 0.5f * edge * width, seed * 3.f + along};
            vertex.colour = {tone, tone, tone, 1.f};
            mesh.vertices.add(vertex);
        }
    }

    for (int i = 0; i < last; ++i)
    {
        auto a = static_cast<Index>(i * 2);

        for (auto index: {a, a + 1, a + 2})
            mesh.indices.add(index);

        if (i + 1 < last)
            for (auto index: {a + 1, a + 3, a + 2})
                mesh.indices.add(index);
    }

    mesh = withTangents(leanedOut(std::move(mesh)));
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

// A small corkscrew on the outside of a mop, lying any way and falling a little;
// low down a long, wavy lock that hangs.
Primitive makeRinglet(const Root& root, Dice& dice)
{
    auto loose = mopLooseness(root.place);
    auto stray = Vec3 {dice.swing(), dice.swing(), dice.swing()} * (1.f - 0.25f * loose);
    auto heading = normalize(root.out * ((0.35f + 0.5f * dice.share()) * (1.f - 0.5f * loose))
                             + stray + Vec3 {0.f, -0.25f - 0.75f * loose, 0.f});
    auto reach = (0.026f + 0.016f * dice.share()) * (1.f + 0.75f * loose);

    // Short over the forehead, so that no strings hang into the face.
    auto brow = smoothStep(0.14f, 0.05f, root.spot.height)
                * smoothStep(66.f, 48.f, std::abs(root.spot.azimuth));
    reach *= 1.f - 0.4f * brow;
    auto droop = (0.09f + 0.05f * loose) * (1.f - brow);

    auto radius = (0.0038f + 0.0032f * dice.share()) * (1.f + 0.8f * loose);
    auto turns = 1.1f + 0.4f * dice.share();
    auto phase = 2.f * pi * dice.share();
    auto hand = dice.share() < 0.5f ? -1.f : 1.f;
    constexpr auto steps = 7;
    auto centre = root.place - root.out * 0.007f;
    auto path = Vector<Vec3> {};

    for (int i = 0; i <= steps; ++i)
    {
        auto t = static_cast<float>(i) / steps;
        auto side = normalize(cross(heading, Vec3 {0.31f, 0.2f, 0.93f}));
        auto up = cross(side, heading);
        auto angle = phase + hand * 2.f * pi * turns * t;
        auto wide = radius * smoothStep(0.f, 0.2f, t) * (1.f - 0.35f * t);
        path.add(centre + (side * std::cos(angle) + up * std::sin(angle)) * wide);
        centre += heading * (reach / steps);
        heading = normalize(heading + Vec3 {0.f, -droop, 0.f});
    }

    // Locks that stand out catch the light, those between them do not.
    auto lumps = mopLumps(root.spot.azimuth, root.spot.height);
    auto shade = std::max(0.35f, 0.8f + 0.35f * dice.share() + 0.9f * lumps);
    auto width = (0.0031f + 0.0014f * dice.share()) * (1.f + 0.7f * loose);
    auto tilt = 0.5f * dice.swing();
    auto seed = dice.share();
    return makeRibbon(path, width, root.out, tilt, shade, seed);
}

constexpr auto neatSides = 0.0075f;
constexpr auto neatTop = 0.0125f;

// The place brought to `height` over the bare scalp.
Vec3 overScalp(const HeadSurface& surface, const Vec3& place, float height)
{
    auto level = std::min(place.y, HeadSurface::domeStart);
    auto skin = surface.point({std::atan2(place.x, place.z) / radians, level});
    auto reach = length(Vec3 {skin.x, 0.f, skin.z}) + height;
    auto dome = surface.domeHeight(90.f) - HeadSurface::domeStart + height;
    auto across = length(Vec3 {place.x, 0.f, place.z}) / reach;
    auto up = (place.y - level) / dome;
    auto centre = Vec3 {0.f, level, 0.f};
    return centre + (place - centre) / std::sqrt(across * across + up * up);
}

// Short, thick, straight hair: ribbons that lie on one another, all at the same
// height over the skin, their tips a little past the hairline.
Primitive makeNeatHair(const HeadSurface& surface, HairStyle style)
{
    auto dice = Dice {6};
    auto result = Primitive {};

    for (const auto& root: scalpRoots(surface, style, 0.0066f, 0.001f, 5))
    {
        auto edge = surface.point({root.spot.azimuth, hairline(style, root.spot.azimuth)});
        auto inside = length(root.place - edge);
        auto past = 0.004f + 0.008f * dice.share();
        auto reach = std::min(inside + past, 0.040f + 0.014f * dice.share());
        auto layer = 0.70f + 0.45f * dice.share();
        auto sway = 0.16f * dice.swing();
        constexpr auto steps = 5;
        auto path = Vector<Vec3> {};
        auto place = root.place;
        auto middle = root.out;

        for (int i = 0; i <= steps; ++i)
        {
            auto azimuth = std::atan2(place.x, place.z) / radians;
            auto line = surface.point({azimuth, hairline(style, azimuth)}).y;
            auto deep = (neatSides + neatTop * topShare(place))
                        * (0.35f + 0.65f * smoothStep(-0.004f, 0.022f, place.y - line));

            // The root is under the others, the tip lies on them.
            auto t = static_cast<float>(i) / steps;
            auto height = deep * (layer - 0.35f * smoothStep(0.4f, 0.f, t));
            place = overScalp(surface, place, height);
            path.add(place);

            auto out = normalize(place - Vec3 {0.f, std::min(place.y, 0.085f), -0.012f});

            if (i == steps / 2)
                middle = out;

            auto along = combedForward({root.spot, place, out});
            along = normalize(along - out * dot(along, out));
            place += normalize(along + cross(out, along) * sway) * (reach / steps);
        }

        auto width = 0.0048f + 0.0024f * dice.share();
        auto tilt = 0.12f * dice.swing();
        auto shade = 0.72f + 0.5f * dice.share();
        auto seed = dice.share();
        append(result,
               makeRibbon(path,
                          width,
                          middle,
                          tilt,
                          shade,
                          seed,
                          {.spread = 0.22f, .rootTone = 0.75f}));
    }

    return result;
}

// Where straight, parted hair ends, by the angle from the front, the head's right
// negative: high over the forehead, in front of the ear at the temples, and on
// the nape.
float straightEnds(float azimuth)
{
    static constexpr float angles[] = {
        -180.f, -125.f, -100.f, -78.f, -64.f, -48.f, -28.f, 0.f, 20.f, 45.f, 62.f, 78.f, 100.f,
        125.f,  180.f};
    static constexpr float heights[] = {-0.015f, -0.010f, 0.030f, 0.052f, 0.074f,
                                        0.087f,  0.095f,  0.107f, 0.121f, 0.108f,
                                        0.084f,  0.054f,  0.030f, -0.010f, -0.015f};
    return alongAngles(angles, heights, azimuth);
}

// How far the outside of straight hair is from the scalp. Headphones press it down
// under their band; before it, it keeps its volume.
float straightDepth(const Vec3& place, bool isPressed)
{
    auto top = isPressed ? 0.0125f + 0.0085f * smoothStep(0.018f, 0.055f, place.z) : 0.021f;
    return 0.0078f + (top - 0.0078f) * topShare(place);
}

// From the parting across the top, then down, at the temples a little back.
Vec3 straightFlow(const Vec3& place)
{
    auto side = place.x > partingX ? 0.8f : -1.f;
    auto front = smoothStep(0.f, 0.06f, place.z);
    auto back = smoothStep(-0.03f, -0.08f, place.z);
    auto low = smoothStep(0.150f, 0.105f, place.y);
    return {side * (1.f - 0.6f * back),
            -0.45f - 0.5f * back - 0.7f * low,
            0.5f * front * (1.f - low) - 0.12f * low * (1.f - back) - 0.5f * back};
}

struct StraightHair
{
    // How far out it lies, as a share of the hair's depth, and more in metres.
    float layer = 1.f;
    float extra = 0.f;
    float reach = 0.08f;

    // Off the common flow, and its end off the common edge, in metres.
    float sway = 0.f;
    float past = 0.f;
    float width = 0.003f;
    float shade = 1.f;
    float seed = 0.f;
};

Primitive makeStraightHair(const HeadSurface& surface,
                           const Root& root,
                           const StraightHair& hair,
                           bool isPressed)
{
    constexpr auto step = 0.004f;
    auto fine = Vector<Vec3> {};
    auto place = root.place;

    for (auto gone = 0.f; gone < hair.reach; gone += step)
    {
        auto azimuth = std::atan2(place.x, place.z) / radians;
        auto end = straightEnds(azimuth) - hair.past;

        // Never over his eyes.
        if (place.z > 0.045f)
            end = std::max(end, 0.0855f);

        auto above = place.y - end;

        if (above < 0.f && fine.size() > 2)
            break;

        // The root is under the others; the ends come back to the skin.
        auto height = straightDepth(place, isPressed) * hair.layer
                          * (0.45f + 0.55f * smoothStep(0.f, 0.022f, gone))
                          * (0.45f + 0.55f * smoothStep(0.f, 0.030f, above))
                      + hair.extra * smoothStep(0.f, 0.03f, gone);
        place = overScalp(surface, place, height);
        fine.add(place);

        auto out = normalize(place - Vec3 {0.f, std::min(place.y, 0.085f), -0.012f});
        auto along = straightFlow(place);
        along = normalize(along - out * dot(along, out));
        place += normalize(along + cross(out, along) * hair.sway) * step;
    }

    // As many steps as its length needs.
    auto last = fine.size() - 1;
    auto steps = std::clamp(last / 3, 2, 6);
    auto path = Vector<Vec3> {};
    auto outs = Vector<Vec3> {};

    for (int i = 0; i <= steps; ++i)
    {
        const auto& point = fine[i * last / steps];
        path.add(point);
        outs.add(normalize(point - Vec3 {0.f, std::min(point.y, 0.085f), -0.012f}));
    }

    auto middle = outs[steps / 2];
    return makeRibbon(
        path,
        hair.width,
        middle,
        0.f,
        hair.shade,
        hair.seed,
        {.spread = 0.18f, .rootTone = 0.8f, .isPointed = true, .outs = std::move(outs)});
}

// A thick, soft fringe: strands from the front of the parting down over the
// forehead, all swept to the head's right, in locks that lie over one another.
Primitive makeFringe(const HeadSurface& surface)
{
    constexpr auto count = 360;
    constexpr auto inLock = 10;
    constexpr auto steps = 7;
    auto dice = Dice {18};
    auto result = Primitive {};
    auto lockSweep = 0.f, lockEnd = 0.f, lockLayer = 0.f, lockFrom = 0.f;

    for (int i = 0; i < count; ++i)
    {
        if (i % inLock == 0)
        {
            auto share = (static_cast<float>(i) + dice.share() * inLock) / count;
            lockFrom = 27.f - 84.f * share;
            lockSweep = (62.f - 36.f * share) * (0.45f + 0.65f * dice.share());
            lockEnd = 0.007f * dice.swing();
            lockLayer = dice.share();
        }

        // Side by side at the root, together at the tip.
        auto beside = dice.swing();
        auto from = lockFrom + 5.f * beside;
        auto sweep = lockSweep + 3.2f * beside + 2.f * dice.swing();
        auto start = surface.domeHeight(47.f + 16.f * dice.share());
        auto to = from - sweep;
        auto lowest = (to > -62.f ? 0.0850f : 0.0740f) + 0.007f * dice.share();
        auto end = std::max(straightEnds(to) - 0.004f + lockEnd + 0.004f * dice.swing(), lowest);
        auto layer = 0.7f * lockLayer + 0.3f * dice.share();
        auto path = Vector<Vec3> {};
        auto outs = Vector<Vec3> {};

        for (int k = 0; k <= steps; ++k)
        {
            auto t = static_cast<float>(k) / steps;
            auto across = from - sweep * std::sin(0.5f * pi * t);
            auto spot = SkinSpot {across, start + (end - start) * std::pow(t, 0.9f)};
            auto out = surface.normal(spot);

            // It stands off the skin, and its ends come back to it.
            auto lift = (0.0085f + 0.0055f * layer) * (1.f - 0.65f * smoothStep(0.45f, 1.f, t));
            path.add(surface.point(spot) + out * lift);
            outs.add(out);
        }

        auto middle = outs[steps / 2];
        append(result,
               makeRibbon(path,
                          0.0032f + 0.0020f * dice.share(),
                          middle,
                          0.f,
                          0.75f + 0.45f * dice.share(),
                          dice.share(),
                          {.spread = 0.18f,
                           .rootTone = 0.8f,
                           .isPointed = true,
                           .outs = std::move(outs)}));
    }

    return result;
}

// Straight hair of medium length: many fine strands from a parting, as one sheet.
Primitive makeStraightSheet(const HeadSurface& surface, HairStyle style, bool isPressed)
{
    auto dice = Dice {15};
    auto result = Primitive {};

    for (const auto& root: scalpRoots(surface, style, 0.0076f, 0.001f, 11))
    {
        auto hair = StraightHair {};
        hair.layer = 0.68f + 0.45f * dice.share();
        hair.reach = 0.060f + 0.050f * dice.share();
        hair.sway = 0.11f * dice.swing();
        hair.past = 0.010f * dice.swing();
        hair.width = 0.0035f + 0.0020f * dice.share();
        hair.shade = 0.75f + 0.45f * dice.share();
        hair.seed = dice.share();
        append(result, makeStraightHair(surface, root, hair, isPressed));
    }

    append(result, makeFringe(surface));
    return result;
}

// How far the outside of tossed back hair is from the scalp: it stands up at once
// behind the forehead, and is thick at the back.
float tossedDepth(const Vec3& place, float azimuth)
{
    auto back = smoothStep(0.f, -0.06f, place.z);
    auto deep = 0.020f + 0.006f * back + (0.008f - 0.006f * back) * topShare(place);
    auto above = place.y - hairline(HairStyle::Shaggy, azimuth);
    auto grown = 0.35f + 0.65f * smoothStep(-0.002f, 0.018f, above);
    return deep * (grown + (1.f - grown) * back);
}

// Back from the forehead and out from the parting, down over the temples and the
// tops of the ears, and down behind them.
Vec3 tossedFlow(const Vec3& place)
{
    auto aside = std::clamp((place.x - partingX) / 0.05f, -1.f, 1.f);
    auto front = smoothStep(0.02f, 0.06f, place.z);

    // Over the forehead it goes up, or it would run down the face.
    auto middle = front * smoothStep(0.064f, 0.046f, std::abs(place.x));
    auto temple = front - middle;
    auto over = Vec3 {(0.55f + 0.5f * temple) * aside, 0.1f + 0.5f * middle, -1.f + 0.5f * temple};
    auto beside =
        Vec3 {0.5f * middle * aside,
              -0.35f + 0.9f * middle - 0.5f * temple - 0.9f * smoothStep(0.01f, -0.04f, place.z),
              -0.9f + 0.2f * temple};
    auto down = Vec3 {0.f, -1.f, -0.15f};
    auto flow = beside + (over - beside) * smoothStep(0.110f, 0.155f, place.y);
    return flow + (down - flow) * smoothStep(-0.02f, -0.075f, place.z);
}

// Hair of medium length, tossed back: wavy ribbons, clumped by a common sway.
Primitive makeTossedHair(const HeadSurface& surface, HairStyle style)
{
    constexpr auto step = 0.005f;
    constexpr auto nape = -0.030f;
    auto dice = Dice {13};
    auto result = Primitive {};

    for (const auto& root: scalpRoots(surface, style, 0.0059f, 0.001f, 13))
    {
        auto clump = Noise::fractal(
            {root.spot.azimuth / 360.f + 0.5f, root.spot.height / 0.3f + 0.1f}, {19, 9}, 2, 47);
        auto turn = std::abs(root.spot.azimuth);
        auto isSideburn = root.place.y < 0.080f && turn < 96.f;

        // Beside the forehead some short clumps fall forward, so that the edge is
        // no clean line. In the middle they would be strings over the face.
        auto isForelock =
            turn > 34.f && turn < 58.f && clump > 0.05f
            && root.spot.height < hairline(style, root.spot.azimuth) + 0.013f;
        auto fall = Vec3 {root.place.x > partingX ? 0.9f : -0.9f, -0.8f, 0.1f};
        auto reach = isSideburn   ? 0.012f
                     : isForelock ? 0.008f + 0.007f * dice.share()
                                  : 0.062f + 0.040f * dice.share();
        auto layer = 0.62f + 0.42f * dice.share() + 0.22f * clump;
        auto stray = dice.share() < 0.06f ? 0.009f * dice.share() : 0.f;
        auto sway = 0.45f * clump + 0.16f * dice.swing();
        auto phase = 2.f * clump + 0.5f * dice.swing();
        auto end = nape + 0.012f * dice.swing();
        auto fine = Vector<Vec3> {};
        auto place = root.place;

        for (auto gone = 0.f; gone < reach; gone += step)
        {
            if (place.y < end && fine.size() > 2)
                break;

            auto azimuth = std::atan2(place.x, place.z) / radians;
            auto risen = smoothStep(0.f, 0.02f, gone);
            auto flick = 0.006f * smoothStep(0.f, -0.03f, place.y);
            auto height = isSideburn ? 0.0035f * layer
                                     : tossedDepth(place, azimuth) * layer * (0.4f + 0.6f * risen)
                                           + stray * risen + flick;
            place = overScalp(surface, place, height);
            fine.add(place);

            auto out = normalize(place - Vec3 {0.f, std::min(place.y, 0.085f), -0.012f});
            auto along = isSideburn   ? Vec3 {0.f, -1.f, -0.1f}
                         : isForelock ? fall
                                      : tossedFlow(place);
            along = normalize(along - out * dot(along, out));
            auto wave = isSideburn ? 0.f : sway * std::cos(70.f * gone + phase);
            place += normalize(along + cross(out, along) * wave) * step;
        }

        auto last = fine.size() - 1;
        auto steps = std::clamp(last / 3, 2, 6);
        auto path = Vector<Vec3> {};
        auto outs = Vector<Vec3> {};

        for (int i = 0; i <= steps; ++i)
        {
            const auto& point = fine[i * last / steps];
            path.add(point);
            outs.add(normalize(point - Vec3 {0.f, std::min(point.y, 0.085f), -0.012f}));
        }

        auto middle = outs[steps / 2];
        // Full to the ends at the nape, where few hairs grow.
        auto isLow = root.place.y < 0.07f && !isSideburn;
        auto width = isSideburn ? 0.0030f : (isLow ? 0.0060f : 0.0044f) + 0.0028f * dice.share();

        // Fine at the edge of the forehead.
        if (turn < 64.f)
            width *= 0.4f
                     + 0.6f * smoothStep(0.002f, 0.014f,
                                         root.spot.height - hairline(style, root.spot.azimuth));

        auto tilt = 0.15f * dice.swing();
        auto shade = 0.75f + 0.45f * dice.share() + 0.25f * clump;
        auto seed = dice.share();
        append(result,
               makeRibbon(path,
                          width,
                          middle,
                          tilt,
                          shade,
                          seed,
                          {.spread = 0.22f,
                           .rootTone = 0.7f,
                           .isPointed = !isLow,
                           .outs = std::move(outs)}));
    }

    return result;
}

// Single hairs that left the sheet, some of them down to the glasses.
Primitive makeStrays(const HeadSurface& surface, HairStyle style, bool isPressed)
{
    auto dice = Dice {16};
    auto result = Primitive {};

    for (const auto& root: scalpRoots(surface, style, 0.0170f, 0.004f, 17))
    {
        auto hair = StraightHair {};
        hair.extra = 0.0010f + 0.0030f * dice.share();
        hair.reach = 0.060f + 0.060f * dice.share();
        hair.sway = 0.40f * dice.swing();
        hair.past = 0.014f * dice.share();
        hair.width = 0.0007f + 0.0005f * dice.share();
        hair.seed = dice.share();
        append(result, makeStraightHair(surface, root, hair, isPressed));
    }

    // Over the forehead: from the front of the hair down to the brows, clear of
    // the skin.
    for (auto from: {-0.030f, -0.021f, -0.016f, -0.006f})
    {
        auto drop = 0.036f + 0.016f * dice.share();
        auto drift = -0.010f - 0.008f * dice.share();
        auto width = 0.0008f + 0.0004f * dice.share();
        auto seed = dice.share();
        auto path = Vector<Vec3> {};
        constexpr auto steps = 8;

        for (int i = 0; i <= steps; ++i)
        {
            auto t = static_cast<float>(i) / steps;
            auto x = from + drift * std::sin(1.4f * t);
            auto y = 0.140f - drop * t;
            auto skin = surface.point({std::atan2(x, 0.085f) / radians, y});
            path.add({x, y, skin.z + 0.004f + 0.012f * std::sin(pi * (0.15f + 0.7f * t))});
        }

        append(result,
               makeRibbon(path,
                          width,
                          {0.f, 0.f, 1.f},
                          0.f,
                          0.8f,
                          seed,
                          {.spread = 0.18f, .rootTone = 0.8f, .isPointed = true}));
    }

    return result;
}

float browHeight(float ax, float low)
{
    static constexpr float xs[] = {0.0100f, 0.0190f, 0.0350f, 0.0530f};
    static constexpr float ys[] = {0.0808f, 0.0838f, 0.0884f, 0.0815f};
    static constexpr float straight[] = {0.0812f, 0.0826f, 0.0842f, 0.0800f};
    auto arched = alongAngles(xs, ys, ax);
    return arched + low * (alongAngles(xs, straight, ax) - arched);
}

Rooted faceHair(const HeadSurface& surface,
                const SkinSpot& spot,
                const Vec3& along,
                float reach,
                float width,
                float lift,
                float shade,
                bool isFlat = false)
{
    constexpr auto steps = 2;
    auto place = surface.point(spot);
    auto out = surface.normal(spot);
    auto lying = normalize(along - out * dot(along, out));
    auto heading = normalize(lying + out * lift);
    auto path = Vector<Vec3> {};
    place -= out * 0.0008f;
    path.add(place);

    for (int i = 0; i < steps; ++i)
    {
        place += heading * (reach / static_cast<float>(steps));
        path.add(place);
        heading = normalize(heading - out * (0.7f * lift));
    }

    // A quarter of the triangles, for beards of thousands of hairs.
    if (isFlat)
        return {makeRibbon(path, width, out, 0.f, shade, shade, {.spread = 0.4f, .rootTone = 0.7f}),
                spot};

    return {makeLock(path, width, width * 0.6f, out, shade, shade), spot};
}

// The outline of a long goatee: `angle` in degrees from its front towards +X, t
// from 0 inside the chin to 1 at its end. It hangs well forward of the neck, so
// that it stays in front of the chest when the head bends down.
Vec3 goateePoint(float angle, float t, float size = 1.f)
{
    static constexpr float along[] = {0.f, 0.25f, 0.55f, 0.85f, 1.f, 1.3f};
    static constexpr float heights[] = {-0.030f, -0.062f, -0.110f, -0.158f, -0.182f, -0.222f};
    static constexpr float depths[] = {0.074f, 0.094f, 0.126f, 0.154f, 0.165f, 0.180f};
    static constexpr float wide[] = {0.021f, 0.031f, 0.033f, 0.024f, 0.017f, 0.010f};
    static constexpr float deep[] = {0.019f, 0.030f, 0.032f, 0.022f, 0.015f, 0.008f};
    auto centre = Vec3 {0.f, alongAngles(along, heights, t), alongAngles(along, depths, t)};
    auto across = std::sin(angle * radians) * alongAngles(along, wide, t);
    auto forward = std::cos(angle * radians) * alongAngles(along, deep, t);
    return centre + Vec3 {across, 0.35f * forward, 0.94f * forward} * size;
}

Vec3 goateeNormal(float angle, float t)
{
    constexpr auto large = 1e3f;
    auto across = goateePoint(angle + 5.f, t) - goateePoint(angle - 5.f, t);
    auto down = goateePoint(angle, t + 0.04f) - goateePoint(angle, t - 0.04f);
    return normalize(cross(down * large, across * large));
}

// What keeps light from showing between its hairs.
Primitive makeGoateeInside()
{
    constexpr auto columns = 20;
    constexpr auto rows = 10;
    auto mesh = Primitive {};

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column <= columns; ++column)
        {
            auto angle = 180.f - 360.f * static_cast<float>(column) / columns;
            auto t = static_cast<float>(row) / rows;
            auto size = 0.86f * std::sqrt(1.f - t * t * t);
            auto vertex = Vertex {};
            vertex.position = goateePoint(angle, 0.95f * t, size);
            vertex.uv0 = {angle * radians * 0.03f, 0.15f * t};
            vertex.colour = {0.55f, 0.55f, 0.55f, 1.f};
            mesh.vertices.add(vertex);
        }

    addGridTriangles(mesh, columns, rows);
    mesh = withTangents(leanedOut(withSmoothNormals(std::move(mesh), 180.f)));
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

Vector<Rooted> makeGoatee(const HeadSurface& surface)
{
    auto dice = Dice {9};
    auto pieces = Vector<Rooted> {};

    // All of it hangs from the chin, so it moves as one.
    auto chin = surface.spotAt(0.f, -0.036f);
    chin.isUpper = false;
    pieces.add({makeGoateeInside(), chin});

    // Its hair, layer over layer, frayed at the end.
    for (int i = 0; i < 900; ++i)
    {
        auto angle = 180.f * dice.swing();
        auto from = 0.02f + 0.72f * dice.share();
        auto reach = 0.30f + 0.26f * dice.share();
        auto layer = 0.88f + 0.22f * dice.share();
        auto stray = 0.0080f * dice.swing();
        auto wave = 0.0016f * dice.swing();
        auto phase = 2.f * pi * dice.share();
        constexpr auto steps = 6;
        auto path = Vector<Vec3> {};

        for (int k = 0; k <= steps; ++k)
        {
            auto s = static_cast<float>(k) / steps;
            auto t = from + reach * s;
            auto out = goateeNormal(angle, t);
            path.add(goateePoint(angle, t, layer)
                     + out * (stray * s * s + wave * std::sin(phase + 7.f * s))
                     + Vec3 {wave * std::cos(phase + 6.f * s), 0.f, 0.f});
        }

        auto width = 0.0019f + 0.0014f * dice.share();
        auto normal = goateeNormal(angle, from + 0.5f * reach);
        auto tilt = 0.5f * dice.swing();
        auto shade = 0.75f + 0.45f * dice.share();
        auto seed = dice.share();
        pieces.add(
            {makeRibbon(
                 path, width, normal, tilt, shade, seed, {.spread = 0.4f, .rootTone = 0.70f}),
             chin});
    }

    // From under the lip and over the chin into it.
    for (int i = 0; i < 170; ++i)
    {
        auto level = dice.share();
        auto x = dice.swing() * (0.009f + 0.017f * smoothStep(0.f, 0.6f, level));
        auto spot = surface.spotAt(x, -0.0195f - 0.0255f * level);
        spot.isUpper = false;
        auto place = surface.point(spot);
        auto out = surface.normal(spot);
        auto end = goateePoint(x / 0.026f * 75.f, 0.30f + 0.25f * dice.share(), 1.04f);
        auto lift = 0.004f + 0.005f * dice.share();
        constexpr auto steps = 5;
        auto path = Vector<Vec3> {};

        for (int k = 0; k <= steps; ++k)
        {
            auto s = static_cast<float>(k) / steps;
            auto point = lerp(place - out * 0.001f, end, s) + out * (lift * std::sin(pi * s));

            // Over the chin, not through it.
            if (k > 0 && point.y > HeadSurface::jawLine)
                point.z = std::max(
                    point.z, surface.point(surface.spotAt(point.x, point.y)).z + 0.5f * lift);

            path.add(point);
        }

        auto width = 0.0021f + 0.0013f * dice.share();
        auto tilt = 0.4f * dice.swing();
        auto shade = 0.75f + 0.5f * dice.share();
        auto seed = dice.share();
        pieces.add(
            {makeRibbon(path, width, out, tilt, shade, seed, {.spread = 0.4f, .rootTone = 0.75f}),
             spot});
    }

    return pieces;
}
} // namespace

Primitive makeLock(const Vector<Vec3>& path,
                   float width,
                   float thickness,
                   const Vec3& out,
                   float shade,
                   float seed)
{
    auto mesh = Primitive {};
    auto last = path.size() - 1;
    auto along = 0.f;
    auto before = Vec3 {};

    for (int i = 0; i <= last; ++i)
    {
        auto heading = normalize(path[std::min(i + 1, last)] - path[std::max(i - 1, 0)]);
        auto side = cross(heading, out);

        // Where the lock points straight out it has no width of its own: it
        // keeps the last one, square to the new heading.
        if (length(side) < 0.25f || dot(side, before) < 0.f)
            side = i > 0 ? before - heading * dot(before, heading)
                         : cross(heading, Vec3 {out.y, out.z, out.x});

        side = normalize(side);
        before = side;

        auto up = cross(side, heading);
        auto t = static_cast<float>(i) / static_cast<float>(last);
        auto taper = (0.55f + 0.45f * std::sin(pi * std::min(0.5f, 0.15f + t)))
                     * std::sqrt(std::max(0.f, 1.f - t * t * t));

        if (i > 0)
            along += length(path[i] - path[i - 1]);

        // Lighter towards the tip, where light reaches.
        auto tone = shade * (0.55f + 0.45f * smoothStep(0.f, 0.6f, t));
        const Vec3 corners[] = {side * -0.5f * width,
                                up * 0.6f * thickness,
                                side * 0.5f * width,
                                up * -0.6f * thickness};

        for (int corner = 0; corner <= 4; ++corner)
        {
            auto offset = corners[corner % 4];
            auto vertex = Vertex {};
            vertex.position = path[i] + offset * taper;
            vertex.normal = normalize(offset);
            vertex.uv0 = {seed + 0.55f * width * static_cast<float>(corner), seed * 3.f + along};
            vertex.colour = {tone, tone, tone, 1.f};
            mesh.vertices.add(vertex);
        }
    }

    for (int i = 0; i < last; ++i)
        for (int corner = 0; corner < 4; ++corner)
        {
            auto a = static_cast<Index>(i * 5 + corner);
            auto b = a + 1;
            auto c = b + 5;
            auto d = a + 5;

            for (auto index: {a, b, c})
                if (i + 1 < last)
                    mesh.indices.add(index);

            // At the tip c and d are one point.
            auto second = i + 1 < last ? c : b;

            for (auto index: {a, second, d})
                mesh.indices.add(index);
        }

    mesh = withTangents(leanedOut(std::move(mesh)));
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

float scalpCover(HairStyle style, const SkinSpot& spot)
{
    auto above = spot.height - hairline(style, spot.azimuth);

    switch (style)
    {
        case HairStyle::Bald:
        {
            // At the back and sides only, thinning out towards the crown.
            auto turn = std::abs(spot.azimuth);
            auto top = 0.140f + 0.032f * smoothStep(80.f, 160.f, turn);
            return smoothStep(60.f, 100.f, turn) * smoothStep(-0.012f, 0.026f, above)
                   * smoothStep(top, top - 0.052f, spot.height);
        }
        case HairStyle::Shaved:
            return 0.8f * smoothStep(-0.003f, 0.012f, above);
        case HairStyle::Buzz:
            return 0.92f * smoothStep(-0.0012f, 0.0016f, above);
        default:
            return 0.95f * smoothStep(-0.003f, 0.008f, above);
    }
}

float browCover(float distanceFromMiddle, float height, float weight, float low)
{
    if (weight <= 0.f)
        return 0.f;

    auto t = (distanceFromMiddle - 0.0105f) / 0.0400f;
    auto band = 0.0036f * std::sqrt(weight) * (1.f - 0.62f * smoothStep(0.45f, 1.f, t));
    auto away = std::abs(height - browHeight(distanceFromMiddle, low)) / band;
    return smoothStep(1.35f, 0.45f, away) * smoothStep(-0.04f, 0.12f, t)
           * smoothStep(1.06f, 0.9f, t);
}

float beardCover(FacialHair style, const HeadSurface& surface, float x, float height)
{
    if (style == FacialHair::None)
        return 0.f;

    auto ax = std::abs(x);
    auto d = height - HeadSurface::mouthLine;

    // Cheeks below a line from the ear to the moustache, chin and moustache.
    auto line = 0.010f + 0.030f * smoothStep(0.040f, 0.072f, ax);
    auto cheeks = smoothStep(line + 0.006f, line - 0.006f, height);
    cheeks *= smoothStep(0.024f, 0.036f, ax + 0.35f * std::max(0.f, -0.012f - height));
    auto chin = smoothStep(-0.017f, -0.024f, height);
    auto moustache = smoothStep(0.0205f, 0.0165f, height + 0.18f * ax) * smoothStep(0.f, 0.006f, d)
                     * smoothStep(0.036f, 0.028f, ax);
    auto corners = smoothStep(0.0240f, 0.0350f, ax) * smoothStep(0.056f, 0.036f, ax)
                   * smoothStep(0.018f, 0.004f, height);
    auto patch = bell(x, 0.0055f) * smoothStep(-0.013f, -0.017f, height);
    auto all = std::max({cheeks, chin, moustache, corners, patch});
    (void) surface;

    switch (style)
    {
        case FacialHair::Stubble:
            return 0.45f * all;
        case FacialHair::HeavyStubble:
            return 0.9f * all;
        case FacialHair::ShortBeard:
            return all;
        case FacialHair::FullBeard:
            return 1.2f * all;
        case FacialHair::LongGoatee:
            return std::max(0.20f * all,
                            0.8f * smoothStep(0.024f, 0.016f, ax)
                                * std::max(chin, smoothStep(-0.016f, -0.021f, height)));
        case FacialHair::None:
            break;
    }

    return 0.f;
}

void addHair(StageBuilder& builder,
             const HeadSurface& surface,
             const HeadOptions& options,
             NodeHandle root)
{
    auto style = options.hair;

    if (style == HairStyle::Bald || style == HairStyle::Shaved)
        return;

    auto curly = style == HairStyle::BigCurls;
    auto look =
        Materials::hair(builder, {.colour = options.hairColour, .curl = curly ? 1.f : 0.f});
    look.doubleSided = true;

    // Clean and dry, not wet.
    if (style == HairStyle::ShortThick || style == HairStyle::Shaggy)
        look.specular = EACPModels::SpecularLayer {.factor = 0.55f};

    if (style == HairStyle::SideFringe)
    {
        // Fine, dry strands: a broad, weak sheen and no glints.
        look.metallicRoughnessTexture = {};
        look.metallicFactor = 0.f;
        look.roughnessFactor = 0.72f;
        look.specular = EACPModels::SpecularLayer {.factor = 0.28f};
        look.normalScale = 0.5f;
    }

    if (curly)
    {
        // Fine curls scatter light every way: no highlight, only a faint glow
        // at the outline.
        look.metallicRoughnessTexture = {};
        look.metallicFactor = 0.f;
        look.roughnessFactor = 0.95f;
        look.specular = EACPModels::SpecularLayer {.factor = 0.3f};
        look.anisotropy.reset();
        look.normalScale = 0.6f;
        look.sheen = EACPModels::SheenLayer {.colourFactor = options.hairColour * 0.8f,
                                             .roughnessFactor = 0.6f};
    }

    auto material = builder.material(std::move(look));
    auto cap = [&](float thickness,
                   float roughness,
                   float shade,
                   float strandScale = 1.f,
                   float moreOnTop = 0.f)
    {
        builder.add("HairCap",
                    makeCap(surface, style, thickness, roughness, shade, strandScale, moreOnTop),
                    material,
                    {},
                    root);
    };
    auto locks = [&](const Vector<Root>& roots, const Flow& flow, int seed)
    { builder.add("HairLocks", growLocks(surface, roots, flow, seed), material, {}, root); };

    if (style == HairStyle::Buzz)
    {
        // The strands' pattern squashed to stubs.
        cap(0.0018f, 0.0006f, 1.1f, 14.f);
        locks(scalpRoots(surface, style, 0.0062f, 0.0005f, 3),
              {.direction = combedForward,
               .length = 0.0062f,
               .lift = 0.7f,
               .weight = 0.f,
               .clearance = 0.002f,
               .mess = 0.25f,
               .width = 0.0026f,
               .thickness = 0.0013f,
               .steps = 2},
              4);
        return;
    }

    if (style == HairStyle::ShortThick)
    {
        cap(0.55f * neatSides, 0.0008f, 0.8f, 1.f, 0.6f * neatTop);
        builder.add("HairLocks", makeNeatHair(surface, style), material, {}, root);
        return;
    }

    if (style == HairStyle::ShortSide)
    {
        cap(0.005f, 0.0015f, 0.6f);
        auto all = scalpRoots(surface, style, 0.0108f, 0.001f, 5);
        auto top = Vector<Root> {};
        auto sides = Vector<Root> {};

        for (const auto& each: all)
            (each.place.y > 0.128f ? top : sides).add(each);

        locks(sides,
              {.direction = combedForward,
               .length = 0.021f,
               .lift = 0.22f,
               .weight = 0.15f,
               .clearance = 0.005f,
               .mess = 0.12f,
               .width = 0.0062f,
               .thickness = 0.0020f,
               .steps = 3},
              6);
        locks(top,
              {.direction = brushedAside,
               .length = 0.050f,
               .lift = 0.70f,
               .weight = 0.20f,
               .clearance = 0.010f,
               .mess = 0.17f,
               .width = 0.0078f,
               .thickness = 0.0028f,
               .steps = 5},
              7);
        return;
    }

    if (curly)
    {
        builder.add("HairMop", makeMop(surface), material, {}, root);
        auto dice = Dice {8};
        auto ringlets = Primitive {};

        for (const auto& each: mopRoots(surface, 0.0090f, 9))
            append(ringlets, makeRinglet(each, dice));

        builder.add("Ringlets", std::move(ringlets), material, {}, root);
        return;
    }

    if (style == HairStyle::SideFringe)
    {
        auto isPressed = options.headphones != HeadphoneStyle::None
                         && options.headphoneWear != HeadphoneWear::RoundNeck;
        cap(0.0040f, 0.0008f, 0.55f, 1.f, 0.0035f);
        builder.add("HairLocks", makeStraightSheet(surface, style, isPressed), material, {}, root);
        builder.add("HairStrays", makeStrays(surface, style, isPressed), material, {}, root);
        return;
    }

    cap(0.0065f, 0.0015f, 0.55f, 1.f, 0.008f);
    builder.add("HairLocks", makeTossedHair(surface, style), material, {}, root);
}

void addFacialHair(StageBuilder& builder,
                   const HeadSurface& surface,
                   const HeadOptions& options,
                   HeadParts& parts)
{
    auto style = options.facialHair;

    if (style == FacialHair::None || style == FacialHair::Stubble
        || style == FacialHair::HeavyStubble)
        return;

    auto look = Materials::hair(builder, {.colour = options.beardColour});
    look.doubleSided = true;

    // Dull and frizzy.
    if (style == FacialHair::LongGoatee)
    {
        look.specular = EACPModels::SpecularLayer {.factor = 0.35f};
        look.normalScale = 0.6f;
    }
    auto material = builder.material(std::move(look));
    auto pieces = Vector<Rooted> {};

    if (style == FacialHair::LongGoatee)
        pieces = makeGoatee(surface);
    else
    {
        auto isFull = style == FacialHair::FullBeard;
        auto dice = Dice {15};
        auto spacing = isFull ? 0.0022f : 0.0034f;
        auto rows = static_cast<int>(0.10f / spacing);
        auto columns = isFull ? 104 : 51;

        for (int row = 0; row < rows; ++row)
            for (int i = 0; i < columns; ++i)
            {
                auto azimuth = 176.f
                               * ((static_cast<float>(i) + dice.share())
                                      / static_cast<float>(columns)
                                  - 0.5f);
                auto level = (static_cast<float>(row) + dice.share()) * spacing;
                auto spot = SkinSpot {azimuth, 0.045f - level};

                if (spot.height < HeadSurface::jawLine)
                    spot = {azimuth, HeadSurface::jawLine, (level - 0.09f) * 28.f};

                spot.isUpper = spot.height > HeadSurface::mouthLine;
                auto place = surface.point(spot);
                auto lip = surface.lipHeight(place.x, spot.isUpper);
                auto d = spot.height - HeadSurface::mouthLine;

                if (std::abs(d) < std::abs(lip) + 0.0008f && spot.under <= 0.f)
                    continue;

                if (beardCover(style, surface, place.x, spot.height) < 0.25f + 0.5f * dice.share())
                    continue;

                auto moustache = d > 0.f && std::abs(place.x) < 0.033f;
                auto side = place.x < 0.f ? -1.f : 1.f;
                auto along = moustache ? Vec3 {side * 0.9f, -0.55f, 0.f}
                                       : Vec3 {side * 0.05f, -1.f, 0.15f};

                // A full beard is short on the cheeks and dense along the jaw.
                auto low = smoothStep(0.012f, -0.030f, spot.height);
                auto reach = isFull ? (moustache ? 0.0060f : 0.0050f + 0.0065f * low) : 0.0040f;
                reach *= 0.75f + 0.5f * dice.share();
                along += Vec3 {0.35f * dice.swing(), 0.f, 0.2f * dice.swing()};
                pieces.add(faceHair(surface,
                                    spot,
                                    along,
                                    reach,
                                    isFull ? 0.0018f : 0.0017f,
                                    moustache || !isFull ? 0.35f : 0.35f + 0.2f * low,
                                    0.6f + 0.8f * dice.share(),
                                    isFull));
            }
    }

    parts.lowerFace.add(addOnFace(builder,
                                  "Beard",
                                  joinedOnFace(surface, pieces, FaceRegion::Lower),
                                  material,
                                  parts.root));
}

void addBrowsAndLashes(StageBuilder& builder,
                       const HeadSurface& surface,
                       const HeadOptions& options,
                       HeadParts& parts)
{
    auto look = Materials::hair(builder, {.colour = options.browColour});
    look.doubleSided = true;
    auto material = builder.material(std::move(look));

    for (auto side: {0, 1})
    {
        auto sign = side == 0 ? 1.f : -1.f;
        auto dice = Dice {21};
        auto pieces = Vector<Rooted> {};
        auto low = options.shape.lowBrows;
        auto count = options.browWeight > 0.f ? 130 + static_cast<int>(60.f * low) : 0;

        for (int i = 0; i < count; ++i)
        {
            auto t = (static_cast<float>(i) + dice.share()) / static_cast<float>(count);
            auto ax = 0.0105f + 0.0400f * t;
            auto band = 0.0033f * std::sqrt(options.browWeight)
                        * (1.f - 0.62f * smoothStep(0.45f, 1.f, t)) * smoothStep(-0.18f, 0.10f, t);
            auto spot = surface.spotAt(sign * ax, browHeight(ax, low) + band * dice.swing());
            auto rise = (0.60f - 1.0f * smoothStep(0.f, 0.75f, t)) * (1.f - 0.4f * low);
            auto along = Vec3 {sign, rise + 0.16f * dice.swing(), 0.f};
            auto reach = (0.0085f + 0.003f * dice.share()) * (1.f - 0.1f * low);
            auto width = 0.0013f * (0.7f + 0.3f * options.browWeight) * (1.f - 0.3f * low);
            auto shade = 0.8f + 0.5f * dice.share();
            pieces.add(faceHair(surface, spot, along, reach, width, 0.12f, shade));
        }

        // Lashes stand on the lid's edge and curl up.
        for (int i = 0; i < 22; ++i)
        {
            auto t = (static_cast<float>(i) + 0.5f) / 22.f;
            auto outwards = 0.0128f * (2.f * t - 1.f) * options.shape.eyes;
            auto centre = surface.eyeCentre(0).x;
            auto spot = surface.spotAt(sign * (centre + outwards), HeadSurface::eyeLine);
            spot.isUpper = true;
            auto place = surface.point(spot);
            auto out = normalize(place - surface.eyeCentre(side));
            auto reach = options.lashes * (0.0034f + 0.0016f * t);
            auto fan = Vec3 {sign * (outwards * 40.f), 0.f, 0.f};
            auto path = Vector<Vec3> {};
            path.add(place - out * 0.0004f);
            path.add(place + (out * 0.8f + fan * 0.6f + Vec3 {0.f, -0.1f, 0.f}) * (0.5f * reach));
            path.add(place + (out * 0.8f + fan + Vec3 {0.f, 0.35f, 0.f}) * reach);
            pieces.add({makeLock(path, 0.0007f, 0.0005f, {0.f, 1.f, 0.f}, 0.5f, t), spot});
        }

        parts.upperFace[side].add(addOnFace(builder,
                                            side == 0 ? "BrowLeft" : "BrowRight",
                                            joinedOnFace(surface, pieces, FaceRegion::Upper),
                                            material,
                                            parts.root));
    }
}

namespace
{
struct LensFrame
{
    Vector<Vec2> outline;
    Vec3 centre;
    float wrap = 5.f;
    float tilt = -5.f;

    Vec3 place(const Vec2& p, float forward = 0.f) const
    {
        return centre + turnY(wrap) * (turnX(-tilt) * Vec3 {p.x, p.y, forward});
    }
};

Primitive rimOf(const LensFrame& lens, const Vector<Vec2>& section)
{
    auto path = Vector<Vec3> {};

    for (const auto& p: lens.outline)
        path.add(lens.place(p));

    return sweepSection(path, section, {.smooth = false, .closed = true, .up = {0.f, 0.f, 1.f}});
}

void addWraparound(StageBuilder& builder, NodeHandle root)
{
    constexpr auto columns = 56;
    constexpr auto rows = 10;
    auto mesh = Primitive {};
    auto pointAt = [](float t, float up)
    {
        auto turn = 70.f * t * radians;
        auto notch = 0.012f * bell(t, 0.13f) * smoothStep(0.f, -1.f, up);
        auto taper = 1.f - 0.45f * smoothStep(0.45f, 1.f, std::abs(t));
        auto height = 0.0685f + up * 0.0165f * taper + notch;
        auto bulge = 0.0035f * (1.f - up * up);
        return Vec3 {(0.0815f + bulge) * std::sin(turn),
                     height,
                     (0.1000f + bulge) * std::cos(turn) - 0.002f};
    };

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column <= columns; ++column)
        {
            auto vertex = Vertex {};
            vertex.position = pointAt(2.f * static_cast<float>(column) / columns - 1.f,
                                      2.f * static_cast<float>(row) / rows - 1.f);
            vertex.uv0 = {vertex.position.x, vertex.position.y};
            mesh.vertices.add(vertex);
        }

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto a = static_cast<Index>(row * (columns + 1) + column);
            auto up = static_cast<Index>(columns + 1);

            for (auto index: {a, a + 1, a + up + 1, a, a + up + 1, a + up})
                mesh.indices.add(index);
        }

    auto dark = builder.material(Materials::glossyPlastic(builder, {0.006f, 0.006f, 0.008f}));
    auto lens = withTangents(withSmoothNormals(std::move(mesh), 180.f));
    builder.add("SunglassLens", twoSided(lens), dark, {}, root);
    auto frame = builder.material(Materials::mattePlastic(builder, {0.012f, 0.012f, 0.013f}));

    for (auto up: {-1.f, 1.f})
    {
        auto path = Vector<Vec3> {};

        for (int i = 0; i <= 28; ++i)
            path.add(pointAt(static_cast<float>(i) / 14.f - 1.f, up));

        builder.add("SunglassRim",
                    sweep(path, up > 0.f ? 0.0021f : 0.0012f, {.samplesPerSpan = 2, .around = 8}),
                    frame,
                    {},
                    root);
    }

    for (auto side: {-1.f, 1.f})
    {
        auto path = Vector<Vec3> {{side * 0.0766f, 0.0690f, 0.0320f},
                                  {side * 0.0820f, 0.0725f, 0.0120f},
                                  {side * 0.0835f, 0.0745f, -0.0080f},
                                  {side * 0.0815f, 0.0600f, -0.0280f},
                                  {side * 0.0790f, 0.0420f, -0.0330f}};
        builder.add("SunglassTemple",
                    strap(path, 0.0085f, 0.0026f, {.up = {side, 0.f, 0.f}}),
                    frame,
                    {},
                    root);
    }
}
} // namespace

NodeHandle addGlasses(StageBuilder& builder, GlassesStyle style, NodeHandle root)
{
    if (style == GlassesStyle::None)
        return {};

    auto group = builder.group("Glasses", {}, root);

    if (style == GlassesStyle::Wraparound)
    {
        addWraparound(builder, group);
        return group;
    }

    auto isThick = style == GlassesStyle::BlackFrame;
    auto isRound = style == GlassesStyle::ThinRound;
    auto frame = isThick
                     ? builder.material(Materials::glossyPlastic(builder, {0.008f, 0.008f, 0.009f}))
                     : builder.material("GlassesWire", {0.045f, 0.045f, 0.05f}, 0.28f, 0.9f);

    // All but black, so that only its reflections show over the eyes.
    auto pane = dielectric("Lens", {0.02f, 0.02f, 0.02f}, 0.03f);
    pane.baseColourFactor.w = 0.03f;
    pane.alphaMode = EACPModels::AlphaMode::Blend;
    auto glass = builder.material(std::move(pane));
    auto pads = builder.material("NosePads", {0.55f, 0.5f, 0.45f}, 0.25f);

    auto size = isThick ? Vec2 {0.050f, 0.034f}
                        : isRound ? Vec2 {0.044f, 0.041f} : Vec2 {0.0500f, 0.0290f};
    auto corner = isRound ? 0.0195f : isThick ? 0.009f : 0.0085f;
    auto section = isThick ? rectangleOutline({0.0034f, 0.0040f}, 0.0012f, 2)
                           : rectangleOutline({0.0013f, 0.0019f}, 0.0005f, 2);
    auto wire = isThick ? 0.0019f : 0.0009f;

    for (auto side: {-1.f, 1.f})
    {
        auto lens = LensFrame {};
        lens.outline = rectangleOutline(size, corner, 8);
        lens.centre = {side * 0.0338f, 0.0640f, 0.0985f};
        lens.wrap = side * 6.f;
        builder.add("Rim", rimOf(lens, section), frame, {}, group);

        auto disc = flatShape(lens.outline);

        for (auto& vertex: disc.vertices)
            vertex.position = lens.place({vertex.position.x, vertex.position.y});

        disc = withTangents(withSmoothNormals(std::move(disc), 180.f));
        builder.add("Lens", twoSided(disc), glass, {}, group);

        // From the rim's outer edge, back over the ear and down behind it.
        auto hinge = lens.place({side * 0.5f * size.x, 0.0055f});
        auto path = Vector<Vec3> {hinge,
                                  hinge + Vec3 {side * 0.0060f, 0.0005f, -0.0025f},
                                  hinge + Vec3 {side * 0.0098f, 0.0008f, -0.0120f},
                                  {side * 0.0795f, 0.0730f, 0.0300f},
                                  {side * 0.0820f, 0.0745f, -0.0060f},
                                  {side * 0.0812f, 0.0600f, -0.0270f},
                                  {side * 0.0785f, 0.0400f, -0.0330f}};
        builder.add("Temple",
                    strap(path,
                          isThick ? 0.0052f : 0.0028f,
                          isThick ? 0.0026f : 0.0013f,
                          {.samplesPerSpan = 4, .capSegments = 2, .up = {side, 0.f, 0.f}}),
                    frame,
                    {},
                    group);

        auto inner = lens.place({-side * 0.5f * size.x, 0.0020f});
        auto pad = Vec3 {side * 0.0098f, 0.0560f, 0.0935f};
        builder.add("PadArm",
                    sweep({inner, lerp(inner, pad, 0.5f) + Vec3 {0.f, 0.f, -0.003f}, pad},
                          0.0005f,
                          {.around = 8}),
                    frame,
                    {},
                    group);
        builder.add("NosePad",
                    blob({0.0022f, 0.0095f, 0.0055f}, {.detail = 5}),
                    pads,
                    at(pad, turnY(side * 35.f)),
                    group);
    }

    auto end = 0.0338f - 0.5f * size.x;
    builder.add("Bridge",
                sweep({{-end - 0.0006f, 0.0665f, 0.0988f},
                       {-0.0045f, 0.0700f, 0.1010f},
                       {0.0045f, 0.0700f, 0.1010f},
                       {end + 0.0006f, 0.0665f, 0.0988f}},
                      wire,
                      {.around = 10}),
                frame,
                {},
                group);
    return group;
}

void addHeadphones(StageBuilder& builder, const HeadOptions& options, HeadParts& parts)
{
    if (options.headphones == HeadphoneStyle::None)
        return;

    auto wear = options.headphoneWear;
    auto placement = TRS {};

    // Round the neck the band lies behind it, on the collar, and the cups on the
    // collar bones beside the throat.
    if (wear == HeadphoneWear::RoundNeck)
        placement = at({0.f, -0.078f, 0.128f}, turnX(-74.f));

    auto group = builder.group("Headphones", placement, parts.root);
    parts.headphones = group;

    auto shell = builder.material(Materials::mattePlastic(builder, {0.014f, 0.014f, 0.015f}));
    auto gloss = builder.material(Materials::glossyPlastic(builder, {0.010f, 0.010f, 0.011f}));
    auto pad = builder.material(Materials::softTouch(builder, {0.013f, 0.013f, 0.014f}));
    auto face = builder.material("CupFace", {0.0045f, 0.0045f, 0.005f}, 0.42f, 0.f);
    auto isSilver = options.headphones == HeadphoneStyle::SilverRing;
    auto silver = Materials::brushedAluminium(builder);
    silver.name = "CupSilver";
    silver.baseColourFactor = {0.62f, 0.62f, 0.64f, 1.f};
    auto ring = isSilver ? builder.material(silver) : gloss;
    auto wire = builder.material("BandWire", {0.02f, 0.02f, 0.022f}, 0.3f, 0.6f);

    // About +Y, away from the head.
    auto cushionMesh = builder.mesh("EarCushion", lathe({{0.0215f, 0.0010f, Corner::Smooth},
                              {0.0235f, -0.0050f, Corner::Smooth},
                              {0.0310f, -0.0085f, Corner::Smooth},
                              {0.0400f, -0.0060f, Corner::Smooth},
                              {0.0435f, 0.0010f, Corner::Smooth},
                              {0.0420f, 0.0090f, Corner::Smooth},
                              {0.0390f, 0.0110f, Corner::Smooth},
                              {0.f, 0.0110f}},
                             {.segments = 48}), pad);
    auto bodyMesh = builder.mesh("CupBody", lathe({{0.f, 0.0090f},
                           {0.0400f, 0.0090f},
                           {0.0425f, 0.0120f},
                           {0.0430f, 0.0180f},
                           {0.0405f, 0.0215f},
                           {0.f, 0.0215f}},
                          {.segments = 40}), shell);

    // A thin ring round a black face, seen from the side as a narrow band.
    auto ringMesh = builder.mesh("CupRing", lathe({{0.0374f, 0.0195f},
                           {0.0424f, 0.0195f},
                           {0.0406f, 0.0268f},
                           {0.0396f, 0.0276f},
                           {0.0382f, 0.0274f},
                           {0.0374f, 0.0262f}},
                          {.segments = 56, .closed = true}), ring);
    auto domeMesh = builder.mesh("CupDome", lathe({{0.f, 0.0230f},
                           {0.0378f, 0.0230f},
                           {0.0378f, 0.0258f},
                           {0.0300f, 0.0278f, Corner::Smooth},
                           {0.0160f, 0.0293f, Corner::Smooth},
                           {0.f, 0.0297f}},
                          {.segments = 48}), face);

    // The badge in its middle: a rim, and three bars instead of a name.
    auto badgeMesh = builder.mesh("CupBadge", lathe({{0.f, 0.0280f},
                           {0.0128f, 0.0280f},
                           {0.0128f, 0.0312f},
                           {0.f, 0.0312f}},
                          {.segments = 32}), gloss);
    auto badgeMarks = transformed(torus(0.0122f, 0.0007f, {.segments = 32, .around = 6}),
                                  at({0.f, 0.0312f, 0.f}));

    for (auto bar: {-1.f, 0.f, 1.f})
        append(badgeMarks,
               transformed(chamferedBox({bar == 0.f ? 0.0110f : 0.0066f, 0.0006f, 0.0016f}, 0.0002f),
                           at({0.f, 0.0313f, 0.0036f * bar})));

    auto badgeMarkMesh = builder.mesh("CupBadgeMarks", std::move(badgeMarks), ring);

    for (auto side: {0, 1})
    {
        auto sign = side == 0 ? 1.f : -1.f;
        auto place = Vec3 {sign * 0.0860f, 0.0460f, -0.0040f};
        auto turn = turnZ(-90.f * sign) * turnY(0.f);

        if (wear == HeadphoneWear::OneEarOff && side == 1)
        {
            place += Vec3 {-0.003f, 0.012f, -0.052f};
            turn = turnY(24.f) * turn;
        }

        auto cup = builder.group(side == 0 ? "CupLeft" : "CupRight", at(place, turn), group);
        parts.cups[side] = cup;
        builder.add("Cushion", cushionMesh, {}, cup);
        builder.add("Body", bodyMesh, {}, cup);
        builder.add("Ring", ringMesh, {}, cup);
        builder.add("Dome", domeMesh, {}, cup);
        builder.add("Badge", badgeMesh, {}, cup);
        builder.add("BadgeMarks", badgeMarkMesh, {}, cup);

        // Two rods carry the cup from its badge, over the rim, to the yoke.
        auto up = -sign;
        auto rods = Primitive {};

        for (auto z: {-0.0052f, 0.0052f})
            append(rods,
                   sweep({{up * 0.0105f, 0.0300f, z},
                          {up * 0.0260f, 0.0306f, z},
                          {up * 0.0400f, 0.0292f, z},
                          {up * 0.0500f, 0.0225f, z}},
                         0.0016f,
                         {.samplesPerSpan = 3, .around = 8}));

        builder.add("Rods", std::move(rods), gloss, {}, cup);

        // The yoke that the band's wires end in.
        auto yoke = place + Vec3 {sign * 0.0185f, 0.0400f, 0.f};
        builder.add("Yoke",
                    roundedBox({0.0095f, 0.0300f, 0.0300f}, 0.0035f, 3),
                    shell,
                    at(yoke, turnZ(sign * 6.f)),
                    group);
        builder.add("StrapEnd",
                    roundedBox({0.0065f, 0.0200f, 0.0200f}, 0.0025f, 2),
                    shell,
                    at({sign * 0.0905f, 0.1300f, -0.004f}, turnZ(sign * 22.f)),
                    group);
    }

    // A round arch over the crown, clear of thick hair.
    auto arch = [](float width, float foot, float top, float z)
    {
        auto path = Vector<Vec3> {};

        for (int i = 0; i <= 18; ++i)
        {
            auto t = pi * static_cast<float>(i) / 18.f;
            auto up = std::pow(std::max(std::sin(t), 0.f), 0.82f);
            path.add({width * std::cos(t), foot + (top - foot) * up, z});
        }

        return path;
    };

    for (auto z: {-0.0135f, 0.0055f})
        builder.add("BandWire",
                    sweep(arch(0.1040f, 0.0950f, 0.2130f, z), 0.0019f, {.samplesPerSpan = 2, .around = 8}),
                    wire,
                    {},
                    group);

    builder.add("Strap",
                strap(arch(0.0905f, 0.1300f, 0.1990f, -0.004f),
                      0.0300f,
                      0.0024f,
                      {.samplesPerSpan = 2, .up = {1.f, 0.f, 0.f}}),
                pad,
                {},
                group);

    if (options.headphoneCable == HeadphoneCable::None)
        return;

    auto isBare = options.headphoneCable == HeadphoneCable::RightCupBareWires;
    auto sign = isBare ? -1.f : 1.f;
    auto start = Vec3 {sign * 0.1010f, 0.0040f, 0.0020f};
    parts.cableAnchor = builder.group("CableAnchor", at(start), group);
    auto rubber = builder.material(Materials::rubber(builder, {0.012f, 0.012f, 0.013f}));
    builder.add("CableRelief",
                sweep({start, start + Vec3 {0.f, -0.016f, 0.001f}}, 0.0030f, {.scales = {1.f, 0.7f}}),
                rubber,
                {},
                group);

    if (!isBare)
    {
        builder.add("Cable",
                    sweep({start,
                           start + Vec3 {0.002f, -0.060f, 0.004f},
                           start + Vec3 {-0.006f, -0.130f, 0.016f},
                           start + Vec3 {-0.020f, -0.200f, 0.045f}},
                          0.0019f,
                          {.around = 10}),
                    rubber,
                    {},
                    group);
        return;
    }

    const Vec3 colours[] = {{0.72f, 0.70f, 0.64f}, {0.72f, 0.48f, 0.05f}, {0.70f, 0.20f, 0.03f}};

    for (int i = 0; i < 3; ++i)
    {
        auto spread = static_cast<float>(i) - 1.f;
        auto coat = builder.material("BareWire" + std::to_string(i), colours[i], 0.45f);
        builder.add("BareWire",
                    sweep({start + Vec3 {0.f, -0.012f, 0.f},
                           start + Vec3 {-0.004f + 0.002f * spread, -0.045f, 0.003f * spread},
                           start + Vec3 {0.002f - 0.007f * spread, -0.085f, 0.008f + 0.006f * spread},
                           start + Vec3 {-0.001f + 0.004f * spread, -0.122f, 0.010f - 0.004f * spread},
                           start + Vec3 {0.004f, -0.158f, 0.014f}},
                          0.0009f,
                          {.around = 8}),
                    coat,
                    {},
                    group);
    }

    builder.add("Cable",
                sweep({start + Vec3 {0.004f, -0.152f, 0.0135f},
                       start + Vec3 {0.006f, -0.185f, 0.022f},
                       start + Vec3 {0.016f, -0.235f, 0.045f}},
                      0.0022f,
                      {.around = 10}),
                rubber,
                {},
                group);
}

NodeHandle addCableRoundHead(StageBuilder& builder, const HeadSurface& surface, NodeHandle root)
{
    auto group = builder.group("CableRoundHead", {}, root);
    auto rubber = builder.material(Materials::rubber(builder, {0.028f, 0.017f, 0.012f}));
    auto dice = Dice {31};
    auto path = Vector<Vec3> {};
    constexpr auto loops = 6;
    constexpr auto steps = 20;

    for (int i = 0; i <= loops * steps; ++i)
    {
        auto turns = static_cast<float>(i) / steps;
        auto angle = turns * 2.f * pi;
        auto loop = std::floor(turns);
        auto climb = 0.0062f * turns + 0.0035f * std::sin(angle + 1.7f * loop)
                     + 0.0012f * std::sin(3.f * angle + loop);
        auto spot = SkinSpot {std::remainder(turns * 360.f, 360.f), 0.105f + climb};
        auto tilt = 0.008f * std::cos(angle);
        spot.height = std::min(spot.height + tilt, surface.domeHeight(70.f));
        auto layer = 0.0065f + 0.0035f * dice.share() * 0.5f
                     + 0.002f * std::sin(2.3f * loop + angle);
        path.add(surface.point(spot) + surface.normal(spot) * layer);
    }

    builder.add("CableOnHead",
                sweep(path, 0.0036f, {.samplesPerSpan = 3, .around = 10}),
                rubber,
                {},
                group);

    // Down behind the ear, twice round the neck and hanging on the chest.
    auto hanging = Vector<Vec3> {{-0.080f, 0.095f, -0.040f},
                                 {-0.088f, 0.020f, -0.050f},
                                 {-0.082f, -0.060f, -0.040f}};

    for (int i = 0; i <= 24; ++i)
    {
        auto angle = pi * 1.25f + 2.f * pi * static_cast<float>(i) / 12.f;
        auto front = std::cos(angle) > 0.f ? std::cos(angle) : 0.f;
        auto second = i > 12 ? 1.f : 0.f;
        hanging.add({(0.082f + 0.012f * second) * std::sin(angle),
                     -0.092f - (0.050f + 0.045f * second) * front,
                     (0.068f + 0.012f * second) * std::cos(angle) - 0.012f});
    }

    builder.add("CableRoundNeck",
                sweep(hanging, 0.0036f, {.samplesPerSpan = 4, .around = 10}),
                rubber,
                {},
                group);
    return group;
}
} // namespace Avenger::Characters
