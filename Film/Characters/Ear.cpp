#include "Film/Characters/Ear.h"

#include "Film/Characters/Head.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

// Around the ear's middle: 0 is up, 90 towards the back of the head, 180 down.
constexpr auto columns = 52;

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float apart(float a, float b)
{
    return std::remainder(a - b, 360.f);
}

// 1 between two angles, going out over `soft` degrees beyond them.
float within(float angle, float from, float to, float soft)
{
    auto off = std::abs(apart(angle, 0.5f * (from + to))) - 0.5f * (to - from);
    return smoothStep(soft, 0.f, off);
}

// From the middle to the edge.
float outline(float angle)
{
    constexpr auto edges = std::array {0.0315f, 0.0300f, 0.0268f, 0.0222f, 0.0196f, 0.0192f,
                                       0.0212f, 0.0290f, 0.0300f, 0.0190f, 0.0140f, 0.0128f,
                                       0.0128f, 0.0150f, 0.0205f, 0.0280f};
    constexpr auto count = static_cast<int>(edges.size());
    auto at = angle / 360.f * count;
    auto i = static_cast<int>(std::floor(at));
    auto t = at - static_cast<float>(i);
    auto edge = [&](int k) { return edges[static_cast<std::size_t>((k + 2 * count) % count)]; };
    auto a = edge(i - 1);
    auto b = edge(i);
    auto c = edge(i + 1);
    auto d = edge(i + 2);
    return b + 0.5f * t * (c - a + t * (2.f * a - 5.f * b + 4.f * c - d
                                       + t * (3.f * (b - c) + d - a)));
}

struct Spot
{
    float height = 0.f;
    float shade = 1.f;
};

// The front, at 0 to 1 of the way to the edge.
Spot frontAt(float angle, float r)
{
    auto result = Spot {.height = 0.0016f};
    auto& height = result.height;

    // The rolled rim, from the root in front over the top and down the back, and
    // the groove inside it.
    auto rim = within(angle, -62.f, 122.f, 38.f);
    auto roll = bell(r - 0.915f, 0.085f);
    height += 0.0050f * rim * roll;
    auto groove = rim * bell(r - 0.765f, 0.070f);
    height -= 0.0014f * groove;

    // The ridge along it, which forks at the top around a shallow hollow.
    auto ridge = within(angle, 48.f, 142.f, 26.f);
    auto fork = within(angle, -8.f, 40.f, 22.f);
    auto upper = 0.62f - 0.05f * std::cos((angle - 95.f) / 180.f * pi);
    height += 0.0052f * ridge * bell(r - upper, 0.125f);
    height += 0.0034f * fork * bell(r - 0.66f, 0.075f);
    height += 0.0038f * fork * bell(r - 0.40f, 0.085f);

    // The bowl, with the rim's root running into it.
    auto bowl = smoothStep(0.56f, 0.20f, r);
    height -= 0.0062f * bowl;
    height += 0.0042f * bell(apart(angle, 282.f) / 24.f, 1.f) * bell(r - 0.42f, 0.24f);

    // In front of the ear canal, and across from it above the lobe.
    height += 0.0060f * bell(apart(angle, 248.f) / 25.f, 1.f) * bell(r - 0.66f, 0.20f);
    height += 0.0044f * bell(apart(angle, 170.f) / 24.f, 1.f) * bell(r - 0.44f, 0.12f);

    // The lobe is full and soft.
    height += 0.0024f * within(angle, 160.f, 200.f, 24.f) * bell(r - 0.76f, 0.17f);

    // The edge turns away.
    height -= 0.0030f * smoothStep(0.93f, 1.f, r);

    auto canal = bell(apart(angle, 235.f) / 50.f, 1.f) * bell(r - 0.24f, 0.17f);
    auto dark = std::max({0.42f * bowl, 0.78f * canal, 0.30f * groove,
                          0.22f * fork * bell(r - 0.53f, 0.06f)});
    result.shade = 1.f - dark;
    return result;
}

struct Ring
{
    float r = 0.f;

    // Behind, at this depth; in front if 0.
    float back = 0.f;
};

constexpr auto rings = std::array {
    Ring {0.f},           Ring {0.13f},         Ring {0.24f},         Ring {0.33f},
    Ring {0.41f},         Ring {0.48f},         Ring {0.55f},         Ring {0.62f},
    Ring {0.69f},         Ring {0.76f},         Ring {0.82f},         Ring {0.87f},
    Ring {0.92f},         Ring {0.965f},        Ring {1.f},           Ring {0.985f, 0.0022f},
    Ring {0.92f, 0.0032f}, Ring {0.78f, 0.0034f}, Ring {0.60f, 0.0060f}, Ring {0.46f, 0.0120f}};
} // namespace

EACPModels::Primitive makeEar()
{
    constexpr auto stride = columns + 1;
    constexpr auto rows = static_cast<int>(rings.size());
    auto mesh = EACPModels::Primitive {};

    for (const auto& ring: rings)
        for (int column = 0; column < stride; ++column)
        {
            auto angle = 360.f * static_cast<float>(column % columns) / columns;
            auto edge = outline(angle) * ring.r;
            auto front = frontAt(angle, ring.r);
            auto vertex = EACPModels::Vertex {};
            auto isBehind = ring.back > 0.f;

            // The lobe leans forwards, below the rest.
            auto y = edge * std::cos(angle / 180.f * pi);
            auto z = -edge * std::sin(angle / 180.f * pi);
            z += 0.0045f * smoothStep(-0.010f, -0.030f, y);
            vertex.position = {isBehind ? -ring.back : front.height, 0.002f + y, z};
            vertex.uv0 = {z, y};
            auto shade = isBehind ? 1.f - 0.3f * smoothStep(0.8f, 0.5f, ring.r) : front.shade;
            auto warm = 1.f - 0.18f * (1.f - shade);
            vertex.colour = {shade, shade * warm, shade * warm, 1.f};
            mesh.vertices.add(vertex);
        }

    auto place = [&](int row, int column)
    { return mesh.vertices[row * stride + (column + columns) % columns].position; };

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < stride; ++column)
        {
            auto normal = Vec3 {1.f, 0.f, 0.f};

            if (row > 0)
            {
                auto across = place(row, column + 1) - place(row, column - 1);
                auto out = place(std::min(row + 1, rows - 1), column) - place(row - 1, column);
                normal = normalize(cross(across * 1e3f, out * 1e3f));
            }

            mesh.vertices[row * stride + column].normal = normal;
        }

    for (int row = 0; row + 1 < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto low = static_cast<std::uint32_t>(row * stride + column);
            auto high = low + static_cast<std::uint32_t>(stride);

            if (row > 0)
                for (auto index: {low, low + 1, high + 1})
                    mesh.indices.add(index);

            for (auto index: {low, high + 1, high})
                mesh.indices.add(index);
        }

    return Shapes::withTangents(std::move(mesh));
}
} // namespace Avenger::Characters
