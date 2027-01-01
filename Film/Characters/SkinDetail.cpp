#include "Film/Characters/SkinDetail.h"

#include "Film/Characters/CageSurface.h"
#include "Film/Characters/HeadStyles.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Materials/Noise.h"

#include <algorithm>
#include <cmath>

namespace Avenger::Characters
{
namespace
{
using Noise::cellsOf;

// What the noise covers, in metres: once round the head, and from under the jaw
// to the crown.
constexpr auto skinSize = Vec2 {0.534f, 0.36f};

constexpr auto white = Vec3 {1.f, 1.f, 1.f};

float unit(float value)
{
    return std::clamp(value, 0.f, 1.f);
}

Vec3 stained(const Vec3& colour, const Vec3& stain, float amount)
{
    return colour * lerp(white, stain, unit(amount));
}

// A point of the face: x and height as in SkinSpot, the rest worked out once.
struct Where
{
    float x = 0.f;
    float ax = 0.f;
    float h = 0.f;

    // From the middle of the eye, and from where the lips meet.
    float eyeX = 0.f;
    float eyeY = 0.f;
    float lipY = 0.f;

    // 0 to 1: before the ears and above the jaw's edge.
    float front = 0.f;

    // For the noise, 0 to 1.
    Vec2 uv;
};

// Slow noise that several parts share, so that a patch that is redder is also
// the one that shines less.
struct Patches
{
    float broad = 0.f;
    float middling = 0.f;
    float small = 0.f;
};

struct Regions
{
    float nose = 0.f;
    float cheeks = 0.f;
    float forehead = 0.f;
    float chin = 0.f;
    float eyes = 0.f;
};

Regions regionsAt(const Where& at)
{
    auto regions = Regions {};
    auto wings = bell(at.ax - 0.016f, 0.006f) * bell(at.h - 0.024f, 0.009f);
    auto tip = bell(at.ax, 0.013f) * bell(at.h - 0.027f, 0.012f);
    auto ridge = bell(at.ax, 0.009f) * smoothStep(0.024f, 0.032f, at.h)
                 * smoothStep(0.066f, 0.050f, at.h);
    regions.nose = at.front * std::max({wings, tip, 0.75f * ridge});
    regions.cheeks = at.front * bell(at.ax - 0.041f, 0.020f) * bell(at.h - 0.028f, 0.020f);
    regions.forehead = at.front * bell(at.ax, 0.048f) * smoothStep(0.080f, 0.098f, at.h);
    regions.chin = at.front * bell(at.ax, 0.018f) * bell(at.h + 0.033f, 0.012f);
    regions.eyes = at.front * bell(at.eyeX, 0.024f) * bell(at.eyeY, 0.016f);
    return regions;
}

// Spots of the footage first: under the glasses beside the nose, then over the
// cheeks. Radius and strength differ from one to the next.
struct Mole
{
    float x, height, radius, strength;
};

constexpr Mole moles[] = {{0.0205f, 0.0355f, 0.00055f, 0.7f},
                          {0.0400f, 0.0065f, 0.00080f, 0.8f},
                          {0.0500f, 0.0020f, 0.00060f, 0.6f},
                          {0.0452f, -0.0005f, 0.00070f, 0.5f},
                          {0.0560f, 0.0105f, 0.00060f, 0.6f},
                          {0.0600f, 0.0300f, 0.00085f, 0.6f},
                          {0.0452f, 0.0215f, 0.00050f, 0.45f},
                          {0.0530f, 0.0195f, 0.00070f, 0.4f},
                          {-0.0200f, 0.0345f, 0.00060f, 0.6f},
                          {-0.0360f, 0.0045f, 0.00065f, 0.7f},
                          {-0.0405f, 0.0185f, 0.00055f, 0.5f},
                          {-0.0462f, 0.0360f, 0.00060f, 0.6f},
                          {-0.0560f, 0.0070f, 0.00080f, 0.5f},
                          {-0.0310f, -0.0230f, 0.00055f, 0.5f},
                          {0.0120f, 0.0960f, 0.00055f, 0.5f},
                          {-0.0270f, 0.1020f, 0.00050f, 0.4f}};

// How dark a mole is here, soft at its uneven edge.
float moleAt(const Where& at)
{
    auto edge = 1.f + 0.35f * Noise::gradient(at.uv, cellsOf(skinSize, 0.0012f), 201);
    auto dark = 0.f;

    for (const auto& mole: moles)
    {
        auto far = std::hypot(at.x - mole.x, at.h - mole.height);

        if (far < 3.f * mole.radius)
            dark = std::max(dark, mole.strength * bell(far * edge, mole.radius));
    }

    return dark * at.front;
}

// Freckles and marks too small to place one by one.
float specksAt(const Where& at, float spacing, float share, std::uint32_t seed)
{
    auto cell = Noise::cellular(at.uv, cellsOf(skinSize, spacing), seed);

    if (cell.id > share)
        return 0.f;

    auto size = 0.05f + 0.07f * cell.id / share;
    return bell(cell.nearest, size) * (0.4f + 0.6f * cell.id / share);
}

// The shade of the beard, without the edge that beardCover() has: read all
// round, further than its own edges are wide.
float beardAt(const HeadSurface& surface,
              const HeadOptions& options,
              const Where& at,
              const SkinSpot& spot,
              const Patches& patches)
{
    auto turn = std::abs(spot.azimuth);

    if (spot.under > 1.2f || turn > 104.f)
        return 0.f;

    auto sum = 0.f;
    auto x = at.x + 0.004f * patches.middling;
    auto h = at.h + 0.004f + 0.006f * patches.broad;

    for (auto across: {-0.010f, -0.0035f, 0.0035f, 0.010f})
        for (auto up: {-0.010f, -0.0035f, 0.0035f, 0.010f})
            sum += beardCover(options.facialHair, surface, x + across, h + up);

    // The moustache is narrower than that.
    auto own = beardCover(options.facialHair, surface, at.x, at.h);
    auto nearLips = bell(at.ax, 0.026f) * bell(at.h - 0.006f, 0.014f);
    auto soft = sum / 16.f + (own - sum / 16.f) * 0.6f * nearLips;
    return soft * smoothStep(1.2f, 0.4f, spot.under) * smoothStep(104.f, 74.f, turn);
}

void paintBlood(SkinDetail& skin, const Where& at, const Regions& regions, const Patches& patches)
{
    auto& colour = skin.colour;
    auto lively = 1.f + 0.7f * patches.middling + 0.5f * patches.small;

    // All of a face is warmer than the skin of the neck, the forehead yellower.
    colour = stained(colour, {0.96f, 0.90f, 0.82f}, 0.75f * at.front);
    colour = stained(colour, {1.02f, 1.00f, 0.90f}, 0.6f * regions.forehead);

    colour = colour
             * (white + Vec3 {-0.07f, -0.17f, -0.20f} * patches.broad
                + Vec3 {-0.05f, -0.15f, -0.17f} * patches.middling
                + Vec3 {-0.04f, -0.11f, -0.12f} * patches.small);

    auto red = 0.46f * regions.nose + 0.42f * regions.cheeks + 0.35f * regions.chin
               + 0.25f * bell(at.ax, 0.010f) * bell(at.h - 0.082f, 0.010f) * at.front;
    colour = stained(colour, {1.03f, 0.70f, 0.64f}, red * lively);

    // Fine vessels at the wings of the nose and on the cheeks.
    auto bent = Noise::warp(at.uv, {0.004f, 0.006f}, cellsOf(skinSize, 0.006f), 2, 202);
    auto vessel = std::abs(Noise::gradient(bent, cellsOf(skinSize, 0.0045f), 203));
    auto shown = smoothStep(0.05f, 0.4f, Noise::gradient(at.uv, cellsOf(skinSize, 0.009f), 204));
    colour = stained(colour,
                     {0.98f, 0.62f, 0.60f},
                     0.40f * smoothStep(0.06f, 0.f, vessel) * shown
                         * (regions.nose + 0.7f * regions.cheeks));
}

void paintEyes(SkinDetail& skin, const HeadOptions& options, const Where& at, const Patches& patches)
{
    auto& colour = skin.colour;
    auto x = at.eyeX;
    auto y = at.eyeY;

    // Thin skin: the lids red-brown, the hollow below them bluish.
    colour = stained(colour, {0.78f, 0.62f, 0.60f}, 0.8f * at.front * bell(x, 0.018f) * bell(y - 0.004f, 0.009f));
    auto hollow = bell(x + 0.004f, 0.017f) * bell(y + 0.0135f - 4.f * x * x, 0.0070f)
                  + 0.8f * bell(x + 0.015f, 0.007f) * bell(y + 0.009f, 0.009f);
    colour = stained(colour, {0.66f, 0.61f, 0.70f}, at.front * hollow * (0.72f + 0.25f * patches.small));

    // Shadow in the socket: from the brow down to the lid, deepest beside the
    // nose, thinner below the eye and at the temple, and soft all round.
    auto under = bell(x + 0.002f, 0.024f) * smoothStep(0.021f, 0.007f, y) * smoothStep(-0.006f, 0.002f, y);
    auto inner = bell(x + 0.0165f, 0.0080f) * bell(y - 0.0030f, 0.0115f);
    auto below = 0.55f * bell(x + 0.003f, 0.018f) * bell(y + 0.0070f, 0.0075f);
    auto outer = 0.45f * bell(x - 0.0175f, 0.0080f) * bell(y, 0.0085f);
    auto light = (1.f - 0.85f * under) * (1.f - 0.82f * inner) * (1.f - below) * (1.f - outer);
    auto depth = options.deepEyes * (1.f - light) * at.front;
    colour = stained(colour, {0.32f, 0.23f, 0.21f}, depth);
    skin.occlusion *= 1.f - 0.55f * depth;

    // The lids' edges are wet.
    if (std::abs(x) < 0.0145f && at.front > 0.f)
    {
        auto rim = smoothStep(0.0014f, 0.0004f, std::abs(y));
        colour = stained(colour, y > 0.f ? Vec3 {0.30f, 0.24f, 0.22f} : Vec3 {0.85f, 0.55f, 0.50f}, rim);
        skin.wetness = std::max(skin.wetness, 0.6f * rim);
    }
}

// The light that nose and lips keep out, which the renderer's own shade is too
// coarse for.
void paintHollows(SkinDetail& skin, const Where& at)
{
    auto underNose = bell(at.ax, 0.015f) * bell(at.h - 0.0145f, 0.0050f);
    auto besideNose = bell(at.ax - 0.0225f - 0.25f * std::max(0.f, 0.026f - at.h), 0.0040f)
                      * smoothStep(0.006f, 0.018f, at.h) * smoothStep(0.038f, 0.028f, at.h);
    auto underLip = bell(at.ax, 0.016f) * bell(at.h + 0.0190f, 0.0040f);
    auto shade = at.front * std::max({0.65f * underNose, 0.50f * besideNose, 0.38f * underLip});
    skin.colour = stained(skin.colour, {0.52f, 0.36f, 0.32f}, shade);
    skin.occlusion *= 1.f - 0.6f * shade;
}

float paintLips(SkinDetail& skin,
                const HeadSurface& surface,
                const HeadOptions& options,
                const Where& at)
{
    auto d = at.lipY;
    auto half = surface.mouthHalfWidth();

    if (std::abs(d) > 0.03f || at.ax > half + 0.012f || at.front <= 0.f)
        return 0.f;

    auto lip = std::abs(surface.lipHeight(at.x, d >= 0.f));
    auto isLip = 0.f;

    if (lip > 1e-4f)
    {
        // A soft edge, and not quite even.
        auto wander = 0.0004f * Noise::gradient(at.uv, cellsOf(skinSize, 0.003f), 205);
        isLip = smoothStep(-0.0011f, 0.0009f, lip - std::abs(d) + wander)
                * smoothStep(half, half - 0.004f, at.ax);

        auto streaks = Noise::fractal(at.uv, cellsOf(skinSize, Vec2 {0.0013f, 0.012f}), 2, 206);
        auto blots = Noise::fractal(at.uv, cellsOf(skinSize, 0.005f), 2, 207);
        auto red = options.skinTone * Vec3 {0.82f, 0.45f, 0.50f}
                   * (1.f + 0.20f * streaks + 0.18f * blots);
        red = red * (0.55f + 0.45f * smoothStep(0.f, 0.0030f, std::abs(d)));
        skin.colour = lerp(skin.colour, red, 0.9f * options.lipRed * isLip);

        auto lines = Noise::fractal(Noise::warp(at.uv, {0.0012f, 0.f}, cellsOf(skinSize, 0.004f), 2, 208),
                                    cellsOf(skinSize, Vec2 {0.0016f, 0.018f}),
                                    2,
                                    209);
        auto groove = smoothStep(0.22f, 0.f, std::abs(lines)) * isLip;
        skin.height -= 0.00010f * groove;
        skin.colour = stained(skin.colour, {0.80f, 0.70f, 0.70f}, 0.6f * groove);
        skin.occlusion *= 1.f - 0.25f * groove;
        skin.roughness += (0.40f + 0.12f * blots + 0.10f * groove - skin.roughness) * isLip;
        skin.wetness = std::max(skin.wetness, isLip * (0.26f + 0.2f * blots));
    }

    auto corner = bell(at.ax - half + 0.001f, 0.0042f) * bell(d, 0.0018f);
    skin.colour = stained(skin.colour, {0.40f, 0.26f, 0.25f}, corner * at.front);
    return isLip;
}

// A line in the skin: `far` from it, this wide and deep.
float grooveAt(float far, float width, float depth)
{
    return -depth * bell(far, width);
}

// The lines of a young face, all faint: lids, under the eyes, between the
// brows, over the forehead and beside the mouth.
float creasesAt(const Where& at, const Patches& patches)
{
    auto x = at.eyeX;
    auto y = at.eyeY;
    auto wander = 0.0012f * patches.small + 0.0010f * patches.middling;
    auto alongLid = smoothStep(0.021f, 0.012f, std::abs(x));
    auto arch = 7.f * x * x;
    auto height = 0.f;

    height += alongLid * grooveAt(y - 0.0068f + arch + 0.3f * wander, 0.00065f, 0.00022f);
    height += alongLid * grooveAt(y - 0.0090f + arch + 0.6f * wander, 0.00055f, 0.00007f);

    for (auto [below, depth]: {Vec2 {0.0052f, 0.00008f}, Vec2 {0.0088f, 0.00010f}, Vec2 {0.0140f, 0.00012f}})
        height += alongLid * smoothStep(0.012f, -0.006f, x)
                  * grooveAt(y + below - arch + wander, 0.0006f, depth);

    // From the eyes' outer corners.
    auto outside = smoothStep(0.0175f, 0.0210f, x) * smoothStep(0.034f, 0.024f, x);

    for (auto slope: {-0.45f, 0.05f, 0.5f})
        height += outside * grooveAt(y - slope * (x - 0.012f) + wander, 0.0006f, 0.00006f);

    auto between = smoothStep(0.070f, 0.077f, at.h) * smoothStep(0.097f, 0.086f, at.h);
    height += between * grooveAt(at.ax - 0.0068f + wander, 0.0008f, 0.00014f);

    auto broad = smoothStep(0.045f, 0.025f, at.ax) * (0.6f + 0.6f * patches.middling);

    for (auto line: {0.0980f, 0.1055f})
        height += broad * grooveAt(at.h - line + 2.f * wander, 0.0010f, 0.00007f);

    // From the nose past the mouth, and at its corners.
    auto fold = 0.0215f + 0.42f * (0.0240f - at.h);
    auto beside = smoothStep(-0.016f, 0.002f, at.h) * smoothStep(0.030f, 0.022f, at.h);
    height += beside * grooveAt(at.ax - fold + wander, 0.0011f, 0.00016f);
    height += 0.6f * beside * grooveAt(at.ax - fold - 0.0035f - wander, 0.0008f, 0.00008f);
    height += smoothStep(-0.003f, -0.007f, at.lipY) * smoothStep(-0.017f, -0.010f, at.lipY)
              * grooveAt(at.ax - 0.0275f - 0.15f * at.lipY + wander, 0.0009f, 0.00010f);
    return height * at.front;
}

// Pores and the net of fine lines between them, by region.
void addGrain(SkinDetail& skin, const Where& at, const Regions& regions, float isLip)
{
    auto bent = Noise::warp(at.uv, {0.0018f, 0.0025f}, cellsOf(skinSize, 0.006f), 2, 210);
    auto open = unit(0.45f + 0.75f * regions.nose + 0.65f * regions.cheeks + 0.3f * regions.forehead
                     + 0.45f * regions.chin - 0.75f * regions.eyes);
    auto cells = Noise::cellular(bent, cellsOf(skinSize, 0.00115f), 211);
    auto net = Noise::cellular(bent, cellsOf(skinSize, 0.0027f), 212);
    auto radius = (0.15f + 0.13f * cells.id) * (0.8f + 0.5f * open);
    auto pore = smoothStep(radius, 0.25f * radius, cells.nearest) * open * (0.4f + 0.6f * cells.id);
    auto lines = 0.6f * smoothStep(0.18f, 0.f, cells.border())
                 + 0.4f * smoothStep(0.10f, 0.f, net.border());
    auto lumps = Noise::fractal(at.uv, cellsOf(skinSize, 0.0035f), 3, 213, 0.6f);
    auto swells = Noise::fractal(at.uv, cellsOf(skinSize, 0.010f), 2, 214);
    auto bare = 1.f - isLip;

    skin.height += bare
                   * (-0.000060f * pore - 0.000013f * lines + 0.000060f * lumps * (0.5f + 0.5f * open)
                      + 0.00016f * swells);
    skin.occlusion *= 1.f - 0.35f * pore * bare;
    skin.roughness += bare * (0.12f * pore + 0.05f * lines);
    skin.colour = stained(skin.colour, {0.80f, 0.68f, 0.64f}, 0.38f * pore * bare);
}

// Oil lies in patches, thickest on the nose and forehead.
float oilAt(const Regions& regions, const Where& at, const Patches& patches)
{
    auto highCheek = at.front * bell(at.ax - 0.037f, 0.016f) * bell(at.h - 0.041f, 0.011f);
    auto oil = std::max({regions.nose, 0.8f * regions.forehead, 0.85f * highCheek,
                         0.7f * regions.chin, 0.5f * regions.cheeks});
    return oil * unit(0.75f + 0.9f * patches.middling + 0.6f * patches.small);
}

void addHair(SkinDetail& skin,
             const HeadOptions& options,
             const Where& at,
             const SkinSpot& spot,
             const Patches& patches,
             float beard)
{
    auto& colour = skin.colour;

    // Hairs under the skin make it grey-green; the stubs differ in darkness, and
    // thin out where the shade does.
    colour = stained(colour, {0.42f, 0.50f, 0.51f}, 1.1f * beard * (1.f + 0.2f * patches.small));
    auto stub = Noise::cellular(at.uv, cellsOf(skinSize, 0.00070f), 215);
    auto thick = 1.7f * std::max(0.f, beard - 0.08f);
    auto dot = smoothStep(0.45f, 0.05f, stub.nearest)
               * smoothStep(1.f - thick, 1.35f - thick, stub.id) * unit(2.f * thick);
    colour = lerp(colour, options.beardColour, 0.50f * dot);
    skin.height += 0.000035f * dot;

    auto brow = browCover(at.ax, at.h, options.browWeight, options.shape.lowBrows) * at.front;
    colour = lerp(colour,
                  options.browColour,
                  (0.62f + 0.24f * options.shape.lowBrows) * (1.f - 0.6f * options.sparseBrows) * brow);

    auto scalp = spot.under > 0.f ? 0.f : scalpCover(options.hair, spot);
    colour = lerp(colour, options.hairColour * 1.3f, scalp);
}

// Round where the ears grow. Their own mesh reads its paint from one point of
// this, which has to be plain.
float earShare(const SkinSpot& spot)
{
    return bell(std::abs(spot.azimuth) - 96.f, 9.f) * bell(spot.height - 0.040f, 0.016f)
           * (spot.under > 0.f ? 0.f : 1.f);
}

Where whereAt(const HeadSurface& surface, const SkinSpot& spot, const Vec3& place)
{
    auto at = Where {};
    at.x = place.x;
    at.ax = std::abs(place.x);
    at.h = spot.height;
    at.eyeX = at.ax - surface.eyeCentre(0).x;
    at.eyeY = at.h - HeadSurface::eyeLine;
    at.lipY = at.h - HeadSurface::mouthLine;
    at.front = smoothStep(100.f, 62.f, std::abs(spot.azimuth)) * smoothStep(0.35f, 0.f, spot.under);
    at.uv = {spot.azimuth / 360.f + 0.5f, (at.h - 0.05f * spot.under + 0.16f) / skinSize.y};
    return at;
}

// Heights and places in a grid, to normals: a texel's size differs from one
// part of the head to the next.
ColourImage normalsOf(const FloatImage& heights, const Grid<Vec3>& places, int step)
{
    auto size = heights.width;
    auto normals = ColourImage {size, size};

    auto drawRow = [&](int y)
    {
        auto above = std::min(y + 1, size - 1);
        auto below = std::max(y - 1, 0);
        auto cellY = std::min(y / step, places.height - 2);

        for (int x = 0; x < size; ++x)
        {
            auto cellX = std::min(x / step, places.width - 2);
            auto here = places.at(cellX, cellY);
            auto texel = [step](const Vec3& edge)
            { return std::max(length(edge) / static_cast<float>(step), 0.00004f); };
            auto wide = texel(places.at(cellX + 1, cellY) - here);
            auto high = texel(places.at(cellX, cellY + 1) - here);
            auto right = heights.at((x + 1) % size, y);
            auto left = heights.at((x + size - 1) % size, y);
            auto slopeX = std::clamp((right - left) / (2.f * wide), -0.6f, 0.6f);
            auto slopeY =
                std::clamp((heights.at(x, above) - heights.at(x, below)) / (2.f * high), -0.6f, 0.6f);
            normals.at(x, y) = normalize(Vec3 {-slopeX, -slopeY, 1.f});
        }
    };
    forEachRow(size, drawRow);
    return normals;
}
} // namespace

SkinDetail skinDetailAt(const HeadSurface& surface,
                        const HeadOptions& options,
                        const SkinSpot& spot,
                        const Vec3& place)
{
    auto at = whereAt(surface, spot, place);
    auto regions = regionsAt(at);
    auto patches = Patches {Noise::fractal(at.uv, cellsOf(skinSize, 0.038f), 3, 221),
                            Noise::fractal(at.uv, cellsOf(skinSize, 0.013f), 3, 222, 0.6f),
                            Noise::fractal(at.uv, cellsOf(skinSize, 0.0045f), 3, 223, 0.65f)};
    auto beard = beardAt(surface, options, at, spot, patches);

    auto skin = SkinDetail {options.skinTone};
    auto oil = oilAt(regions, at, patches);
    skin.roughness = 0.56f - 0.22f * oil + 0.06f * patches.small + 0.05f * beard;
    skin.wetness = 0.48f * oil * (1.f + 0.8f * patches.small);
    skin.height = creasesAt(at, patches);
    skin.through = 0.10f * at.front * bell(at.ax - 0.0165f, 0.0035f) * bell(at.h - 0.0215f, 0.0045f);

    paintBlood(skin, at, regions, patches);
    paintEyes(skin, options, at, patches);
    paintHollows(skin, at);

    auto freckles = specksAt(at, 0.0050f, 0.30f, 216) * at.front * (1.f - regions.eyes);
    skin.colour = stained(skin.colour, {0.62f, 0.46f, 0.40f}, 0.40f * freckles);
    auto blemishes = specksAt(at, 0.0170f, 0.28f, 217) * at.front * (1.f - regions.eyes);
    skin.colour = stained(skin.colour, {0.94f, 0.58f, 0.54f}, 0.50f * blemishes);
    skin.height += 0.00004f * blemishes;

    auto isLip = paintLips(skin, surface, options, at);
    addGrain(skin, at, regions, isLip);
    addHair(skin, options, at, spot, patches, beard * (1.f - isLip));

    if (options.cheekMoles)
    {
        auto mole = moleAt(at);
        skin.colour = stained(skin.colour, {0.26f, 0.17f, 0.14f}, mole);
        skin.height += 0.00006f * mole;
    }

    auto ear = earShare(spot);
    auto earColour = options.skinTone * Vec3 {0.98f, 0.82f, 0.77f};
    skin.colour = lerp(skin.colour, earColour, ear);
    skin.height *= 1.f - ear;
    skin.occlusion += (1.f - skin.occlusion) * ear;
    skin.roughness += (0.50f - skin.roughness) * ear;
    skin.through = std::max(skin.through, 0.09f * ear);

    // Where it goes into the neck it has the neck's plain tone, unless hair
    // grows there.
    auto scalp = spot.under > 0.f ? 0.f : scalpCover(options.hair, spot);
    skin.colour = lerp(skin.colour, options.skinTone, CageSurface::neckShare(place) * (1.f - scalp));
    skin.colour = max(skin.colour, Vec3 {0.004f, 0.003f, 0.003f});
    skin.wetness = unit(skin.wetness);
    return skin;
}

MaterialHandle addDetailedSkin(StageBuilder& builder,
                               const HeadSurface& surface,
                               const HeadOptions& options,
                               const std::function<SkinSpot(const Vec2&)>& spotAt)
{
    constexpr auto size = 2048;
    constexpr auto step = 4;
    constexpr auto coarse = size / step;

    // Asking the cage for a point is the slow part, and places change slowly.
    auto places = Grid<Vec3> {coarse + 1, coarse + 1};
    forEachRow(coarse + 1,
               [&](int row)
               {
                   for (int x = 0; x <= coarse; ++x)
                       places.at(x, row) = surface.point(
                           spotAt({static_cast<float>(x) / coarse, static_cast<float>(row) / coarse}));
               });

    auto placeAt = [&](const Vec2& uv)
    {
        auto x = uv.x * coarse;
        auto y = uv.y * coarse;
        auto column = std::min(static_cast<int>(x), coarse - 1);
        auto row = std::min(static_cast<int>(y), coarse - 1);
        auto across = x - static_cast<float>(column);
        auto lower = lerp(places.at(column, row), places.at(column + 1, row), across);
        auto upper = lerp(places.at(column, row + 1), places.at(column + 1, row + 1), across);
        return lerp(lower, upper, y - static_cast<float>(row));
    };

    auto colours = ColourImage {size, size};
    auto heights = FloatImage {size, size};
    auto roughness = FloatImage {size / 2, size / 2};
    auto occlusion = FloatImage {size / 2, size / 2};
    auto wetness = FloatImage {coarse, coarse};
    auto through = FloatImage {coarse, coarse};
    forEachRow(size,
               [&](int row)
               {
                   for (int x = 0; x < size; ++x)
                   {
                       auto uv = Vec2 {(static_cast<float>(x) + 0.5f) / size,
                                       (static_cast<float>(row) + 0.5f) / size};
                       auto skin = skinDetailAt(surface, options, spotAt(uv), placeAt(uv));
                       colours.at(x, row) = skin.colour;
                       heights.at(x, row) = skin.height;

                       if (row % 2 == 0 && x % 2 == 0)
                       {
                           roughness.at(x / 2, row / 2) = std::clamp(skin.roughness, 0.25f, 1.f);
                           occlusion.at(x / 2, row / 2) = unit(skin.occlusion);
                       }

                       if (row % step == 0 && x % step == 0)
                       {
                           wetness.at(x / step, row / step) = skin.wetness;
                           through.at(x / step, row / step) = unit(skin.through);
                       }
                   }
               });

    auto sampler = EACPModels::Sampler {};
    sampler.wrapS = EACPModels::Wrap::Repeat;
    sampler.wrapT = EACPModels::Wrap::ClampToEdge;

    auto slotOf = [&](ImageData image, bool srgb)
    {
        auto slot = builder.texture(std::move(image), srgb, sampler);
        slot.texCoord = 1;
        return slot;
    };

    auto material = Materials::plainSkin(options.skinTone);
    material.name = options.name + "Skin";
    material.baseColourFactor = {1.f, 1.f, 1.f, 1.f};
    material.baseColourTexture = slotOf(packColour(colours, options.name + "-paint"), true);
    material.normalTexture =
        slotOf(packNormals(normalsOf(heights, places, step), options.name + "-relief"), false);

    auto noMetal = FloatImage {size / 2, size / 2, 0.f};
    material.metallicRoughnessTexture =
        slotOf(packSurface(occlusion, roughness, noMetal, options.name + "-surface"), false);
    material.occlusionTexture = material.metallicRoughnessTexture;
    material.roughnessFactor = 1.f;
    material.metallicFactor = 1.f;

    // One small picture for both: the coat reads red, the light from behind
    // alpha.
    auto flat = FloatImage {coarse, coarse, 0.f};
    auto wet = packSurface(wetness, flat, flat, options.name + "-wet");

    for (int i = 0; i < through.texels.size(); ++i)
        wet.rgba[4 * i + 3] = static_cast<std::uint8_t>(std::lround(255.f * through.texels[i]));

    auto coat = EACPModels::ClearcoatLayer {.factor = 1.f, .roughnessFactor = 0.33f};
    coat.texture = slotOf(std::move(wet), false);
    material.clearcoat = coat;

    auto behind = EACPModels::DiffuseTransmissionLayer {};
    behind.factor = 1.f;
    behind.texture = coat.texture;
    behind.colourFactor = {0.75f, 0.16f, 0.07f};
    material.diffuseTransmission = behind;
    return builder.material(std::move(material));
}
} // namespace Avenger::Characters
