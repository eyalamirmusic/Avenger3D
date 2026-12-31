#include "Film/Props/Microphones.h"

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto pi = std::numbers::pi_v<float>;

float radiansOf(float degrees)
{
    return degrees * pi / 180.f;
}

// Around the Y axis: 0 degrees is the front, 90 is +X.
Vec3 around(float degrees, float radius, float y)
{
    auto angle = radiansOf(degrees);
    return {radius * std::sin(angle), y, radius * std::cos(angle)};
}

// columns by rows of quads over u and v from 0 to 1, u to the right and v up
// seen from outside. The texture is `metres` large.
Primitive patch(int columns,
                int rows,
                const Vec2& metres,
                const std::function<Vec3(float, float)>& place)
{
    auto mesh = Primitive {};

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column <= columns; ++column)
        {
            auto u = static_cast<float>(column) / static_cast<float>(columns);
            auto v = static_cast<float>(row) / static_cast<float>(rows);
            auto& vertex = mesh.vertices.emplace_back();
            vertex.position = place(u, v);
            vertex.uv0 = {u * metres.x, v * metres.y};
        }

    auto index = [&](int column, int row)
    { return static_cast<std::uint32_t>(row * (columns + 1) + column); };

    auto triangle = [&](std::uint32_t a, std::uint32_t b, std::uint32_t c)
    {
        auto at = [&](std::uint32_t i)
        { return mesh.vertices[static_cast<int>(i)].position; };

        if (length(cross(at(b) - at(a), at(c) - at(a))) < 1e-12f)
            return;

        mesh.indices.add(a);
        mesh.indices.add(b);
        mesh.indices.add(c);
    };

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto a = index(column, row);
            auto b = index(column + 1, row);
            auto c = index(column + 1, row + 1);
            auto d = index(column, row + 1);
            triangle(a, b, c);
            triangle(a, c, d);
        }

    mesh = withSmoothNormals(std::move(mesh), 38.f);
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

struct SurfacePoint
{
    Vec3 position, normal;
};

// A surface by metres to the right and up on it, seen from outside.
using Surface = std::function<SurfacePoint(float, float)>;

struct Weave
{
    float pitch = 0.0019f;
    float wire = 0.0004f;
};

// Two sets of round wires over and under each other, of which only the outer
// half is there. `isInside` cuts the cloth to shape.
Primitive wovenWires(const Vec2& size,
                     const Surface& surface,
                     const std::function<bool(float, float)>& isInside,
                     const Weave& weave)
{
    constexpr auto sides = 4;
    auto mesh = Primitive {};

    auto addWires = [&](bool isUpright)
    {
        auto runLength = isUpright ? size.y : size.x;
        auto span = isUpright ? size.x : size.y;
        auto wires = std::max(1, static_cast<int>(std::lround(span / weave.pitch)));
        auto steps =
            std::max(2, 2 * static_cast<int>(std::lround(runLength / weave.pitch)));

        for (int wire = 0; wire < wires; ++wire)
        {
            auto across = span * (static_cast<float>(wire) + 0.5f)
                          / static_cast<float>(wires);
            auto phase = (wire % 2 == 0) == isUpright ? 1.f : -1.f;
            auto wasInside = false;

            for (int step = 0; step <= steps; ++step)
            {
                auto along = runLength * static_cast<float>(step)
                             / static_cast<float>(steps);
                auto u = isUpright ? across : along;
                auto v = isUpright ? along : across;

                if (!isInside(u, v))
                {
                    wasInside = false;
                    continue;
                }

                auto [position, normal] = surface(u, v);
                auto delta = 0.25f * weave.pitch;
                auto side = isUpright ? surface(u + delta, v).position
                                            - surface(u - delta, v).position
                                      : surface(u, v - delta).position
                                            - surface(u, v + delta).position;
                side = normalize(side - normal * dot(side, normal));

                // Up on every other crossing; a wire's bends lie halfway between.
                auto quarter = step % 4;
                auto rise = quarter == 1 ? 1.f : (quarter == 3 ? -1.f : 0.f);
                auto centre = position + normal * (phase * rise * weave.wire);

                for (int i = 0; i <= sides; ++i)
                {
                    auto angle = radiansOf(-100.f
                                           + 200.f * static_cast<float>(i)
                                                 / static_cast<float>(sides));
                    auto out = side * std::sin(angle) + normal * std::cos(angle);
                    auto& vertex = mesh.vertices.emplace_back();
                    vertex.position = centre + out * weave.wire;
                    vertex.normal = out;
                    vertex.uv0 = {across + weave.wire * angle, along};
                }

                if (wasInside)
                {
                    auto next = mesh.vertices.size() - (sides + 1);
                    auto last = next - (sides + 1);

                    for (int i = 0; i < sides; ++i)
                        for (auto corner: {last + i,
                                           last + i + 1,
                                           next + i + 1,
                                           last + i,
                                           next + i + 1,
                                           next + i})
                            mesh.indices.add(static_cast<std::uint32_t>(corner));
                }

                wasInside = true;
            }
        }
    };

    addWires(true);
    addWires(false);
    mesh = withTangents(std::move(mesh));
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

// An outline carried up through sections, each scaled along x and z.
struct Section
{
    float y = 0.f;
    float scaleX = 1.f;
    float scaleZ = 1.f;
};

Primitive loft(Vector<Vec2> outline, const Vector<Section>& sections)
{
    auto area = 0.f;

    for (int i = 0; i < outline.size(); ++i)
    {
        auto a = outline[i];
        auto b = outline[(i + 1) % outline.size()];
        area += a.x * b.y - b.x * a.y;
    }

    // Right is from the front to +X, clockwise in x and z.
    if (area > 0.f)
        outline.reverse();

    auto count = outline.size();
    auto rows = sections.size() - 1;
    return mapBox(patch(count,
                        rows,
                        {1.f, 1.f},
                        [&](float u, float v)
                        {
                            auto column = static_cast<int>(
                                std::lround(u * static_cast<float>(count)));
                            auto row = static_cast<int>(
                                std::lround(v * static_cast<float>(rows)));
                            auto point = outline[column % count];
                            auto section = sections[row];
                            return Vec3 {point.x * section.scaleX,
                                         section.y,
                                         point.y * section.scaleZ};
                        }));
}

// A thumb wheel along +Y, standing on the origin.
Primitive knurledKnob(float radius, float height, int teeth)
{
    auto outline = Vector<Vec2> {};

    for (int i = 0; i < 2 * teeth; ++i)
    {
        auto angle = pi * static_cast<float>(i) / static_cast<float>(teeth);
        auto reach = i % 2 == 0 ? radius : radius * 0.92f;
        outline.add({reach * std::cos(angle), reach * std::sin(angle)});
    }

    auto knob = extrude(outline, height, {.edge = 0.12f * height, .edgeSegments = 2});
    return transformed(std::move(knob), at({0.f, 0.5f * height, 0.f}, turnX(-90.f)));
}

struct Finish
{
    MaterialHandle satin, wires, shadedWires, lining, black, elastic, steel, dark;
};

Finish makeFinish(StageBuilder& builder, MicrophoneKind kind)
{
    auto finish = Finish {};

    auto satin = Materials::nickel(builder, 0.33f);
    satin.name = "MicrophoneSatin";
    satin.baseColourFactor = {0.86f, 0.825f, 0.77f, 1.f};
    finish.satin = builder.material(satin);

    auto isDark = kind == MicrophoneKind::Dark;
    finish.wires = isDark
        ? builder.material("MicrophoneEdgeWires", {0.52f, 0.53f, 0.56f}, 0.36f, 1.f)
        : builder.material("MicrophoneWires", {0.9f, 0.87f, 0.82f}, 0.34f, 1.f);
    finish.shadedWires =
        builder.material("MicrophoneShadedWires", {0.15f, 0.155f, 0.17f}, 0.38f, 1.f);

    auto lining = Materials::microphoneGrille(builder, {0.05f, 0.05f, 0.052f});
    lining.name = "MicrophoneLining";
    lining.roughnessFactor = 1.f;
    finish.lining = builder.material(Materials::scaled(lining, 0.5f));

    // The dark microphone's cage has the blue-grey of its case.
    auto black = isDark ? Materials::powderCoat(builder, {0.028f, 0.032f, 0.041f})
                        : Materials::powderCoat(builder);
    black.normalScale = 0.3f;

    if (isDark)
        black.name = "MicrophoneCage";

    finish.black = builder.material(black);
    finish.elastic = builder.material(Materials::rubber(builder));
    finish.steel = builder.material(Materials::nickel(builder));

    auto paint = Materials::powderCoat(builder, {0.041f, 0.047f, 0.060f});
    paint.name = "MicrophonePaint";
    paint.roughnessFactor = 0.9f;

    // A finer grain than on a stand: this is seen from a hand's width away.
    paint.normalScale = 0.25f;
    finish.dark = builder.material(paint);
    return finish;
}

struct MountShape
{
    // The cage, and the ring around the microphone that hangs in it.
    float radius = 0.05f;
    float halfHeight = 0.02f;
    float tube = 0.0032f;
    float cradle = 0.032f;
    int cords = 8;
    bool hasTeeth = false;

    // From the joint to the microphone's axis.
    float reach = 0.082f;
};

// The cage around (0, 0, reach), the cords in it, and the arm back to the joint
// at the origin.
NodeHandle addMount(StageBuilder& builder,
                    const MountShape& shape,
                    const Finish& finish,
                    NodeHandle root)
{
    auto mount = builder.group("ShockMount", {}, root);
    auto middle = at({0.f, 0.f, shape.reach});
    auto cage = Primitive {};

    for (auto side: {-1.f, 1.f})
    {
        auto y = side * shape.halfHeight;
        append(cage,
               transformed(torus(shape.radius, shape.tube, {.segments = 72, .around = 12}),
                           at({0.f, y, 0.f})));
        append(cage,
               transformed(torus(shape.cradle, 0.0022f, {.segments = 56, .around = 10}),
                           at({0.f, y, 0.f})));
    }

    for (int i = 0; i < 4; ++i)
    {
        auto degrees = 45.f + 90.f * static_cast<float>(i);
        append(cage,
               sweep({around(degrees, shape.radius, -shape.halfHeight),
                      around(degrees, shape.radius, shape.halfHeight)},
                     shape.tube * 0.95f,
                     {.around = 12}));
    }

    // The sleeve that grips the microphone.
    append(cage,
           transformed(tube(shape.cradle, 0.0024f, 1.7f * shape.halfHeight, {.edge = 0.0008f}),
                       at({0.f, -0.85f * shape.halfHeight, 0.f})));

    auto step = 360.f / static_cast<float>(shape.cords);

    for (int i = 0; i < shape.cords; ++i)
    {
        auto degrees = step * (static_cast<float>(i) + 0.5f);

        for (auto side: {-1.f, 1.f})
        {
            // Hooks on the cradle; clips on the cage, toothed ones on the dark one.
            append(cage,
                   transformed(
                       roundedBox({0.005f, 0.006f, 0.006f}, 0.0012f, 2),
                       at(around(degrees, shape.cradle + 0.002f, side * shape.halfHeight),
                          turnY(degrees))));

            auto clip = shape.hasTeeth ? Vec3 {0.012f, 0.011f, 0.011f}
                                       : Vec3 {0.0065f, 0.009f, 0.0085f};
            append(cage,
                   transformed(roundedBox(clip, 0.0014f, 2),
                               at(around(degrees + 0.5f * step,
                                         shape.radius,
                                         side * shape.halfHeight),
                                  turnY(degrees + 0.5f * step))));

            if (!shape.hasTeeth)
                continue;

            for (auto tooth: {-1.f, 0.f, 1.f})
                append(cage,
                       transformed(
                           chamferedBox({0.0022f, 0.013f, 0.0045f}, 0.0006f),
                           at(around(degrees + 0.5f * step + 5.f * tooth,
                                     shape.radius + 0.0065f,
                                     side * shape.halfHeight),
                              turnY(degrees + 0.5f * step + 5.f * tooth))));
        }
    }

    // The arm: a flat bar from the cage to a knuckle with a clamping knob.
    auto back = shape.reach - shape.radius;
    append(cage,
           transformed(roundedBox({0.013f, 2.f * shape.halfHeight + 0.008f, 0.006f}, 0.002f),
                       at({0.f, 0.f, -shape.radius - 0.002f})));
    append(cage,
           transformed(roundedBox({0.011f, 0.017f, back}, 0.002f),
                       at({0.f, 0.f, -shape.radius - 0.5f * back})));
    builder.add("Cage", std::move(cage), finish.black, middle, mount);

    auto cords = Primitive {};

    for (auto side: {-1.f, 1.f})
    {
        auto y = side * shape.halfHeight;
        auto path = Vector<Vec3> {};

        for (int i = 0; i < shape.cords; ++i)
        {
            auto degrees = step * (static_cast<float>(i) + 0.5f);
            path.add(around(degrees - 0.1f * step, shape.cradle + 0.0055f, y));
            path.add(around(degrees + 0.1f * step, shape.cradle + 0.0055f, y));
            path.add(around(degrees + 0.42f * step, shape.radius - 0.0035f, y));
            path.add(around(degrees + 0.58f * step, shape.radius - 0.0035f, y));
        }

        append(cords,
               sweep(path, 0.0014f, {.smooth = false, .closed = true, .around = 8}));
    }

    builder.add("Elastic", std::move(cords), finish.elastic, middle, mount);

    auto knuckle = merged({transformed(lathe({{0.f, -0.012f},
                                              {0.0105f, -0.012f},
                                              {0.0105f, 0.012f},
                                              {0.f, 0.012f}},
                                             {.segments = 36, .edge = 0.0015f}),
                                       at({}, turnZ(90.f))),
                           transformed(knurledKnob(0.0125f, 0.011f, 18),
                                       at({0.013f, 0.f, 0.f}, turnZ(-90.f)))});
    builder.add("Knuckle", std::move(knuckle), finish.black, {}, mount);

    auto bolt = transformed(lathe({{0.f, 0.f}, {0.004f, 0.f}, {0.004f, 0.003f}, {0.f, 0.004f}},
                                  {.segments = 20, .edge = 0.0006f}),
                            at({-0.0118f, 0.f, 0.f}, turnZ(90.f)));
    builder.add("Bolt", std::move(bolt), finish.steel, {}, mount);
    return mount;
}

struct Anchors
{
    // In the body's space.
    Vec3 capsule, socket;
    float depth = 0.f;
};

MicrophoneParts finishParts(StageBuilder& builder,
                            NodeHandle root,
                            NodeHandle body,
                            NodeHandle mount,
                            const Vec3& bodyOffset,
                            const Anchors& anchors)
{
    auto parts = MicrophoneParts {};
    parts.root = root;
    parts.body = body;
    parts.mount = mount;
    parts.capsule = builder.group("Capsule", at(anchors.capsule), body);
    parts.socket = builder.group("Socket", at(anchors.socket), body);
    parts.capsulePosition = bodyOffset + anchors.capsule;
    parts.capsuleAxis = {0.f, 0.f, 1.f};
    parts.socketPosition = bodyOffset + anchors.socket;
    parts.socketDirection = {0.f, -1.f, 0.f};
    parts.capsuleDepth = anchors.depth;
    return parts;
}

bool everywhere(float, float)
{
    return true;
}

// A round grille's wires around (0, y, 0), from y = bottom to top.
Primitive wovenTube(float radius, float bottom, float top, const Weave& weave,
                    const std::function<bool(float, float)>& isInside = everywhere)
{
    auto length = 2.f * pi * radius;

    // An even number of wires, so that the weave closes on itself.
    auto wires = 2.f * std::round(0.5f * length / weave.pitch);
    auto fitted = Weave {.pitch = length / wires, .wire = weave.wire};

    return wovenWires({length, top - bottom},
                      [=](float u, float v)
                      {
                          auto degrees = 180.f + 360.f * u / length;
                          return SurfacePoint {around(degrees, radius, bottom + v),
                                               around(degrees, 1.f, 0.f)};
                      },
                      isInside,
                      fitted);
}

// Wires over a shallow dome facing +Y, `rise` higher in its middle than at
// `height`, around the edge.
Primitive wovenDome(float radius, float height, float rise, const Weave& weave)
{
    auto heightAt = [=](float x, float z)
    { return height + rise * (1.f - (x * x + z * z) / (radius * radius)); };

    return wovenWires({2.f * radius, 2.f * radius},
                      [=](float u, float v)
                      {
                          auto x = u - radius;
                          auto z = radius - v;
                          auto slope = 2.f * rise / (radius * radius);
                          return SurfacePoint {
                              {x, heightAt(x, z), z},
                              normalize(Vec3 {slope * x, 1.f, slope * z})};
                      },
                      [=](float u, float v)
                      { return std::hypot(u - radius, v - radius) < radius; },
                      weave);
}

MaterialHandle texturedGrille(StageBuilder& builder, const Vec3& colour)
{
    return builder.material(Materials::microphoneGrille(builder, colour));
}

struct SilverShape
{
    float radius = 0.0295f;
    float height = 0.21f;
    float mountAt = 0.052f;

    // The openings in the grille's frame.
    float low = 0.1285f;
    float high = 0.2015f;
};

// Half of how wide an opening is at this height, in degrees around the axis:
// straight sides with large round corners, so the posts flare into the rings.
float openingAt(const SilverShape& shape, float y)
{
    auto t = 2.f * (y - shape.low) / (shape.high - shape.low) - 1.f;
    auto left = std::max(0.f, 1.f - std::pow(std::abs(t), 2.8f));
    return 70.f * std::pow(left, 1.f / 2.8f);
}

Primitive silverFrame(const SilverShape& shape)
{
    constexpr auto arc = 20;
    constexpr auto bevel = 0.0005f;
    auto outer = shape.radius;
    auto inner = outer - 0.0019f;
    auto posts = Primitive {};

    for (auto side: {90.f, 270.f})
        append(posts,
               patch(2 * arc + 4,
                     44,
                     {0.2f, shape.high - shape.low},
                     [&](float u, float v)
                     {
                         auto y = shape.low
                                  + (shape.high - shape.low) * 0.5f
                                        * (1.f - std::cos(pi * v));
                         auto half = 90.f - openingAt(shape, y);
                         auto rounded = half - bevel / outer * 180.f / pi;
                         auto i = static_cast<int>(
                             std::lround(u * static_cast<float>(2 * arc + 4)));

                         auto swing = [](int step, float reach)
                         {
                             return reach
                                    * (2.f * static_cast<float>(step)
                                           / static_cast<float>(arc)
                                       - 1.f);
                         };

                         if (i <= arc)
                             return around(side + swing(i, rounded), outer, y);
                         if (i == arc + 1)
                             return around(side + half, outer - bevel, y);
                         if (i <= 2 * arc + 2)
                             return around(side - swing(i - arc - 2, half), inner, y);
                         if (i == 2 * arc + 3)
                             return around(side - half, outer - bevel, y);

                         return around(side - rounded, outer, y);
                     }));

    // The ring at the end, rounded towards the grille's lid.
    append(posts,
           lathe({{inner, shape.high - 0.0006f},
                  {outer, shape.high - 0.0006f},
                  {outer, shape.high + 0.0042f, Corner::Auto, 0.0022f},
                  {outer - 0.0034f, shape.high + 0.0052f},
                  {outer - 0.0042f, shape.high + 0.0036f}},
                 {.segments = 96, .closed = true}));
    return posts;
}
} // namespace

MicrophoneParts addSilverMicrophone(StageBuilder& builder,
                                    const MicrophoneOptions& options)
{
    auto finish = makeFinish(builder, MicrophoneKind::Silver);
    auto shape = SilverShape {};
    auto radius = shape.radius;
    auto root = builder.group("SilverMicrophone", options.placement, options.parent);
    auto mountShape = MountShape {.cradle = radius + 0.0035f};
    auto mount = addMount(builder, mountShape, finish, root);
    auto offset = Vec3 {0.f, -shape.mountAt, mountShape.reach};
    auto body = builder.group("Body", at(offset), root);

    // The case: a turned foot with the socket in it, a seam, the ring under the
    // grille.
    auto shell = lathe({{0.f, 0.004f},
                        {0.0095f, 0.004f},
                        {0.0095f, 0.f},
                        {0.0135f, 0.f, Corner::Auto, 0.001f},
                        {0.0145f, 0.006f},
                        {radius - 0.0035f, 0.0095f, Corner::Auto, 0.0015f},
                        {radius - 0.002f, 0.017f},
                        {radius - 0.002f, 0.019f},
                        {radius - 0.0005f, 0.0195f, Corner::Auto, 0.0005f},
                        {radius - 0.0005f, 0.1115f, Corner::Auto, 0.0005f},
                        {radius - 0.0014f, 0.1118f},
                        {radius - 0.0014f, 0.1126f},
                        {radius, 0.113f, Corner::Auto, 0.0005f},
                        {radius, shape.low + 0.0004f},
                        {radius - 0.0025f, shape.low + 0.0004f},
                        {0.f, shape.low - 0.0004f}},
                       {.segments = 112});
    builder.add("Case", std::move(shell), finish.satin, {}, body);
    builder.add("GrilleFrame", silverFrame(shape), finish.satin, {}, body);

    // Two slide switches side by side below the grille, sunk into the case.
    auto wells = Primitive {};
    auto sliders = Primitive {};

    for (auto side: {-1.f, 1.f})
    {
        auto degrees = 14.f * side;
        append(wells,
               transformed(roundedBox({0.0088f, 0.0042f, 0.0016f}, 0.0007f, 2),
                           at(around(degrees, radius - 0.0009f, 0.1f), turnY(degrees))));
        append(sliders,
               transformed(roundedBox({0.0028f, 0.0028f, 0.0018f}, 0.0005f, 2),
                           at(around(degrees + 3.f * side, radius - 0.0001f, 0.1f),
                              turnY(degrees + 3.f * side))));
    }

    builder.add("SwitchWells", std::move(wells), finish.black, {}, body);
    builder.add("Switches", std::move(sliders), finish.steel, {}, body);

    // Under the wires a finer dark gauze, so that no light comes through.
    auto wireRadius = radius - 0.0016f;
    auto lidHeight = shape.high + 0.0034f;
    auto lidRadius = radius - 0.0038f;
    auto wires = Weave {};

    if (options.grille == Grille::Woven)
    {
        auto lining = lathe({{wireRadius - 0.0011f, shape.low - 0.001f},
                             {wireRadius - 0.0011f, shape.high + 0.001f},
                             {lidRadius, lidHeight - 0.0012f},
                             {0.5f * lidRadius, lidHeight + 0.0008f},
                             {0.f, lidHeight + 0.0015f}},
                            {.segments = 72});
        builder.add("Lining", std::move(lining), finish.lining, {}, body);

        // No wires behind the posts, where nobody sees them.
        auto turn = 2.f * pi * wireRadius;
        auto isOpen = [=](float u, float v)
        {
            auto degrees = std::fmod(180.f + 360.f * u / turn, 180.f);
            auto fromFront = std::min(degrees, 180.f - degrees);
            return fromFront < openingAt(shape, shape.low + v) + 5.f;
        };

        auto cloth = merged(
            {wovenTube(wireRadius, shape.low, shape.high, wires, isOpen),
             wovenDome(lidRadius, lidHeight, 0.0042f, wires)});
        builder.add("Grille", std::move(cloth), finish.wires, {}, body);
    }
    else
    {
        auto side = lathe({{wireRadius, shape.low}, {wireRadius, shape.high}},
                          {.segments = 72});
        auto lid = mapPlanar(lathe({{lidRadius, lidHeight, Corner::Smooth},
                                    {0.7f * lidRadius, lidHeight + 0.0014f, Corner::Smooth},
                                    {0.f, lidHeight + 0.0028f, Corner::Smooth}},
                                   {.segments = 72}),
                             {0.f, 1.f, 0.f});
        builder.add("Grille",
                    merged({side, lid}),
                    texturedGrille(builder, {0.74f, 0.71f, 0.65f}),
                    {},
                    body);
    }

    return finishParts(builder,
                       root,
                       body,
                       mount,
                       offset,
                       {.capsule = {0.f, 0.5f * (shape.low + shape.high), 0.f},
                        .socket = {0.f, 0.003f, 0.f},
                        .depth = radius});
}

namespace
{
struct DarkShape
{
    Vec2 half {0.0275f, 0.02f};

    // Half of the side band's width, and of the flat front's.
    float band = 0.0068f;
    float front = 0.0175f;

    float low = 0.087f;
    float high = 0.1505f;
    float height = 0.16f;
    // The cage closes just under the grilles.
    float mountAt = 0.052f;

    // How much narrower the top is than the sides below its shoulders.
    float shoulder = 0.2f;

    Vector<Vec2> outline(float inset = 0.f) const
    {
        auto x = half.x - inset;
        auto z = half.y - inset;
        return roundedOutline({{front, z},
                               {x, band},
                               {x, -band},
                               {front, -z},
                               {-front, -z},
                               {-x, -band},
                               {-x, band},
                               {-front, z}},
                              0.003f,
                              4);
    }
};

// The flat front of one side's grille, or its edge: the slanting strips beside the
// band, and the cloth that curls over the top to it.
enum class GrillePart
{
    Front,
    Edge
};

// One side's grille: from the left band over the front to the right one, and over
// the top to the band there.
Primitive darkGrille(const DarkShape& shape, const Weave& weave, GrillePart part)
{
    constexpr auto inset = 0.0011f;
    auto corners = Vector<Vec3> {{-shape.half.x + inset, 0.f, shape.band},
                                 {-shape.front, 0.f, shape.half.y - inset},
                                 {shape.front, 0.f, shape.half.y - inset},
                                 {shape.half.x - inset, 0.f, shape.band}};
    auto path = roundedPath(corners, 0.004f, 6);
    auto distances = Vector<float> {0.f};

    for (int i = 1; i < path.size(); ++i)
        distances.add(distances[i - 1] + length(path[i] - path[i - 1]));

    auto total = distances[distances.size() - 1];

    auto placeAt = [=](float u)
    {
        auto distance = std::clamp(u, 0.f, total);
        auto i = 1;

        while (i < path.size() - 1 && distances[i] < distance)
            ++i;

        auto share = (distance - distances[i - 1]) / (distances[i] - distances[i - 1]);
        return lerp(path[i - 1], path[i], share);
    };

    // Up the side, then a quarter turn to the band.
    constexpr auto curl = 0.016f;
    auto upright = shape.high - shape.low;
    auto rise = shape.height - shape.high - 0.0004f;

    auto pointAt = [=](float u, float v)
    {
        auto foot = placeAt(u);

        if (v <= upright)
            return foot + Vec3 {0.f, shape.low + v, 0.f};

        auto turned = std::min((v - upright) / curl, 1.f) * 0.5f * pi;
        auto excess = std::max(foot.z - shape.band, 0.0002f);
        return Vec3 {foot.x * (1.f - shape.shoulder * std::sin(turned)),
                     shape.high + rise * std::sin(turned),
                     shape.band + excess * std::cos(turned)};
    };

    auto edge = length(corners[1] - corners[0]);
    auto isInside = [=](float u, float v)
    {
        auto overlap = part == GrillePart::Edge ? weave.pitch : 0.f;
        auto isFront = u > edge + overlap && u < total - edge - overlap
                       && v < upright - overlap;
        return isFront == (part == GrillePart::Front);
    };

    return wovenWires({total, upright + curl},
                      [=](float u, float v)
                      {
                          // Clear of the ends, where the cloth has no direction.
                          auto x = std::clamp(u, 0.0008f, total - 0.0008f);
                          auto y = std::min(v, upright + 0.9f * curl);
                          auto along = pointAt(x + 0.0006f, y) - pointAt(x - 0.0006f, y);
                          auto up = pointAt(x, y + 0.0006f) - pointAt(x, y - 0.0006f);

                          // Enlarged: where the cloth narrows to the band, the cross
                          // product is too short for normalize(), and wires without
                          // a way out lie flat and turn inside out.
                          constexpr auto large = 1e4f;
                          return SurfacePoint {pointAt(u, v),
                                               normalize(cross(along * large, up * large))};
                      },
                      isInside,
                      weave);
}

// The pop filter's old clamp on the cage: a bent bar up beside the microphone
// that ends above it in a screw. From the cage's ring, leaning away.
NodeHandle addFilterClamp(StageBuilder& builder,
                          const MountShape& shape,
                          const Finish& finish,
                          float lean,
                          NodeHandle mount)
{
    constexpr auto degrees = 288.f;
    auto foot = around(degrees, shape.radius + 0.002f, shape.halfHeight)
                + Vec3 {0.f, 0.f, shape.reach};
    auto clamp = builder.group("FilterClamp", at(foot, turnY(degrees) * turnX(lean)), mount);

    auto bar = [](float x, float y, float width, float height)
    {
        return transformed(roundedBox({width, height, 0.0075f}, 0.0008f, 2),
                           at({x, y, 0.f}));
    };

    builder.add("Bar",
                merged({bar(0.f, 0.037f, 0.0048f, 0.09f),
                        bar(-0.007f, 0.08f, 0.0188f, 0.0042f),
                        bar(0.f, 0.0865f, 0.0048f, 0.0165f),
                        bar(-0.007f, 0.093f, 0.0188f, 0.0042f),
                        bar(-0.014f, 0.0993f, 0.0048f, 0.0165f),
                        bar(-0.007f, 0.1055f, 0.0188f, 0.0042f)}),
                finish.dark,
                {},
                clamp);

    auto along = [](float x) { return at({x, 0.1152f, 0.f}, turnZ(-90.f)); };
    auto drum = [](float radius, float length)
    {
        return lathe({{0.f, 0.f}, {radius, 0.f}, {radius, length}, {0.f, length}},
                     {.segments = 36, .edge = 0.0007f});
    };

    builder.add("Barrel",
                merged({transformed(drum(0.0078f, 0.0105f), along(-0.0155f)),
                        transformed(drum(0.0078f, 0.0062f), along(-0.0045f))}),
                finish.satin,
                {},
                clamp);
    builder.add("Screw", transformed(drum(0.0046f, 0.0115f), along(0.f)), finish.steel, {}, clamp);
    builder.add("Knob", knurledKnob(0.0102f, 0.0062f, 18), finish.elastic, along(0.0112f), clamp);
    return clamp;
}
} // namespace

MicrophoneParts addDarkMicrophone(StageBuilder& builder,
                                  const MicrophoneOptions& options)
{
    auto finish = makeFinish(builder, MicrophoneKind::Dark);
    auto shape = DarkShape {};
    auto root = builder.group("DarkMicrophone", options.placement, options.parent);
    auto mountShape = MountShape {.radius = 0.049f,
                                  .halfHeight = 0.015f,
                                  .tube = 0.0042f,
                                  .cradle = 0.0315f,
                                  .cords = 8,
                                  .hasTeeth = true,
                                  .reach = 0.08f};
    auto mount = addMount(builder, mountShape, finish, root);
    auto clamp = addFilterClamp(builder, mountShape, finish, options.clampLean, mount);
    auto offset = Vec3 {0.f, -shape.mountAt, mountShape.reach};
    auto body = builder.group("Body", at(offset), root);

    auto bottom = loft(shape.outline(),
                       {{0.f, 0.f, 0.f},
                        {0.f, 0.6f, 0.76f},
                        {0.0012f, 0.64f, 0.81f},
                        {0.03f, 0.74f, 0.88f},
                        {0.05f, 0.9f, 0.96f},
                        {0.062f, 0.98f, 0.99f},
                        {0.07f, 1.f, 1.f},
                        {shape.low - 0.0008f, 1.f, 1.f},
                        {shape.low, 0.98f, 0.97f},
                        {shape.low, 0.f, 0.f}});

    // The band between the grilles: up one side, over the square shoulders and down
    // the other. A solid plate, whose inside the lining hides.
    auto bandSide = shape.half.x + 0.0002f;
    auto bandTop = bandSide * (1.f - shape.shoulder);
    auto band = extrude({{-bandSide, shape.low - 0.0015f},
                         {bandSide, shape.low - 0.0015f},
                         {bandSide, shape.high + 0.001f},
                         {bandTop, shape.height},
                         {-bandTop, shape.height},
                         {-bandSide, shape.high + 0.001f}},
                        2.f * shape.band + 0.001f,
                        {.edge = 0.0009f, .edgeSegments = 2});
    builder.add("Case", merged({bottom, band}), finish.dark, {}, body);

    // What the wires lie on, curling over the top as they do.
    auto core = [&](float inset)
    {
        auto sections = Vector<Section> {{shape.low - 0.001f, 1.f, 1.f}};
        constexpr auto steps = 8;

        for (int i = 0; i <= steps; ++i)
        {
            auto turned = 0.5f * pi * static_cast<float>(i) / steps;
            auto kept = shape.band / shape.half.y;
            sections.add({shape.high
                              + (shape.height - shape.high - inset) * std::sin(turned),
                          1.f - shape.shoulder * std::sin(turned),
                          kept + (1.f - kept) * std::cos(turned)});
        }

        return loft(shape.outline(inset), sections);
    };

    if (options.grille == Grille::Woven)
    {
        builder.add("Lining", core(0.0022f), finish.lining, {}, body);

        auto addCloth = [&](const char* name, GrillePart part, MaterialHandle wires)
        {
            auto cloth = darkGrille(shape, {.pitch = 0.0018f, .wire = 0.00037f}, part);
            auto both = merged({cloth, transformed(cloth, at({}, turnY(180.f)))});
            builder.add(name, std::move(both), wires, {}, body);
        };

        addCloth("Grille", GrillePart::Front, finish.shadedWires);
        addCloth("GrilleEdge", GrillePart::Edge, finish.wires);
    }
    else
        builder.add("Grille",
                    core(0.001f),
                    texturedGrille(builder, {0.3f, 0.31f, 0.33f}),
                    {},
                    body);

    // Two slide switches and a pin-hole lamp on the front of the case.
    auto wells = Primitive {};
    auto sliders = Primitive {};

    for (auto side: {-1.f, 1.f})
    {
        append(wells,
               transformed(roundedBox({0.0092f, 0.0038f, 0.0012f}, 0.0005f, 2),
                           at({0.0085f * side, 0.076f, shape.half.y - 0.0003f})));
        append(sliders,
               transformed(roundedBox({0.0026f, 0.0026f, 0.0016f}, 0.0004f, 2),
                           at({0.0085f * side + 0.002f, 0.076f, shape.half.y + 0.0003f})));
    }

    builder.add("SwitchWells", std::move(wells), finish.black, {}, body);
    builder.add("Switches", std::move(sliders), finish.steel, {}, body);

    // The steel ring of the socket under the case.
    builder.add("SocketRing",
                transformed(tube(0.0098f, 0.0012f, 0.004f, {.edge = 0.0004f}),
                            at({0.f, -0.0032f, 0.f})),
                finish.steel,
                {},
                body);

    auto parts = finishParts(builder,
                             root,
                             body,
                             mount,
                             offset,
                             {.capsule = {0.f, 0.5f * (shape.low + shape.high), 0.f},
                              .socket = {0.f, 0.f, 0.f},
                              .depth = shape.half.y});
    parts.filterClamp = clamp;
    return parts;
}

namespace
{
constexpr auto pencilRadius = 0.0105f;

// The engraved markings between the two switches, as a decal around the front
// of the tube.
Canvas pencilMarkings()
{
    auto canvas = Canvas {512, 256};
    auto ink = hex(0x1a1a1a);
    canvas.clear(ink.withAlpha(0.f));
    canvas.drawText("CARDIOID", {24.f, 70.f}, 40.f, ink, {.letterSpacing = 0.08f});
    canvas.drawText("20 - 20k", {24.f, 226.f}, 40.f, ink, {.letterSpacing = 0.04f});

    // The heart-shaped pattern, and a low-cut slope.
    auto heart = Points {};

    for (int i = 0; i < 40; ++i)
    {
        auto angle = 2.f * pi * static_cast<float>(i) / 40.f;
        auto reach = 26.f * (1.f - std::sin(angle));
        heart.push_back({330.f + reach * std::cos(angle), 34.f - reach * std::sin(angle)});
    }

    canvas.drawPolyline(heart, 7.f, ink, true);
    canvas.drawPolyline({{290.f, 224.f}, {330.f, 184.f}, {400.f, 184.f}}, 8.f, ink);
    canvas.fillRect({440.f, 20.f, 14.f, 70.f}, hex(0xc02318));
    canvas.fillRect({440.f, 168.f, 14.f, 70.f}, hex(0xc02318));
    return canvas;
}
} // namespace

MicrophoneParts addPencilMicrophone(StageBuilder& builder,
                                    const MicrophoneOptions& options)
{
    constexpr auto radius = pencilRadius;
    constexpr auto length = 0.165f;
    constexpr auto above = 0.034f;
    auto finish = makeFinish(builder, MicrophoneKind::Pencil);
    auto root = builder.group("PencilMicrophone", options.placement, options.parent);

    // Built standing up, then laid down with its top to the front.
    auto offset = Vec3 {0.f, above, -0.062f};
    auto body = builder.group("Body", at(offset), root);
    auto lying = builder.group("Tube", at({}, turnX(90.f)), body);

    auto shell = lathe({{0.f, 0.003f},
                        {0.0082f, 0.003f},
                        {0.0082f, 0.f},
                        {radius - 0.0004f, 0.f, Corner::Auto, 0.0008f},
                        {radius - 0.0004f, 0.118f},
                        {radius - 0.0012f, 0.1183f},
                        {radius - 0.0012f, 0.1191f},
                        {radius, 0.1194f},
                        {radius, 0.139f, Corner::Auto, 0.0004f},
                        {radius - 0.0022f, 0.1392f},
                        {0.f, 0.1392f}},
                       {.segments = 72});

    // The slotted head: thin bars all around between two rings.
    auto head = lathe({{0.f, 0.1525f},
                       {radius - 0.0022f, 0.1525f},
                       {radius, 0.1527f},
                       {radius, length, Corner::Auto, 0.0009f},
                       {radius - 0.002f, length},
                       {radius - 0.0022f, length - 0.0016f},
                       {0.f, length - 0.0016f}},
                      {.segments = 72});
    auto bars = Primitive {};

    for (int i = 0; i < 26; ++i)
    {
        auto degrees = 360.f * static_cast<float>(i) / 26.f;
        append(bars,
               transformed(chamferedBox({0.0012f, 0.0142f, 0.0014f}, 0.0002f),
                           at(around(degrees, radius - 0.0008f, 0.1459f),
                              turnY(degrees))));
    }

    builder.add("Case", merged({shell, head, bars}), finish.satin, {}, lying);
    builder.add("Lining",
                transformed(frustum(radius - 0.0024f, radius - 0.0024f, 0.0142f),
                            at({0.f, 0.1388f, 0.f})),
                finish.lining,
                {},
                lying);

    if (options.grille == Grille::Woven)
    {
        builder.add("EndLining",
                    transformed(disc(radius - 0.0021f), at({0.f, length - 0.0014f, 0.f})),
                    finish.lining,
                    {},
                    lying);
        builder.add("Grille",
                    wovenDome(radius - 0.0021f,
                              length - 0.0008f,
                              0.0003f,
                              {.pitch = 0.0011f, .wire = 0.00022f}),
                    finish.wires,
                    {},
                    lying);
    }
    else
        builder.add("Grille",
                    transformed(disc(radius - 0.0021f), at({0.f, length - 0.0008f, 0.f})),
                    texturedGrille(builder, {0.74f, 0.71f, 0.65f}),
                    {},
                    lying);

    // Turned to +X, where cameras beside the singer see them: two small
    // switches, and the markings around them.
    auto markings = decalMaterial(builder, "PencilMarkings", pencilMarkings(), 0.5f);

    for (auto side: {90.f, 270.f})
    {
        // Reads along the tube, its top away from the floor.
        auto forward = side > 180.f;
        auto decal = patch(1,
                           12,
                           {1.f, 1.f},
                           [&](float u, float v)
                           {
                               auto along =
                                   0.122f + 0.015f * (forward ? u : 1.f - u);
                               auto lift = 44.f * (v - 0.5f);
                               auto degrees = forward ? 270.f - lift : 90.f + lift;
                               return around(degrees, radius + 0.00012f, along);
                           });

        for (auto& vertex: decal.vertices)
            vertex.uv0.y = 1.f - vertex.uv0.y;

        builder.add("Markings", std::move(decal), markings, {}, lying);
    }

    auto wells = Primitive {};
    auto sliders = Primitive {};

    for (auto side: {90.f, 270.f})
    {
        append(wells,
               transformed(roundedBox({0.0036f, 0.007f, 0.001f}, 0.0005f, 2),
                           at(around(side, radius - 0.0007f, 0.112f), turnY(side))));
        append(sliders,
               transformed(roundedBox({0.0024f, 0.0024f, 0.0014f}, 0.0004f, 2),
                           at(around(side, radius - 0.0002f, 0.1135f), turnY(side))));
    }

    builder.add("SwitchWells", std::move(wells), finish.black, {}, lying);
    builder.add("Switches", std::move(sliders), finish.steel, {}, lying);

    // The clip: a sprung sleeve open at the top, on a neck with a thumb screw.
    auto mount = builder.group("Clip", {}, root);
    auto sleeve = lathe({{radius, -0.016f},
                         {radius + 0.0038f, -0.0185f, Corner::Auto, 0.001f},
                         {radius + 0.0038f, 0.0185f, Corner::Auto, 0.001f},
                         {radius, 0.016f}},
                        {.segments = 64,
                         .sweepDegrees = 286.f,
                         .startDegrees = 37.f,
                         .closed = true});
    auto clip = merged(
        {transformed(sleeve, at({0.f, above, 0.f}, turnX(-90.f) * turnY(180.f))),
         transformed(roundedBox({0.0125f, 0.02f, 0.021f}, 0.0025f),
                     at({0.f, 0.0125f, 0.f})),
         transformed(lathe({{0.f, -0.0095f},
                            {0.0115f, -0.0095f},
                            {0.0115f, 0.0095f},
                            {0.f, 0.0095f}},
                           {.segments = 40, .edge = 0.0014f}),
                     at({}, turnZ(90.f))),
         transformed(knurledKnob(0.0135f, 0.0095f, 16),
                     at({0.0095f, 0.f, 0.f}, turnZ(-90.f)))});
    auto plastic = Materials::mattePlastic(builder);
    plastic.normalScale = 0.3f;
    builder.add("ClipBody",
                std::move(clip),
                builder.material(plastic),
                {},
                mount);

    auto parts = finishParts(builder,
                             root,
                             body,
                             mount,
                             offset,
                             {.capsule = {0.f, 0.f, length - 0.002f},
                              .socket = {0.f, 0.f, 0.001f},
                              .depth = 0.002f});

    // Its cable leaves at the back.
    builder.getModel().nodes[parts.socket.index].local.rotation = turnX(90.f);
    parts.socketDirection = {0.f, 0.f, -1.f};
    return parts;
}

MicrophoneParts addMicrophone(StageBuilder& builder,
                              MicrophoneKind kind,
                              const MicrophoneOptions& options)
{
    if (kind == MicrophoneKind::Silver)
        return addSilverMicrophone(builder, options);
    if (kind == MicrophoneKind::Dark)
        return addDarkMicrophone(builder, options);

    return addPencilMicrophone(builder, options);
}
} // namespace Avenger::Props
