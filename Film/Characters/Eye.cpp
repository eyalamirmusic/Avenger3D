#include "Film/Characters/Eye.h"

#include "Film/Kit/Materials/Noise.h"
#include "Film/Kit/Materials/SurfaceTextures.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <array>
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

// Degrees from the middle of the pupil, seen from the eye's centre.
constexpr auto irisEdge = 26.5f;
constexpr auto pupilEdge = 9.5f;
constexpr auto whiteEnd = 105.f;

// How much further in the white lies away from the cornea, in metres.
constexpr auto whiteSink = 0.0008f;

constexpr auto segments = 32;

// The picture's middle is the pupil's. The iris gets more of it than its size.
float pictureRadius(float degrees)
{
    return 0.5f * std::pow(std::clamp(degrees / whiteEnd, 0.f, 1.f), 0.7f);
}

float degreesAt(float radius)
{
    return whiteEnd * std::pow(2.f * radius, 1.f / 0.7f);
}

Vec3 irisColour(const Vec3& colour, float degrees, float round)
{
    auto share = (degrees - pupilEdge) / (irisEdge - pupilEdge);

    // Threads from the pupil outwards, in two rings that meet in a ruff.
    auto fibres = Noise::fractal({round, 0.5f * share}, {70, 3}, 3, 5, 0.6f);
    auto threads = 1.f - 2.f * std::abs(fibres);
    auto broad = Noise::fractal({round, 0.5f * share}, {13, 3}, 2, 6);
    auto ruffAt = 0.30f + 0.06f * Noise::gradient({round, 0.f}, {17, 1}, 7);
    auto ruff = bell(share - ruffAt, 0.07f);
    auto light = 0.55f + 1.1f * threads * threads + 0.7f * broad + 0.7f * ruff;
    light *= 1.f - 0.80f * smoothStep(0.70f, 1.f, share);
    light *= 0.45f + 0.55f * smoothStep(0.f, 0.14f, share);

    // Warmer inside the ruff.
    auto warm = lerp(Vec3 {1.12f, 1.f, 0.85f}, Vec3 {1.f, 1.f, 1.f}, smoothStep(0.15f, 0.6f, share));
    return colour * warm * (0.72f * std::max(light, 0.12f));
}

Vec3 whiteColour(float degrees, float turn, float brightness)
{
    auto round = turn / (2.f * pi);
    auto uv = Vec2 {round, degrees / whiteEnd};
    auto towardsCorner = std::abs(std::cos(turn));
    auto far = smoothStep(30.f, 64.f, degrees);
    auto red = far * (0.35f + 0.65f * towardsCorner * towardsCorner);
    auto colour = lerp(Vec3 {0.42f, 0.365f, 0.305f}, Vec3 {0.36f, 0.17f, 0.125f}, red);
    colour = colour * (1.f + 0.10f * Noise::fractal(uv, {9, 5}, 3, 11));

    // Veins wander in from the corners and thin out towards the iris.
    auto astray = Noise::warp(uv, {0.035f, 0.05f}, {11, 7}, 3, 12);
    auto thick = 1.6f * std::abs(Noise::gradient(astray, {22, 3}, 13));
    auto thin = std::abs(Noise::gradient(astray, {34, 8}, 14));
    auto patchy = smoothStep(-0.25f, 0.35f, Noise::fractal(uv, {7, 4}, 2, 15));
    auto vein = 0.75f * smoothStep(0.055f, 0.f, thick) * smoothStep(29.f, 50.f, degrees)
                + 0.45f * smoothStep(0.07f, 0.f, thin) * smoothStep(31.f, 55.f, degrees);
    vein *= patchy * (0.35f + 0.65f * towardsCorner);
    colour = lerp(colour, Vec3 {0.36f, 0.085f, 0.06f}, std::min(vein, 0.8f));
    return colour * brightness;
}

EACPModels::ImageData eyePicture(const HeadOptions& options)
{
    constexpr auto size = 1024;
    auto picture = ColourImage {size, size};
    forEachRow(size,
               [&](int row)
               {
                   for (int column = 0; column < size; ++column)
                   {
                       auto x = (static_cast<float>(column) + 0.5f) / size - 0.5f;
                       auto y = (static_cast<float>(row) + 0.5f) / size - 0.5f;
                       auto degrees = degreesAt(std::min(std::hypot(x, y), 0.5f));
                       auto turn = std::atan2(y, x);
                       auto round = turn / (2.f * pi);
                       auto uneven = 0.8f * Noise::fractal({round, 0.f}, {12, 1}, 3, 17);

                       auto iris = irisColour(options.eyeColour, degrees, round);
                       iris = lerp(Vec3 {0.0015f, 0.0014f, 0.0015f},
                                   iris,
                                   smoothStep(pupilEdge - 0.5f, pupilEdge + 0.7f, degrees));

                       // The cornea's edge is no line: the white clouds over it.
                       auto white = whiteColour(degrees, turn, options.eyeWhite);
                       auto cover = smoothStep(irisEdge - 2.2f, irisEdge + 3.8f, degrees + uneven);
                       picture.at(column, row) = lerp(iris, white, cover);
                   }
               });
    return packColour(picture, options.name + "-eye");
}

// A point of the outline that a mesh is turned from: across and along the axis,
// and where in the picture it is.
struct Ring
{
    float across = 0.f;
    float along = 0.f;
    float degrees = 0.f;
};

Ring onBall(float radius, float degrees)
{
    return {radius * std::sin(degrees * radians), radius * std::cos(degrees * radians), degrees};
}

// Turned round +Z, from the middle outwards. Rings at the axis are one fan.
Primitive turned(const Vector<Ring>& rings)
{
    auto mesh = Primitive {};
    auto last = rings.size() - 1;

    for (int ring = 0; ring <= last; ++ring)
        for (int i = 0; i <= segments; ++i)
        {
            auto turn = 2.f * pi * static_cast<float>(i) / segments;
            auto cosine = std::cos(turn);
            auto sine = std::sin(turn);
            const auto& before = rings[std::max(ring - 1, 0)];
            const auto& after = rings[std::min(ring + 1, last)];
            auto slope = Vec2 {after.across - before.across, after.along - before.along};
            auto steep = std::hypot(slope.x, slope.y);
            const auto& here = rings[ring];
            auto isMiddle = here.across < 1e-7f;
            auto out = isMiddle ? 0.f : -slope.y / steep;
            auto onwards = isMiddle ? 1.f : slope.x / steep;

            auto vertex = Vertex {};
            vertex.position = {here.across * cosine, here.across * sine, here.along};
            vertex.normal = {out * cosine, out * sine, onwards};
            auto far = pictureRadius(here.degrees);
            vertex.uv0 = {0.5f + far * cosine, 0.5f + far * sine};
            mesh.vertices.add(vertex);
        }

    auto index = [](int ring, int i) { return static_cast<Index>(ring * (segments + 1) + i); };

    for (int ring = 0; ring < last; ++ring)
        for (int i = 0; i < segments; ++i)
        {
            for (auto corner: {index(ring, i), index(ring + 1, i), index(ring + 1, i + 1)})
                mesh.indices.add(corner);

            if (rings[ring].across > 1e-7f)
                for (auto corner: {index(ring, i), index(ring + 1, i + 1), index(ring, i + 1)})
                    mesh.indices.add(corner);
        }

    mesh = withTangents(std::move(mesh));
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

Primitive makeWhite(float radius)
{
    auto rings = Vector<Ring> {};

    // Real eyes are flatter beside the cornea too. Here it keeps the white from
    // showing through the crease of the upper lid, which is cut deep.
    for (auto degrees: {irisEdge, 31.f, 37.f, 50.f, 72.f, whiteEnd})
        rings.add(onBall(radius - whiteSink * smoothStep(irisEdge, 37.f, degrees), degrees));

    return turned(rings);
}

// A dish that rises towards the pupil. Its rim reaches in behind the white.
Primitive makeIris(float radius)
{
    auto edge = onBall(radius, irisEdge);
    auto rings = Vector<Ring> {};
    auto pupil = edge.across * pupilEdge / irisEdge;
    rings.add({0.f, edge.along + 0.00035f, 0.f});
    rings.add({pupil, edge.along + 0.00035f, pupilEdge});
    rings.add({0.62f * edge.across, edge.along + 0.00020f, 0.62f * irisEdge});
    rings.add({edge.across + 0.0002f, edge.along - 0.0003f, irisEdge + 0.8f});
    return turned(rings);
}

Primitive makeCornea(float radius)
{
    constexpr auto edge = irisEdge + 2.5f;
    auto rings = Vector<Ring> {};

    for (auto degrees: {0.f, 8.f, 15.f, 21.f, 25.5f, edge})
    {
        auto share = degrees / edge;
        auto rise = 1.f - share * share;
        auto bulge = corneaBulge * rise * (2.f - rise);
        rings.add(onBall(radius + bulge - 0.00002f * share, degrees));
    }

    auto mesh = turned(rings);

    // A real cornea is rounder than fits under these lids. With its normals it
    // still catches lights high above and to the side, as a glint.
    for (auto& vertex: mesh.vertices)
    {
        const auto& p = vertex.position;
        auto across = std::hypot(p.x, p.y);

        if (across < 1e-7f)
            continue;

        auto tilt = 1.55f * std::atan2(across, p.z);
        auto out = std::sin(tilt) / across;
        vertex.normal = {p.x * out, p.y * out, std::cos(tilt)};
    }

    return withTangents(std::move(mesh));
}

// The gap between one eye's lids, for any shape of the face.
class LidGap
{
public:
    LidGap(const HeadSurface& surfaceToUse, int sideToUse)
        : surface(surfaceToUse)
        , side(sideToUse)
        , centre(surface.eyeCentre(side))
        , reach(0.0142f * surface.getShape().eyes)
    {
    }

    // `along` runs from -1 at the nose to 1.
    Vec3 edge(float along, bool isUpper, const FaceShape& face) const
    {
        auto sign = side == 0 ? 1.f : -1.f;
        auto x = sign * (std::abs(centre.x) + along * reach);
        auto spot = surface.spotAt(x, HeadSurface::eyeLine);
        spot.isUpper = isUpper;
        return surface.point(spot, face);
    }

    // Between the lids, 0 at the lower and 1 at the upper one; `lift` above the
    // white, but never in front of the lids.
    Vec3 between(float along, float up, float lift, const FaceShape& face) const
    {
        auto lower = edge(along, false, face) - centre;
        auto upper = edge(along, true, face) - centre;
        auto place = lerp(lower, upper, up);
        auto lids = length(lower) + (length(upper) - length(lower)) * up;
        auto far = std::max(surface.eyeRadius() + lift, lids - 0.0009f);
        return centre + normalize(place) * std::min(far, lids - 0.0001f);
    }

    const HeadSurface& surface;
    int side = 0;
    Vec3 centre;
    float reach = 0.f;
};

// A grid of points on the face, with its morph targets. `place` gives a point
// for a column, a row and a shape of the face, `paint` the vertex colour.
template <typename Place, typename Paint>
Primitive gridOnFace(int columns, int rows, bool isFlipped, Place&& place, Paint&& paint)
{
    auto mesh = Primitive {};
    auto shapes = targetShapes(FaceRegion::Upper);
    mesh.morphTargets.resize(shapes.size());

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column <= columns; ++column)
        {
            auto vertex = Vertex {};
            vertex.position = place(column, row, FaceShape {});
            vertex.uv0 = {vertex.position.x, vertex.position.y};
            vertex.colour = paint(column, row);
            mesh.vertices.add(vertex);

            for (int i = 0; i < shapes.size(); ++i)
            {
                auto move = i == 0 ? Vec3 {}
                                   : place(column, row, shapes[i]) - vertex.position;
                mesh.morphTargets[i].positions.add(move);
                mesh.morphTargets[i].normals.add(Vec3 {});
            }
        }

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto a = static_cast<Index>(row * (columns + 1) + column);
            auto b = a + 1;
            auto d = a + static_cast<Index>(columns + 1);
            auto c = d + 1;

            if (isFlipped)
            {
                std::swap(a, b);
                std::swap(c, d);
            }

            for (auto corner: {a, b, c, a, c, d})
                mesh.indices.add(corner);
        }

    return mesh;
}

// Normals from the faces, scaled up first: millimetres are too small for them.
void smooth(Primitive& mesh)
{
    for (auto& vertex: mesh.vertices)
        vertex.normal = {};

    for (int i = 0; i + 2 < mesh.indices.size(); i += 3)
    {
        auto corner = [&](int number) -> Vertex&
        { return mesh.vertices[static_cast<int>(mesh.indices[i + number])]; };
        auto face = cross((corner(1).position - corner(0).position) * 1000.f,
                          (corner(2).position - corner(0).position) * 1000.f);

        for (int number = 0; number < 3; ++number)
            corner(number).normal += face;
    }

    for (auto& vertex: mesh.vertices)
        vertex.normal =
            length(vertex.normal) > 1e-6f ? normalize(vertex.normal) : Vec3 {0.f, 0.f, 1.f};

    mesh.bounds = boundsOf(mesh);
}

Primitive makeLidShade(const LidGap& gap, float lashes, float deepEyes)
{
    constexpr auto columns = 16;
    static constexpr float heights[] = {0.f, 0.14f, 0.45f, 0.66f, 0.84f, 1.f};
    static constexpr float darkness[] = {0.38f, 0.10f, 0.08f, 0.30f, 0.58f, 0.82f};
    constexpr auto rows = static_cast<int>(std::size(heights)) - 1;
    auto along = [&](int column)
    { return 0.985f * (2.f * static_cast<float>(column) / columns - 1.f); };

    auto mesh = gridOnFace(
        columns,
        rows,
        gap.side == 1,
        [&](int column, int row, const FaceShape& face)
        { return gap.between(along(column), heights[row], corneaBulge + 0.0001f, face); },
        [&](int column, int row)
        {
            // The corners are shaded from all sides.
            auto aside = 0.65f * smoothStep(0.45f, 1.f, std::abs(along(column)));
            auto dark = darkness[row] * (0.85f + 0.15f * lashes);
            dark = 1.f - (1.f - dark) * (1.f - aside);

            // The brow keeps light from all of an eye that lies deep.
            dark = 1.f - (1.f - dark) * (1.f - deepEyes * (0.30f + 0.25f * heights[row]));
            return Vec4 {1.f, 1.f, 1.f, dark};
        });
    smooth(mesh);
    return mesh;
}

// What lies wet between the lower lid and the white: a hollow line of tears.
Primitive makeTearLine(const LidGap& gap)
{
    constexpr auto columns = 18;
    auto radius = gap.surface.eyeRadius();

    auto mesh = gridOnFace(
        columns,
        2,
        gap.side == 1,
        [&](int column, int row, const FaceShape& face)
        {
            auto along = 0.96f * (2.f * static_cast<float>(column) / columns - 1.f);
            auto lid = gap.edge(along, false, face) - gap.centre;
            auto far = length(lid);
            auto raised = normalize(lid + Vec3 {0.f, row == 0 ? -0.0001f : 0.00015f * row, 0.f});
            auto depth = row == 0 ? far - 0.00025f
                                  : row == 1 ? radius + 0.15f * (far - radius)
                                             : radius - whiteSink - 0.0001f;
            return gap.centre + raised * depth;
        },
        [](int column, int row)
        {
            // Dark and red in the corners, or it shines there like a splinter.
            auto along = std::abs(2.f * static_cast<float>(column) / columns - 1.f);
            auto middle = 1.f - 0.6f * smoothStep(0.5f, 0.95f, along);
            auto colour = row == 0 ? Vec3 {0.34f, 0.16f, 0.13f}
                                   : row == 1 ? Vec3 {0.32f, 0.19f, 0.16f}
                                              : Vec3 {0.29f, 0.21f, 0.175f};
            return Vec4 {colour.x * middle, colour.y * middle, colour.z * middle, 1.f};
        });
    smooth(mesh);
    return mesh;
}

// What closes the gap between the lids and the white in a corner: at the nose the
// pink lump and the fold beside it, at the temple only a fold.
Primitive makeCorner(const LidGap& gap, bool isInner)
{
    const auto columns = isInner ? 9 : 6;
    constexpr auto rows = 4;
    auto white = gap.surface.eyeRadius() - whiteSink - 0.0001f;
    auto isFlipped = (gap.side == 1) == isInner;

    auto mesh = gridOnFace(
        columns,
        rows,
        isFlipped,
        [&](int column, int row, const FaceShape& face)
        {
            auto u = static_cast<float>(column) / static_cast<float>(columns);
            auto v = static_cast<float>(row) / rows;
            auto along = isInner ? -0.995f + 0.30f * u : 0.995f - 0.24f * u;
            auto lower = gap.edge(along, false, face);
            auto upper = gap.edge(along, true, face);
            auto place = lerp(lower, upper, v) - gap.centre;
            auto lump = isInner ? std::sin(pi * v) * bell(u - 0.30f, 0.26f) : 0.f;
            auto far = length(place) - 0.0009f + 0.0008f * lump;

            // Runs in under the white, so that no edge shows.
            far += (white - far) * smoothStep(0.30f, 1.f, u);
            return gap.centre + normalize(place) * far;
        },
        [&](int column, int row)
        {
            auto mottle = 0.9f + 0.2f * Noise::randomAt(column, row, 31);
            auto rim = row == 0 || row == rows || column == 0 ? 0.6f : 1.f;
            auto u = static_cast<float>(column) / static_cast<float>(columns);
            auto flesh = isInner ? Vec3 {0.36f, 0.130f, 0.100f} : Vec3 {0.30f, 0.125f, 0.095f};
            auto colour = lerp(flesh * mottle,
                               Vec3 {0.385f, 0.25f, 0.20f},
                               smoothStep(0.30f, 0.95f, u))
                          * (rim + (1.f - rim) * u);
            return Vec4 {colour.x, colour.y, colour.z, 1.f};
        });
    smooth(mesh);
    return mesh;
}
} // namespace

void addEyes(StageBuilder& builder,
             const HeadSurface& surface,
             const HeadOptions& options,
             HeadParts& parts)
{
    auto sampler = EACPModels::Sampler {};
    sampler.wrapS = EACPModels::Wrap::ClampToEdge;
    sampler.wrapT = EACPModels::Wrap::ClampToEdge;
    auto picture = builder.texture(eyePicture(options), true, sampler);

    auto white = dielectric("EyeWhite", {1.f, 1.f, 1.f}, 0.4f);
    white.baseColourTexture = picture;
    white.clearcoat = ClearcoatLayer {.factor = 1.f, .roughnessFactor = 0.08f};

    auto iris = dielectric("EyeIris", {1.f, 1.f, 1.f}, 0.55f);
    iris.baseColourTexture = picture;

    // It lies in water, and only the cornea shines.
    iris.specular = EACPModels::SpecularLayer {.factor = 0.15f};

    // Light passes a thin clear shell, and it casts no shadow on the iris.
    // Alpha blending would fade the highlight along with the rest.
    auto cornea = dielectric("EyeCornea", {1.f, 1.f, 1.f}, 0.03f);
    cornea.ior = 1.38f;
    cornea.transmission = EACPModels::TransmissionLayer {.factor = 1.f};

    auto radius = surface.eyeRadius();
    auto whiteMesh = builder.mesh(
        options.name + "EyeWhite", makeWhite(radius), builder.material(std::move(white)));
    auto irisMesh = builder.mesh(
        options.name + "EyeIris", makeIris(radius), builder.material(std::move(iris)));
    auto corneaMesh = builder.mesh(
        options.name + "EyeCornea", makeCornea(radius), builder.material(std::move(cornea)));

    auto shade = dielectric("EyeLidShade", {0.012f, 0.005f, 0.004f}, 1.f);
    shade.alphaMode = EACPModels::AlphaMode::Blend;
    shade.specular = EACPModels::SpecularLayer {.factor = 0.f};
    auto shadeLook = builder.material(std::move(shade));
    auto tearLook = builder.material(dielectric("EyeTears", {1.f, 1.f, 1.f}, 0.14f));
    auto flesh = dielectric("EyeFlesh", {1.f, 1.f, 1.f}, 0.45f);
    flesh.clearcoat = ClearcoatLayer {.factor = 0.7f, .roughnessFactor = 0.28f};
    auto fleshLook = builder.material(std::move(flesh));

    for (auto side: {0, 1})
    {
        auto eye = builder.add(
            side == 0 ? "EyeLeft" : "EyeRight", whiteMesh, at(surface.eyeCentre(side)), parts.root);
        builder.add("EyeIris", irisMesh, {}, eye);
        builder.add("EyeCornea", corneaMesh, {}, eye);
        parts.eyes[side] = eye;

        auto gap = LidGap {surface, side};
        auto& face = parts.upperFace[side];
        face.add(addOnFace(builder,
                           "EyeLidShade",
                           makeLidShade(gap, options.lashes, options.deepEyes),
                           shadeLook,
                           parts.root));
        face.add(addOnFace(builder, "EyeTearLine", makeTearLine(gap), tearLook, parts.root));
        face.add(addOnFace(
            builder, "EyeInnerCorner", makeCorner(gap, true), fleshLook, parts.root));
        face.add(addOnFace(
            builder, "EyeOuterCorner", makeCorner(gap, false), fleshLook, parts.root));
    }
}
} // namespace Avenger::Characters
