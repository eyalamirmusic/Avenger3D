#include "Film/Kit/Shapes/Shapes.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace nano;
using namespace Avenger;
using namespace Avenger::Shapes;

namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

bool isNear(float value, float expected, float share)
{
    return std::abs(value - expected) <= share * std::abs(expected);
}

bool isNear(const Vec3& a, const Vec3& b)
{
    return length(a - b) < 2e-4f;
}

bool hasBounds(const Primitive& mesh, const Vec3& low, const Vec3& high)
{
    return isNear(mesh.bounds.minimum, low) && isNear(mesh.bounds.maximum, high);
}

struct Corners
{
    const Vertex &a, &b, &c;
};

Corners cornersOf(const Primitive& mesh, int first)
{
    auto at = [&](int i) -> const Vertex&
    { return mesh.vertices[static_cast<int>(mesh.indices[first + i])]; };
    return {at(0), at(1), at(2)};
}

// No empty triangles, none that faces away from its normals, and normals and
// tangents of length 1 at right angles.
bool isSound(const Primitive& mesh)
{
    if (mesh.indices.empty() || mesh.indices.size() % 3 != 0)
        return false;

    for (const auto& vertex: mesh.vertices)
    {
        auto tangent = vertex.tangent.xyz();

        if (std::abs(length(vertex.normal) - 1.f) > 1e-3f
            || std::abs(length(tangent) - 1.f) > 1e-3f
            || std::abs(dot(vertex.normal, tangent)) > 1e-2f
            || std::abs(vertex.tangent.w) != 1.f)
            return false;
    }

    for (int i = 0; i < mesh.indices.size(); i += 3)
    {
        auto [a, b, c] = cornersOf(mesh, i);
        auto face = cross(b.position - a.position, c.position - a.position);

        if (length(face) < 1e-12f || dot(face, a.normal + b.normal + c.normal) < 0.f)
            return false;
    }

    return true;
}

// The sum of all faces' area vectors, which is nothing for a shut surface.
bool isShut(const Primitive& mesh)
{
    auto sum = Vec3 {};

    for (int i = 0; i < mesh.indices.size(); i += 3)
    {
        auto [a, b, c] = cornersOf(mesh, i);
        sum += cross(b.position - a.position, c.position - a.position);
    }

    return length(sum) < 1e-3f * areaOf(mesh);
}

bool isClosedSolid(const Primitive& mesh)
{
    return isSound(mesh) && isShut(mesh) && volumeOf(mesh) > 0.f;
}

// For convex shapes.
bool pointsOutwards(const Primitive& mesh)
{
    auto middle = Vec3 {};

    for (const auto& vertex: mesh.vertices)
        middle += vertex.position / static_cast<float>(mesh.vertices.size());

    for (const auto& vertex: mesh.vertices)
        if (dot(vertex.normal, vertex.position - middle) <= 0.f)
            return false;

    return true;
}

// The bitangent the renderer makes runs along increasing v, as on Core's boxes.
bool tangentsFollowUvs(const Primitive& mesh)
{
    for (int i = 0; i < mesh.indices.size(); i += 3)
    {
        auto [a, b, c] = cornersOf(mesh, i);
        auto e1 = b.position - a.position;
        auto e2 = c.position - a.position;
        auto uv1 = b.uv0 - a.uv0;
        auto uv2 = c.uv0 - a.uv0;
        auto area = uv1.x * uv2.y - uv2.x * uv1.y;

        if (std::abs(area) < 1e-9f)
            continue;

        auto u = (e1 * uv2.y - e2 * uv1.y) / area;
        auto v = (e2 * uv1.x - e1 * uv2.x) / area;
        auto bitangent = cross(a.normal, a.tangent.xyz()) * a.tangent.w;

        if (dot(u, a.tangent.xyz()) <= 0.f || dot(v, bitangent) <= 0.f)
            return false;
    }

    return true;
}

Vec2 uvSpanFacing(const Primitive& mesh, const Vec3& direction)
{
    auto low = Vec2 {1e9f, 1e9f};
    auto high = low * -1.f;

    for (const auto& vertex: mesh.vertices)
        if (dot(vertex.normal, direction) > 0.999f)
        {
            low = min(low, vertex.uv0);
            high = max(high, vertex.uv0);
        }

    return high - low;
}

Vector<Vec2> outlineL()
{
    return {{0.f, 0.f}, {2.f, 0.f}, {2.f, 1.f}, {1.f, 1.f}, {1.f, 3.f}, {0.f, 3.f}};
}

Vector<Vec2> guitarLike()
{
    return smoothOutline({{0.f, -0.2f},
                          {0.16f, -0.12f},
                          {0.1f, 0.02f},
                          {0.13f, 0.17f},
                          {0.04f, 0.09f},
                          {-0.04f, 0.09f},
                          {-0.13f, 0.2f},
                          {-0.1f, 0.02f},
                          {-0.16f, -0.12f}});
}

float outlineArea(const Vector<Vec2>& points)
{
    auto area = 0.f;

    for (int i = 0; i < points.size(); ++i)
    {
        const auto& a = points[i];
        const auto& b = points[(i + 1) % points.size()];
        area += 0.5f * (a.x * b.y - a.y * b.x);
    }

    return std::abs(area);
}
} // namespace

auto boxes = test("KitShapes/boxesAreSolid") = []
{
    auto size = Vec3 {0.6f, 0.4f, 0.3f};
    auto box = roundedBox(size, 0.05f, 8);
    auto core = Vec3 {0.5f, 0.3f, 0.2f};
    auto volume = core.x * core.y * core.z
                  + 2.f * 0.05f
                        * (core.x * core.y + core.y * core.z + core.x * core.z)
                  + pi * 0.05f * 0.05f * (core.x + core.y + core.z)
                  + 4.f / 3.f * pi * 0.05f * 0.05f * 0.05f;

    check(isClosedSolid(box));
    check(pointsOutwards(box));
    check(tangentsFollowUvs(box));
    check(isNear(volumeOf(box), volume, 0.005f));
    check(hasBounds(box, size * -0.5f, size * 0.5f));

    auto chamfered = chamferedBox(size, 0.02f);
    check(isClosedSolid(chamfered));
    check(pointsOutwards(chamfered));
    check(triangleCount(chamfered) == 44);
    check(hasBounds(chamfered, size * -0.5f, size * 0.5f));

    // Rounded all the way is a ball.
    auto round = roundedBox({0.2f, 0.2f, 0.2f}, 0.1f, 12);
    check(isClosedSolid(round));
    check(isNear(volumeOf(round), 4.f / 3.f * pi * 0.001f, 0.01f));
};

auto wedges = test("KitShapes/wedgeIsHighAtTheBack") = []
{
    auto plain = wedge({0.4f, 0.2f, 0.6f});
    check(isClosedSolid(plain));
    check(pointsOutwards(plain));
    check(isNear(volumeOf(plain), 0.024f, 0.001f));
    check(hasBounds(plain, {-0.2f, -0.1f, -0.3f}, {0.2f, 0.1f, 0.3f}));

    for (const auto& vertex: plain.vertices)
        if (vertex.position.y > 0.f)
            check(vertex.position.z < 0.f);
};

auto frames = test("KitShapes/frameHasAHole") = []
{
    auto plain = frame({1.f, 0.8f}, 0.1f, 0.05f, 0.f);
    check(isClosedSolid(plain));
    check(tangentsFollowUvs(plain));
    check(isNear(volumeOf(plain), (0.8f - 0.8f * 0.6f) * 0.05f, 0.001f));
    check(hasBounds(plain, {-0.5f, -0.4f, -0.025f}, {0.5f, 0.4f, 0.025f}));
    check(isClosedSolid(frame({1.f, 0.8f}, 0.1f, 0.05f, 0.01f)));
};

auto rounds = test("KitShapes/roundsAreSolid") = []
{
    auto limbs = capsule(0.1f, 0.5f, -1.f, 64);
    check(isClosedSolid(limbs));
    check(pointsOutwards(limbs));
    check(isNear(
        volumeOf(limbs), pi * 0.01f * 0.5f + 4.f / 3.f * pi * 0.001f, 0.01f));
    check(hasBounds(limbs, {-0.1f, -0.1f, -0.1f}, {0.1f, 0.6f, 0.1f}));

    auto tapered = capsule(0.1f, 0.4f, 0.05f);
    check(isClosedSolid(tapered));
    check(pointsOutwards(tapered));

    auto spike = cone(0.2f, 0.6f, {.segments = 96});
    check(isClosedSolid(spike));
    check(pointsOutwards(spike));
    check(isNear(volumeOf(spike), pi * 0.04f * 0.2f, 0.01f));

    auto bucket = frustum(0.2f, 0.1f, 0.3f, {.edge = 0.01f, .segments = 96});
    auto exact = pi * 0.1f * (0.04f + 0.02f + 0.01f);
    check(isClosedSolid(bucket));
    check(pointsOutwards(bucket));
    check(tangentsFollowUvs(bucket));
    check(isNear(volumeOf(bucket), exact, 0.02f));
    check(hasBounds(
        frustum(0.2f, 0.1f, 0.3f), {-0.2f, 0.f, -0.2f}, {0.2f, 0.3f, 0.2f}));

    auto pipe = tube(0.2f, 0.05f, 0.3f, {.segments = 96});
    check(isClosedSolid(pipe));
    check(isNear(volumeOf(pipe), pi * (0.04f - 0.0225f) * 0.3f, 0.01f));

    auto wheel = torus(0.3f, 0.05f, {.segments = 128, .around = 32});
    auto wholeVolume = 2.f * pi * pi * 0.3f * 0.0025f;
    check(isClosedSolid(wheel));
    check(tangentsFollowUvs(wheel));
    check(isNear(volumeOf(wheel), wholeVolume, 0.01f));

    auto bend = torus(
        0.3f,
        0.05f,
        {.sweepDegrees = 90.f, .startDegrees = 0.f, .segments = 128, .around = 32});
    check(isClosedSolid(bend));
    check(isNear(volumeOf(bend), wholeVolume / 4.f, 0.01f));
};

auto flats = test("KitShapes/flatRoundsFaceUp") = []
{
    for (const auto& mesh: {disc(0.5f, 128), ring(0.5f, 0.2f, 128)})
    {
        check(isSound(mesh));

        for (const auto& vertex: mesh.vertices)
            check(vertex.normal.y > 0.999f);
    }

    check(isNear(areaOf(disc(0.5f, 128)), pi * 0.25f, 0.01f));
    check(isNear(areaOf(ring(0.5f, 0.2f, 128)), pi * 0.21f, 0.01f));
};

auto lathes = test("KitShapes/latheTakesEitherDirection") = []
{
    auto profile =
        Vector<ProfilePoint> {{0.f, 0.f}, {0.2f, 0.f}, {0.2f, 0.3f}, {0.f, 0.3f}};
    auto reversed = Vector<ProfilePoint> {
        {0.f, 0.3f}, {0.2f, 0.3f}, {0.2f, 0.f}, {0.f, 0.f}};
    auto settings = LatheSettings {.segments = 96, .edge = 0.01f};

    check(isClosedSolid(lathe(profile, settings)));
    check(isClosedSolid(lathe(reversed, settings)));
    check(isNear(volumeOf(lathe(profile, settings)), pi * 0.012f, 0.01f));

    settings.sweepDegrees = 120.f;
    auto slice = lathe(profile, settings);
    check(isClosedSolid(slice));
    check(isNear(volumeOf(slice), pi * 0.004f, 0.01f));

    auto vase = lathe(smoothProfile({{0.f, 0.f},
                                     {0.1f, 0.02f},
                                     {0.06f, 0.15f},
                                     {0.09f, 0.28f},
                                     {0.f, 0.3f}}));
    check(isClosedSolid(vase));
};

auto latheFlags = test("KitShapes/latheCornersObeyTheirFlags") = []
{
    // Normals at the rim: apart when sharp, one when smooth.
    auto normalsAtRim = [](Corner corner)
    {
        auto mesh = lathe({{0.f, 0.f}, {0.2f, 0.f, corner}, {0.f, 0.2f}});
        auto lowest = 1.f;

        for (const auto& a: mesh.vertices)
            for (const auto& b: mesh.vertices)
                if (isNear(a.position, b.position) && a.position.x > 0.19f)
                    lowest = std::min(lowest, dot(a.normal, b.normal));

        return lowest;
    };

    check(normalsAtRim(Corner::Smooth) > 0.999f);
    check(normalsAtRim(Corner::Sharp) < 0.f);
};

auto sweeps = test("KitShapes/sweepIsSolid") = []
{
    auto straight = Vector<Vec3> {{0.f, 0.f, 0.f}, {0.f, 0.f, 1.f}};
    auto rod = sweep(straight,
                     0.05f,
                     {.startCap = Cap::Flat, .endCap = Cap::Flat, .around = 64});
    check(isClosedSolid(rod));
    check(tangentsFollowUvs(rod));
    check(isNear(volumeOf(rod), pi * 0.0025f, 0.01f));
    check(hasBounds(rod, {-0.05f, -0.05f, 0.f}, {0.05f, 0.05f, 1.f}));

    auto bevelled = sweep(straight,
                          0.05f,
                          {.startCap = Cap::Flat,
                           .endCap = Cap::Flat,
                           .capEdge = 0.01f,
                           .around = 64});
    check(isClosedSolid(bevelled));
    check(pointsOutwards(bevelled));
    check(hasBounds(bevelled, {-0.05f, -0.05f, 0.f}, {0.05f, 0.05f, 1.f}));

    auto round = sweep(straight, 0.05f, {.capSegments = 16, .around = 64});
    check(isClosedSolid(round));
    check(pointsOutwards(round));
    check(isNear(volumeOf(round), pi * 0.0025f + 4.f / 3.f * pi * 0.000125f, 0.01f));

    auto path = Vector<Vec3> {
        {0.f, 0.f, 0.f}, {0.2f, 0.3f, 0.f}, {0.5f, 0.2f, 0.3f}, {0.6f, 0.5f, 0.6f}};
    check(isClosedSolid(sweep(path, 0.03f, {.scales = {1.f, 1.5f, 0.8f, 0.4f}})));
    check(isClosedSolid(strap(path, 0.05f, 0.005f)));
    check(isClosedSolid(sweepSection(path, outlineL(), {.scales = {0.02f}})));

    auto loop = sweep({{0.3f, 0.f, 0.f},
                       {0.f, 0.1f, 0.3f},
                       {-0.3f, 0.f, 0.f},
                       {0.f, 0.1f, -0.3f}},
                      0.03f,
                      {.closed = true});
    check(isClosedSolid(loop));
};

auto sweepTwist = test("KitShapes/sweepDoesNotTwist") = []
{
    // Up, over, down and aside, through every direction where a fixed "up"
    // would flip over.
    auto path = Vector<Vec3> {{0.f, 0.f, 0.f},
                              {0.f, 0.5f, 0.f},
                              {0.3f, 0.9f, 0.f},
                              {0.6f, 0.5f, 0.1f},
                              {0.6f, 0.f, 0.1f},
                              {0.6f, -0.2f, 0.6f}};
    auto section = Vector<Vec2> {
        {-0.02f, -0.01f}, {0.02f, -0.01f}, {0.02f, 0.01f}, {-0.02f, 0.01f}};
    auto mesh = sweepSection(
        path, section, {.startCap = Cap::Open, .endCap = Cap::Open});
    check(isSound(mesh));

    // Each side is a grid of two columns, so every second vertex follows on.
    auto steepest = 1.f;
    auto perSide = mesh.vertices.size() / 4;

    for (int side = 0; side < 4; ++side)
        for (int i = 0; i + 2 < perSide; ++i)
            steepest = std::min(steepest,
                                dot(mesh.vertices[side * perSide + i].normal,
                                    mesh.vertices[side * perSide + i + 2].normal));

    check(steepest > 0.9f);
};

auto extrusions = test("KitShapes/extrudeFillsConcaveOutlines") = []
{
    check(isNear(areaOf(flatShape(outlineL())), 4.f, 0.0001f));

    auto guitar = guitarLike();
    check(isSound(flatShape(guitar)));
    check(isNear(areaOf(flatShape(guitar)), outlineArea(guitar), 0.0005f));

    auto reversed = guitar;
    std::reverse(reversed.begin(), reversed.end());

    for (const auto& outline: {guitar, reversed})
    {
        auto plain = extrude(outline, 0.04f);
        check(isClosedSolid(plain));
        check(tangentsFollowUvs(plain));
        check(isNear(volumeOf(plain), outlineArea(guitar) * 0.04f, 0.001f));

        auto rounded = extrude(outline, 0.04f, {.edge = 0.006f});
        check(isClosedSolid(rounded));
        check(volumeOf(rounded) < volumeOf(plain));
        check(volumeOf(rounded) > 0.93f * volumeOf(plain));
        check(isNear(rounded.bounds.minimum, plain.bounds.minimum));
        check(isNear(rounded.bounds.maximum, plain.bounds.maximum));
    }

    auto cut = extrude(outlineL(), 0.5f, {.edge = 0.05f, .edgeSegments = 1});
    check(isClosedSolid(cut));
    check(hasBounds(cut, {0.f, 0.f, -0.25f}, {2.f, 3.f, 0.25f}));
};

auto sheets = test("KitShapes/sheetsFollowTheirHeight") = []
{
    auto wave = [](float x, float z)
    { return 0.05f * std::sin(x * 6.f) * std::cos(z * 5.f); };

    auto cloth = sheet(1.f, 0.8f, wave);
    check(isSound(cloth));
    check(isNear(uvSpanFacing(sheet(1.f, 1.f, [](float, float) { return 0.f; }),
                              {0.f, 1.f, 0.f})
                     .x,
                 1.f,
                 0.001f));

    auto slab = sheet(1.f, 0.8f, wave, {.thickness = 0.02f});
    check(isClosedSolid(slab));
    check(isNear(volumeOf(slab), 0.016f, 0.001f));

    auto flat = sheet(1.f, 0.8f, wave, {.thickness = 0.1f, .flatBack = true});
    check(isClosedSolid(flat));
    check(isNear(flat.bounds.minimum.y, -0.1f, 0.001f));

    check(isClosedSolid(tuftedPanel(1.f, 0.5f)));
    check(isClosedSolid(cushion({0.6f, 0.15f, 0.5f})));
};

auto foams = test("KitShapes/foamIsSolidAndCheap") = []
{
    auto size = Vec2 {0.5f, 0.4f};
    auto points = pyramidFoam(size);
    check(isClosedSolid(points));
    check(tangentsFollowUvs(points));
    check(isNear(volumeOf(points), 0.2f * (0.015f + 0.04f / 3.f), 0.001f));
    check(hasBounds(points, {-0.25f, -0.2f, 0.f}, {0.25f, 0.2f, 0.055f}));
    check(isClosedSolid(pyramidFoam(size, {.tip = 0.15f})));

    auto ridges = wedgeFoam(size);
    check(isClosedSolid(ridges));
    check(isNear(volumeOf(ridges), 0.2f * (0.015f + 0.02f), 0.001f));
    check(isClosedSolid(wedgeFoam(size, {.tip = 0.15f})));

    auto wall = FoamSettings {.closed = false};
    check(triangleCount(pyramidFoam({3.f, 2.5f}, wall)) == 12000);
    check(triangleCount(wedgeFoam({3.f, 2.5f}, wall)) == 240);
};

auto blobs = test("KitShapes/blobsAreSolid") = []
{
    auto egg = blob({0.2f, 0.4f, 0.3f});
    check(isClosedSolid(egg));
    check(pointsOutwards(egg));
    check(isNear(volumeOf(egg), 4.f / 3.f * pi * 0.1f * 0.2f * 0.15f, 0.01f));
    check(hasBounds(egg, {-0.1f, -0.2f, -0.15f}, {0.1f, 0.2f, 0.15f}));

    auto boxy = blob({0.2f, 0.4f, 0.3f}, {.boxiness = 1.f, .boxinessAbove = 1.f});
    check(isClosedSolid(boxy));
    check(volumeOf(boxy) > 0.85f * 0.024f);
    check(isClosedSolid(blob({0.2f, 0.4f, 0.3f},
                             {.top = {0.5f, 0.7f},
                              .bottom = {1.2f, 1.f},
                              .lean = {0.f, 0.f, 0.05f}})));
};

auto blends = test("KitShapes/blendMeltsPartsTogether") = []
{
    auto settings = BlendSettings {.softness = 0.f, .cell = 0.01f};
    auto single = blend({ball({0.1f, 0.f, 0.f}, {0.2f, 0.2f, 0.2f})}, settings);
    check(isClosedSolid(single));
    check(isNear(volumeOf(single), 4.f / 3.f * pi * 0.008f, 0.01f));

    auto cones = blend({limb({0.f, 0.f, 0.f}, {0.f, 0.4f, 0.f}, 0.1f, 0.05f)}, settings);
    check(isClosedSolid(cones));
    check(isNear(volumeOf(cones), volumeOf(capsule(0.1f, 0.4f, 0.05f, 64)), 0.02f));

    auto apart = Vector<BlendPart> {ball({}, {0.1f, 0.1f, 0.1f}),
                                    ball({0.15f, 0.f, 0.f}, {0.1f, 0.1f, 0.1f})};
    auto plain = blend(apart, settings);
    settings.softness = 0.05f;
    auto melted = blend(apart, settings);
    check(isClosedSolid(melted));
    check(volumeOf(melted) > volumeOf(plain));

    apart.add(ball({0.f, 0.1f, 0.f}, {0.05f, 0.05f, 0.05f}).carved());
    auto carved = blend(apart, settings);
    check(isClosedSolid(carved));
    check(volumeOf(carved) < volumeOf(melted));
};
