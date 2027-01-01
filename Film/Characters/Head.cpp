#include "Film/Characters/Head.h"

#include "Film/Characters/CageShapes.h"
#include "Film/Characters/CageSurface.h"
#include "Film/Characters/Ear.h"
#include "Film/Characters/Eye.h"
#include "Film/Characters/HeadStyles.h"
#include "Film/Characters/Lighten.h"
#include "Film/Characters/SkinDetail.h"
#include "Film/Core/Shapes.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Materials/Noise.h"
#include "Film/Kit/Shapes/Shapes.h"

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

struct Row
{
    float height = 0.f;
    float under = 0.f;
};

// The skin's lines, close together where the face has detail. The paint has as
// many texels between any two of them, so it is finest there too.
struct SkinLines
{
    Vector<float> azimuths;
    Vector<Row> rows;
    int middleColumn = 0;
    int mouthRow = 0;
    int splitRow = 0;
    int eyeRow = 0;

    int columns() const { return azimuths.size() - 1; }
    int bands() const { return rows.size() - 1; }

    SkinSpot spot(int column, int row, bool isUpper = true) const
    {
        return {azimuths[column], rows[row].height, rows[row].under, isUpper};
    }

    // Between the lines, for the paint: 0 to 1 over the whole skin.
    SkinSpot spotAt(const Vec2& uv) const
    {
        auto x = std::clamp(uv.x, 0.f, 0.99999f) * static_cast<float>(columns());
        auto y = std::clamp(uv.y, 0.f, 0.99999f) * static_cast<float>(bands());
        auto column = static_cast<int>(x);
        auto row = static_cast<int>(y);
        auto mix = [](float a, float b, float t) { return a + (b - a) * t; };
        auto fx = x - static_cast<float>(column);
        auto fy = y - static_cast<float>(row);
        return {mix(azimuths[column], azimuths[column + 1], fx),
                mix(rows[row].height, rows[row + 1].height, fy),
                mix(rows[row].under, rows[row + 1].under, fy),
                row >= mouthRow};
    }

    Vec2 uvOf(int column, int row) const
    {
        return {static_cast<float>(column) / static_cast<float>(columns()),
                static_cast<float>(row) / static_cast<float>(bands())};
    }

    // Where the paint for a spot between the lines is.
    Vec2 uvOf(const SkinSpot& spot) const
    {
        auto share = [](int count, float value, auto&& valueAt)
        {
            auto i = 0;

            while (i + 2 < count && valueAt(i + 1) <= value)
                ++i;

            auto within = (value - valueAt(i)) / (valueAt(i + 1) - valueAt(i));
            return (static_cast<float>(i) + std::clamp(within, 0.f, 1.f))
                   / static_cast<float>(count - 1);
        };
        auto levelOf = [](float height, float under) { return height - 0.05f * under; };

        return {share(azimuths.size(), spot.azimuth, [&](int i) { return azimuths[i]; }),
                share(rows.size(),
                      levelOf(spot.height, spot.under),
                      [&](int i) { return levelOf(rows[i].height, rows[i].under); })};
    }
};

void appendSteps(Vector<float>& values, float to, float step)
{
    auto from = values.back();
    auto count = std::max(1, static_cast<int>(std::ceil((to - from) / step - 1e-3f)));

    for (int i = 1; i <= count; ++i)
        values.add(i == count ? to
                              : from + (to - from) * static_cast<float>(i)
                                           / static_cast<float>(count));
}

SkinLines makeLines(const HeadSurface& surface)
{
    auto half = Vector<float> {};
    half.add(0.f);
    appendSteps(half, 25.f, 1.1f);
    appendSteps(half, 34.f, 1.3f);
    appendSteps(half, 60.f, 2.4f);
    appendSteps(half, 105.f, 4.5f);
    appendSteps(half, 180.f, 9.f);

    auto lines = SkinLines {};

    for (int i = half.size() - 1; i > 0; --i)
        lines.azimuths.add(-half[i]);

    lines.middleColumn = lines.azimuths.size();

    for (auto value: half)
        lines.azimuths.add(value);

    for (auto under: {2.f, 1.5f, 1.f, 0.85f, 0.7f, 0.55f, 0.4f, 0.27f, 0.15f, 0.06f})
        lines.rows.add({HeadSurface::jawLine, under});

    auto heights = Vector<float> {};
    heights.add(HeadSurface::jawLine);
    appendSteps(heights, -0.016f, 0.0026f);
    appendSteps(heights, HeadSurface::mouthLine, 0.0011f);
    auto mouth = heights.size() - 1;
    appendSteps(heights, 0.013f, 0.0013f);
    appendSteps(heights, 0.032f, 0.0016f);
    appendSteps(heights, HeadSurface::faceSplit, 0.0025f);
    auto split = heights.size() - 1;
    appendSteps(heights, 0.056f, 0.0019f);
    appendSteps(heights, HeadSurface::eyeLine, 0.0011f);
    auto eye = heights.size() - 1;
    appendSteps(heights, 0.080f, 0.0012f);
    appendSteps(heights, HeadSurface::domeStart, 0.0028f);

    for (auto degrees = 6.f; degrees <= 90.f; degrees += 6.f)
        heights.add(surface.domeHeight(degrees));

    auto first = lines.rows.size();

    for (auto height: heights)
        lines.rows.add({height, 0.f});

    lines.mouthRow = first + mouth;
    lines.splitRow = first + split;
    lines.eyeRow = first + eye;
    return lines;
}

// Where the skin parts, and the pocket behind it: a mouth, or the lids' inner
// sides. Both of its lips have a vertex at each of the columns between first
// and last, where they join.
struct Slit
{
    int row = 0;
    int first = 0;
    int last = 0;
    int layers = 0;

    // -1 is the mouth.
    int eye = -1;

    // The upper lip's own vertices, and each lip's pocket.
    int upperStart = 0;
    int upperPocket = 0;
    int lowerPocket = 0;

    int width() const { return last - first + 1; }
};

// The whole skin as one net of points, for any shape of the face.
class SkinNet
{
public:
    explicit SkinNet(const HeadSurface& surfaceToUse)
        : surface(surfaceToUse)
        , lines(makeLines(surfaceToUse))
        , cage(surfaceToUse.getCage())
    {
        if (cage != nullptr)
        {
            vertexCount = cage->getCorners().size();

            owners.resize(vertexCount, 0);

            for (int i = 0; i < cage->getTriangles().size(); ++i)
            {
                auto region = cage->getRegions()[i];
                triangles.add({cage->getTriangles()[i], region});

                for (auto corner: triangles.back().corners)
                    owners[corner] |= 1 << region;
            }

            return;
        }

        vertexCount = (lines.columns() + 1) * lines.rows.size();
        addSlit(lines.mouthRow, 0.f, surface.mouthHalfWidth(), 6, -1);

        auto eye = surface.eyeCentre(0).x;
        auto reach = 0.0150f * surface.getShape().eyes;
        addSlit(lines.eyeRow, eye, reach, 2, 0);
        addSlit(lines.eyeRow, -eye, reach, 2, 1);
        addTriangles();
    }

    const SkinLines& getLines() const { return lines; }

    Vector<Vec3> positions(const FaceShape& face) const
    {
        if (cage != nullptr)
            return cage->positions(face);
        auto result = Vector<Vec3> {};
        result.resize(vertexCount);

        for (int row = 0; row < lines.rows.size(); ++row)
            for (int column = 0; column <= lines.columns(); ++column)
                result[gridIndex(column, row)] =
                    surface.point(lines.spot(column, row, false), face);

        for (const auto& slit: slits)
        {
            for (int column = slit.first; column <= slit.last; ++column)
                result[slit.upperStart + column - slit.first] =
                    surface.point(lines.spot(column, slit.row, true), face);

            if (slit.eye < 0)
                fillMouth(slit, face, result);
            else
                fillLids(slit, result);
        }

        return result;
    }

    Vector<Vec3> normals(const Vector<Vec3>& points) const
    {
        auto result = Vector<Vec3> {};
        result.resize(vertexCount, Vec3 {});

        for (const auto& triangle: triangles)
        {
            auto face = facing(triangle, points);

            for (auto corner: triangle.corners)
                result[corner] += face;
        }

        if (cage != nullptr)
            joinTwins(result);
        else
            joinBehind(result);

        for (auto& normal: result)
        {
            normal = normalize(normal);

            if (dot(normal, normal) < 0.5f)
                normal = {0.f, 0.f, 1.f};
        }

        for (int i = 0; cage != nullptr && i < vertexCount; ++i)
            if (auto share = cage->getCorners()[i].neck; share > 0.f)
                result[i] = normalize(
                    lerp(result[i], CageSurface::neckNormal(points[i]), 0.9f * share));

        return result;
    }

    // side: 0 left, 1 right for the upper region.
    // A cage's mouth has its insides in a mesh of their own, `isLining`.
    Primitive mesh(FaceRegion region, int side, bool isLining = false) const
    {
        auto wanted = region == FaceRegion::Lower ? 0 : 1 + side;
        auto shapes = targetShapes(region, cage != nullptr);
        auto rest = positions({.part = 1.f});
        auto restNormals = normals(rest);

        shrink(rest, restNormals);

        restNormals = normals(rest);

        // In the tightest folds a point's faces look opposite ways: lean its
        // normal until it is in front of all of them.
        for (int attempt = 0; attempt < 120; ++attempt)
        {
            auto isDone = true;

            for (const auto& triangle: triangles)
            {
                auto face = normalize(facing(triangle, rest));
                auto sum = Vec3 {};

                for (auto corner: triangle.corners)
                    sum += restNormals[corner];

                if (dot(face, face) < 0.5f || dot(face, sum) > 0.05f)
                    continue;

                isDone = false;

                for (auto corner: triangle.corners)
                    restNormals[corner] = normalize(restNormals[corner] + face * 0.12f);
            }

            if (isDone)
                break;
        }

        auto neutral = positions({});
        auto neutralNormals = normals(neutral);

        auto result = Primitive {};
        auto places = Vector<int> {};
        places.resize(vertexCount, -1);
        auto used = Vector<int> {};

        for (const auto& triangle: triangles)
        {
            if (triangle.region != wanted || isInMouth(triangle) != isLining)
                continue;

            for (auto corner: triangle.corners)
            {
                if (places[corner] < 0)
                {
                    places[corner] = used.size();
                    used.add(corner);
                    auto vertex = Vertex {};
                    vertex.position = rest[corner];
                    vertex.normal = restNormals[corner];
                    describe(corner, vertex);

                    if (isLining)
                        vertex.colour = liningAt(cage->getCorners()[corner].depth);

                    result.vertices.add(vertex);
                }

                result.indices.add(static_cast<Index>(places[corner]));
            }
        }

        result = withTangents(std::move(result));
        result.morphTargets.resize(shapes.size());
        auto smiling = cage == nullptr ? neutralNormals : normals(positions({.smile = 1.f}));

        for (int i = 0; i < shapes.size(); ++i)
        {
            auto shaped = i == 0 ? neutral : positions(shapes[i]);
            auto shapedNormals = i == 0 ? neutralNormals : normals(shaped);
            const auto& from = i == 0 ? rest : neutral;
            const auto& fromNormals = i == 0 ? restNormals : neutralNormals;
            auto& target = result.morphTargets[i];

            // Where the meshes meet, only what all of them have may move the skin.
            const auto& shape = shapes[i];
            auto isShared = cage == nullptr || i == 0
                            || shape.smile + shape.raise + shape.strain > 0.f;

            for (auto corner: used)
            {
                if (!isShared && isOnSeam(corner))
                {
                    target.positions.add(Vec3 {});
                    target.normals.add(Vec3 {});
                    continue;
                }

                target.positions.add(shaped[corner] - from[corner]);

                // The lower mesh has part of a smile for it.
                if (cage != nullptr && shape.strain > 0.f && isOnLowerSeam(corner))
                {
                    target.normals.add((smiling[corner] - neutralNormals[corner]) * strainSmile);
                    continue;
                }

                target.normals.add(shapedNormals[corner] - fromNormals[corner]);
            }
        }

        result.bounds = boundsOf(result);
        return result;
    }

private:
    struct Triangle
    {
        EACPModels::Array<int, 3> corners;

        // 0 below the split, 1 above it on the left, 2 on the right.
        int region = 0;
    };

    // From just inside the lips on, where the skin's paint is dark enough to change
    // into the lining's.
    bool isInMouth(const Triangle& triangle) const
    {
        if (cage == nullptr)
            return false;

        for (auto corner: triangle.corners)
            if (cage->getCorners()[corner].depth < 0.49f)
                return false;

        return true;
    }

    // As the lips' insides, then deep red, then all but black.
    static Vec4 liningAt(float depth)
    {
        auto lip = Vec3 {0.26f, 0.105f, 0.095f};
        auto near = Vec3 {0.13f, 0.040f, 0.036f};
        auto cheek = Vec3 {0.055f, 0.011f, 0.010f};
        auto throat = Vec3 {0.030f, 0.0060f, 0.0055f};
        auto colour = depth < 1.f   ? lerp(lip, near, std::max(2.f * depth - 1.f, 0.f))
                      : depth < 2.f ? lerp(near, cheek, std::sqrt(depth - 1.f))
                                    : lerp(cheek, throat, std::min(depth - 2.f, 1.f));
        return {colour.x, colour.y, colour.z, 1.f};
    }

    // The first and last column are one, and so are all points of the crown.
    void joinBehind(Vector<Vec3>& outwards) const
    {
        auto crown = lines.rows.size() - 1;

        for (int row = 0; row < lines.rows.size(); ++row)
        {
            auto left = gridIndex(0, row);
            auto right = gridIndex(lines.columns(), row);
            outwards[left] = outwards[right] = outwards[left] + outwards[right];
        }

        for (int column = 0; column <= lines.columns(); ++column)
            outwards[gridIndex(column, crown)] = {0.f, 1.f, 0.f};
    }

    // Of a cage, a bit for each of the three meshes that a corner is in.
    int ownersOf(int corner) const
    {
        return owners[corner] | owners[cage->getCorners()[corner].twin];
    }

    bool isOnSeam(int corner) const
    {
        auto all = ownersOf(corner);
        return (all & (all - 1)) != 0;
    }

    bool isOnLowerSeam(int corner) const { return isOnSeam(corner) && (ownersOf(corner) & 1) != 0; }

    void joinTwins(Vector<Vec3>& outwards) const
    {
        const auto& corners = cage->getCorners();

        for (int i = 0; i < corners.size(); ++i)
            if (auto twin = corners[i].twin; twin > i)
                outwards[i] = outwards[twin] = outwards[i] + outwards[twin];
    }

    int gridIndex(int column, int row) const
    {
        return row * (lines.columns() + 1) + column;
    }

    Vec3 facing(const Triangle& triangle, const Vector<Vec3>& points) const
    {
        // In tenths of a millimetre: normalize() takes shorter ones for nothing.
        constexpr auto large = 1e4f;
        auto a = points[triangle.corners[0]];
        return cross((points[triangle.corners[1]] - a) * large,
                     (points[triangle.corners[2]] - a) * large);
    }

    // Moves every point inwards, but for those in hollows too narrow for it.
    void shrink(Vector<Vec3>& points, const Vector<Vec3>& outwards) const
    {
        auto before = points;
        auto depths = Vector<float> {};
        depths.resize(points.size(), 0.0025f);

        for (int attempt = 0; attempt < 20; ++attempt)
        {
            for (int i = 0; i < points.size(); ++i)
                points[i] = before[i] - outwards[i] * depths[i];

            for (const auto& triangle: triangles)
            {
                auto was = facing(triangle, before);
                auto is = facing(triangle, points);

                if (dot(was, is) < 0.3f * length(was) * length(is))
                    for (auto corner: triangle.corners)
                        depths[corner] = attempt < 3 ? 0.4f * depths[corner] : 0.f;
            }
        }
    }

    void addSlit(int row, float centre, float reach, int layers, int eye)
    {
        auto slit = Slit {.row = row, .layers = layers, .eye = eye};
        auto from = surface.spotAt(centre - reach, lines.rows[row].height).azimuth;
        auto to = surface.spotAt(centre + reach, lines.rows[row].height).azimuth;
        slit.last = lines.columns();

        for (int column = 0; column <= lines.columns(); ++column)
        {
            if (lines.azimuths[column] <= from)
                slit.first = column;

            if (lines.azimuths[column] >= to)
            {
                slit.last = column;
                break;
            }
        }

        slit.upperStart = vertexCount;
        slit.upperPocket = slit.upperStart + slit.width();
        slit.lowerPocket = slit.upperPocket + slit.width() * layers;
        vertexCount = slit.lowerPocket + slit.width() * layers;
        slits.add(slit);
    }

    const Slit* slitAt(int column, int row) const
    {
        for (const auto& slit: slits)
            if (slit.row == row && column > slit.first && column < slit.last)
                return &slit;

        return nullptr;
    }

    // The vertex at the foot of the band above `row`.
    int upperIndex(int column, int row) const
    {
        if (const auto* slit = slitAt(column, row))
            return slit->upperStart + column - slit->first;

        return gridIndex(column, row);
    }

    void quad(int a, int b, int c, int d, int region)
    {
        triangles.add({{a, b, c}, region});
        triangles.add({{a, c, d}, region});
    }

    void addTriangles()
    {
        for (int row = 0; row < lines.bands(); ++row)
            for (int column = 0; column < lines.columns(); ++column)
            {
                auto region = row < lines.splitRow             ? 0
                              : column >= lines.middleColumn ? 1
                                                             : 2;
                auto a = upperIndex(column, row);
                auto b = upperIndex(column + 1, row);
                auto c = gridIndex(column + 1, row + 1);
                auto d = gridIndex(column, row + 1);

                if (row + 1 == lines.bands())
                    triangles.add({{a, b, d}, region});
                else
                    quad(a, b, c, d, region);
            }

        for (const auto& slit: slits)
            for (int i = 0; i + 1 < slit.width(); ++i)
                for (int layer = 0; layer < slit.layers; ++layer)
                {
                    auto region = slit.eye < 0 ? 0 : 1 + slit.eye;
                    auto up = [&](int k, int l)
                    {
                        return l == 0 ? upperIndex(slit.first + k, slit.row)
                                      : slit.upperPocket + (l - 1) * slit.width() + k;
                    };
                    auto low = [&](int k, int l)
                    {
                        return l == 0 ? gridIndex(slit.first + k, slit.row)
                                      : slit.lowerPocket + (l - 1) * slit.width() + k;
                    };
                    quad(up(i, layer + 1),
                         up(i + 1, layer + 1),
                         up(i + 1, layer),
                         up(i, layer),
                         region);
                    quad(low(i, layer),
                         low(i + 1, layer),
                         low(i + 1, layer + 1),
                         low(i, layer + 1),
                         region);
                }
    }

    // Over the teeth and gums, along the palate and down the throat.
    void fillMouth(const Slit& slit, const FaceShape& face, Vector<Vec3>& points) const
    {
        static constexpr float up[] = {0.0004f, 0.004f, 0.0115f, 0.0135f, 0.012f};
        static constexpr float back[] = {0.0034f, 0.0052f, 0.0058f, 0.0150f, 0.0220f};
        auto turn = turnX(HeadSurface::jawDegrees * face.jaw);

        for (int i = 0; i < slit.width(); ++i)
        {
            auto upper = points[slit.upperStart + i];
            auto lower = points[gridIndex(slit.first + i, slit.row)];
            auto x = surface.point(lines.spot(slit.first + i, slit.row)).x;
            auto u = std::min(std::abs(x) / surface.mouthHalfWidth(), 1.f);
            auto room = std::pow(1.f - u * u, 0.3f);

            for (int layer = 0; layer < 5; ++layer)
            {
                auto deep = Vec3 {0.f, up[layer] * room, -back[layer]};
                auto down = Vec3 {0.f, -up[layer] * room, -back[layer]};
                auto aside = 1.f + 0.035f * static_cast<float>(std::min(layer, 3));
                auto high = upper + deep;
                auto low = lower + turn * down;
                high.x *= aside;
                low.x *= aside;
                points[slit.upperPocket + layer * slit.width() + i] = high;
                points[slit.lowerPocket + layer * slit.width() + i] = low;
            }

            auto middle = (upper + lower) * 0.5f;

            // In front of the neck, but never in front of the palate's end.
            auto throat = Vec3 {
                middle.x * 0.6f, middle.y - 0.002f, std::min(0.0665f, middle.z - 0.0255f)};
            points[slit.upperPocket + 5 * slit.width() + i] = throat;
            points[slit.lowerPocket + 5 * slit.width() + i] = throat;
        }
    }

    // The lids' thickness, down to below the eyeball's surface.
    void fillLids(const Slit& slit, Vector<Vec3>& points) const
    {
        auto centre = surface.eyeCentre(slit.eye);

        for (int i = 0; i < slit.width(); ++i)
        {
            auto upper = points[slit.upperStart + i];
            auto lower = points[gridIndex(slit.first + i, slit.row)];

            for (int layer = 0; layer < 2; ++layer)
            {
                auto deep = layer == 0 ? 0.15f : 0.45f;
                points[slit.upperPocket + layer * slit.width() + i] =
                    upper + (centre - upper) * deep;
                points[slit.lowerPocket + layer * slit.width() + i] =
                    lower + (centre - lower) * deep;
            }
        }
    }

    void describe(int corner, Vertex& vertex) const
    {
        if (cage != nullptr)
        {
            const auto& own = cage->getCorners()[corner];
            vertex.uv0 = own.grain;
            vertex.uv1 = lines.uvOf(own.spot);
            vertex.colour = {own.colour.x, own.colour.y, own.colour.z, 1.f};
            return;
        }

        auto stride = lines.columns() + 1;
        auto column = corner % stride;
        auto row = corner / stride;
        auto colour = Vec3 {1.f, 1.f, 1.f};

        for (const auto& slit: slits)
        {
            auto end = slit.lowerPocket + slit.width() * slit.layers;

            if (corner < slit.upperStart || corner >= end)
                continue;

            auto offset = corner - slit.upperStart;
            column = slit.first + offset % slit.width();
            row = slit.row;
            auto layer = offset / slit.width();

            if (layer > slit.layers)
                layer -= slit.layers;

            if (slit.eye >= 0 && layer > 0)
                colour = {1.6f, 1.1f, 1.f};

            static constexpr float dark[] = {1.f, 0.6f, 0.45f, 0.34f, 0.2f, 0.09f, 0.03f};

            if (slit.eye < 0)
                colour = colour * dark[layer];

            // Past the lips the mouth takes one plain spot of the cheek's
            // paint, reddened.
            if (slit.eye < 0 && layer > 0)
            {
                colour = colour * Vec3 {0.95f, 0.38f, 0.36f};
                column = lines.columns() * 3 / 4;
                row = lines.splitRow;
            }
        }

        auto spot = lines.spot(column, row);
        auto along = spot.under > 0.f ? -0.045f - 0.05f * spot.under : spot.height;
        vertex.uv0 = {spot.azimuth * radians * 0.085f, along};
        vertex.uv1 = lines.uvOf(column, row);
        vertex.colour = {colour.x, colour.y, colour.z, 1.f};
    }

    const HeadSurface& surface;
    SkinLines lines;

    // Where there is one, the net is its mesh and the lines are for paint only.
    const CageSurface* cage = nullptr;

    // Of a cage, by corner: a bit for each region that has it.
    Vector<int> owners;
    Vector<Slit> slits;
    Vector<Triangle> triangles;
    int vertexCount = 0;
};

struct Mole
{
    float x, height, radius;
};

constexpr Mole moles[] = {{0.0470f, 0.0230f, 0.0014f},
                          {0.0345f, 0.0050f, 0.0011f},
                          {-0.0420f, 0.0310f, 0.0015f},
                          {-0.0500f, 0.0080f, 0.0012f},
                          {-0.0300f, -0.0210f, 0.0010f}};

struct Paint
{
    Vec3 colour;
    float wetness = 0.f;
};

Vec3 stained(const Vec3& colour, const Vec3& stain, float amount)
{
    return colour * lerp(Vec3 {1.f, 1.f, 1.f}, stain, std::clamp(amount, 0.f, 1.f));
}

Paint paintAt(const HeadSurface& surface, const HeadOptions& options, const SkinSpot& spot)
{
    auto place = surface.point(spot);
    auto x = place.x;
    auto ax = std::abs(x);
    auto h = spot.height;
    auto turn = std::abs(spot.azimuth);
    auto front = smoothStep(95.f, 70.f, turn) * (spot.under > 0.f ? 0.f : 1.f);
    auto uv = Vec2 {spot.azimuth / 360.f + 0.5f, (h - 0.05f * spot.under + 0.16f) / 0.36f};
    auto result = Paint {options.skinTone};
    auto& colour = result.colour;

    auto blood = Noise::fractal(uv, {16, 11}, 4, 21, 0.6f);
    auto sun = Noise::fractal(uv, {9, 6}, 3, 22);
    colour = colour * (Vec3 {1.f, 1.f, 1.f} + Vec3 {-0.01f, -0.13f, -0.15f} * blood
                       + Vec3 {-0.10f, -0.13f, -0.16f} * sun);

    // Small blotches, more of them where the blood is near.
    auto blush = 0.45f * bell(ax - 0.044f, 0.019f) * bell(h - 0.026f, 0.018f)
                 + 0.55f * bell(ax, 0.017f) * bell(h - 0.0260f, 0.0090f)
                 + 0.25f * bell(x, 0.015f) * bell(h + 0.032f, 0.010f);
    auto mottle = Noise::fractal(uv, {70, 46}, 4, 26, 0.65f);
    colour = colour * (Vec3 {1.f, 1.f, 1.f}
                       + Vec3 {-0.11f, -0.22f, -0.24f} * (mottle * (0.8f + blush * front)));
    colour = stained(colour, {1.02f, 0.76f, 0.72f},
                     options.blush * blush * (1.f + 0.9f * blood) * front);

    // The jaw and what is under it are a little darker and greyer.
    auto jaw = smoothStep(-0.018f, -0.050f, h) * smoothStep(115.f, 90.f, turn);
    colour = stained(colour, {0.80f, 0.79f, 0.78f}, 0.6f * jaw);

    // Oil: the forehead, the nose and the top of the cheeks, in patches.
    auto oily = 0.7f * bell(ax, 0.030f) * smoothStep(0.075f, 0.095f, h)
                + bell(ax, 0.010f) * smoothStep(0.018f, 0.030f, h)
                + 0.6f * bell(ax - 0.046f, 0.014f) * bell(h - 0.044f, 0.010f);
    result.wetness = 0.35f * options.skinShine * std::min(oily, 1.f) * front
                     * smoothStep(-0.35f, 0.45f, mottle + 0.5f * sun);

    // Round the ears; on a bare scalp it must not go up to the crown.
    auto nearEar = options.hair == HairStyle::Bald ? smoothStep(0.105f, 0.075f, h) : 1.f;
    colour = stained(
        colour, {1.02f, 0.76f, 0.70f}, options.blush * bell(turn - 95.f, 16.f) * 0.8f * nearEar);

    // Round the eyes.
    auto eye = surface.eyeCentre(0).x;
    auto dy = h - HeadSurface::eyeLine;
    auto around = bell(ax - eye + 0.003f, 0.018f) * bell(dy, 0.0120f);
    colour = stained(colour, {0.76f, 0.63f, 0.62f}, 0.75f * around * front);
    auto bag = bell(ax - eye + 0.004f, 0.015f) * bell(dy + 0.0125f, 0.0055f);
    colour = stained(colour, {0.66f, 0.60f, 0.64f}, 0.6f * bag * front);
    auto fold = bell(ax - eye, 0.013f) * bell(dy - 0.0062f, 0.0016f);
    colour = stained(colour, {0.62f, 0.50f, 0.48f}, 0.5f * fold * front);

    // Shadow in the socket: from the brow down to the lid, deepest beside the
    // nose, and thinner below the eye and at the temple.
    if (options.deepEyes > 0.f)
    {
        auto under = 1.1f * bell(ax - eye + 0.002f, 0.025f) * smoothStep(0.0185f, 0.0060f, dy)
                     * smoothStep(-0.004f, 0.001f, dy);
        auto inner = bell(ax - eye + 0.0165f, 0.0065f) * bell(dy - 0.0030f, 0.0095f);
        auto below = 0.65f * bell(ax - eye + 0.003f, 0.017f) * bell(dy + 0.0075f, 0.0065f);
        auto outer = 0.45f * bell(ax - eye - 0.0165f, 0.0060f) * bell(dy, 0.0065f);
        auto depth = 1.f - (1.f - 0.85f * under) * (1.f - 0.8f * inner) * (1.f - below)
                               * (1.f - outer);
        colour = stained(colour, {0.30f, 0.22f, 0.20f}, options.deepEyes * depth * front);
    }

    if (std::abs(ax - eye) < 0.0145f && front > 0.f)
    {
        auto rim = smoothStep(0.0014f, 0.0004f, std::abs(dy));
        auto stain = dy > 0.f ? Vec3 {0.30f, 0.24f, 0.22f} : Vec3 {0.85f, 0.55f, 0.50f};
        colour = stained(colour, stain, rim);
        result.wetness = std::max(result.wetness, 0.6f * rim);
    }

    // Nostrils: a broad nose has them bigger, further apart and darker.
    auto wide = 0.5f + 0.5f * options.shape.noseWidth;
    auto stretched =
        0.086f - (0.086f - h) / (0.7f + 0.3f * options.shape.noseLength);
    auto broad = options.shape.noseSoftness;
    auto opening = options.shape.nostrils;
    auto nx = (ax - (0.0068f + 0.0006f * broad) * wide)
              / ((0.0036f + 0.0008f * broad) * opening);
    auto ny = (stretched - 0.0186f - 0.0012f * broad)
              / ((0.0023f + 0.0010f * broad) * opening);
    auto nostril = std::exp(-std::pow(nx * nx + ny * ny, 1.8f));

    // Sculpted ones are holes, dark inside by their vertex colours.
    if (surface.getCage() != nullptr)
        nostril = 0.f;

    colour = stained(
        colour,
        {0.16f - 0.10f * broad, 0.07f - 0.04f * broad, 0.06f - 0.03f * broad},
        nostril * front);

    // Folds collect shadow, which the renderer's own is too coarse for.
    auto foldX = 0.0205f + 0.33f * (0.0240f - h);
    auto crease = bell(ax - foldX, 0.0030f) * smoothStep(-0.014f, 0.004f, h)
                  * smoothStep(0.031f, 0.021f, h);
    colour = stained(colour,
                     {0.80f, 0.68f, 0.66f},
                     crease * (0.3f + 0.5f * options.age) * front
                         * (1.f - 0.8f * options.shape.softness));

    // Lips.
    auto d = h - HeadSurface::mouthLine;
    auto half = surface.mouthHalfWidth();
    auto lip = surface.lipHeight(x, d >= 0.f);
    auto isLip = 0.f;

    if (std::abs(lip) > 1e-4f && front > 0.f)
    {
        auto over = (std::abs(lip) - std::abs(d)) / 0.0006f;
        isLip = smoothStep(-1.f, 1.f, over) * smoothStep(half, half - 0.004f, ax);
        auto red = options.skinTone * Vec3 {0.84f, 0.47f, 0.54f};
        auto streaks = Noise::fractal(uv, {420, 14}, 2, 25);
        red = red * (0.92f + 0.16f * streaks);
        red = red * (0.62f + 0.38f * smoothStep(0.f, 0.0022f, std::abs(d)));
        colour = lerp(colour, red, 0.88f * options.lipRed * isLip);
        result.wetness = std::max(result.wetness, 0.45f * isLip);
    }

    auto corner = bell(ax - half + 0.001f, 0.0036f) * bell(d, 0.0013f);
    colour = stained(colour, {0.40f, 0.26f, 0.25f}, corner * front);

    // Hair: every stub a dot, over the shadow of what is under the skin.
    auto stub = Noise::cellular(uv, {760, 500}, 23);
    auto dot = smoothStep(0.42f, 0.12f, stub.nearest);
    auto beard = spot.under > 0.f && turn > 75.f
                     ? 0.f
                     : beardCover(options.facialHair, surface, x, h)
                           * smoothStep(1.2f, 0.5f, spot.under)
                           * smoothStep(100.f, 78.f, turn) * (1.f - isLip);
    auto grey = luminance(options.beardColour) > 0.2f ? 0.3f : 1.f;
    auto shorn =
        options.facialHair == FacialHair::Stubble ? 1.5f - 0.7f * options.shape.softness : 1.f;
    auto shadow = 0.80f * beard * grey * shorn * (1.f + 0.35f * mottle);
    colour = stained(colour, {0.34f, 0.40f, 0.50f}, shadow);
    colour = lerp(colour, options.beardColour, 0.75f * beard * dot * stub.id);

    auto brow = browCover(ax, h, options.browWeight, options.shape.lowBrows) * front;
    colour = lerp(colour,
                  options.browColour,
                  (0.62f + 0.24f * options.shape.lowBrows) * (1.f - 0.6f * options.sparseBrows)
                      * brow);

    auto scalp = spot.under > 0.f ? 0.f : scalpCover(options.hair, spot);

    if (options.hair == HairStyle::Bald)
    {
        // Shorn round the back and sides: a dark shade with a grain, thinner in
        // places and frayed where it ends.
        auto grain = Noise::cellular(uv, {420, 330}, 27);
        auto patchy = Noise::fractal(uv, {30, 22}, 4, 28, 0.6f);
        auto cover = smoothStep(0.f, 1.f, scalp * (1.f + 0.45f * patchy));
        auto stubble = smoothStep(0.62f, 0.15f, grain.nearest);
        colour = stained(colour, {0.13f, 0.18f, 0.25f}, 0.88f * cover);
        colour = lerp(colour, options.hairColour * (0.1f + 0.7f * grain.id), 0.42f * cover * stubble);
    }
    else if (options.hair == HairStyle::Shaved)
    {
        colour = stained(colour, {0.72f, 0.74f, 0.80f}, 0.7f * scalp);
        colour = lerp(colour, options.hairColour, 0.55f * scalp * dot);
    }
    else
        colour = lerp(colour, options.hairColour * 1.3f, scalp);

    if (options.cheekMoles && front > 0.f)
        for (const auto& mole: moles)
        {
            auto far = std::hypot(x - mole.x, h - mole.height);
            colour = stained(
                colour, {0.30f, 0.20f, 0.17f}, smoothStep(mole.radius * 1.3f, mole.radius * 0.6f, far));
        }

    // Where it goes into the neck it has the neck's plain tone, unless hair
    // grows there.
    if (surface.getCage() != nullptr)
        colour = lerp(colour, options.skinTone, CageSurface::neckShare(place) * (1.f - scalp));

    colour = max(colour, Vec3 {0.004f, 0.003f, 0.003f});
    return result;
}

MaterialHandle addPaintedSkin(StageBuilder& builder,
                              const HeadSurface& surface,
                              const SkinLines& lines,
                              const HeadOptions& options)
{
    if (surface.getCage() != nullptr)
        return addDetailedSkin(
            builder, surface, options, [&](const Vec2& uv) { return lines.spotAt(uv); });

    // The back of a head has few texels, too few for the grain of a bare scalp.
    auto size = options.hair == HairStyle::Bald ? 2048 : 1024;
    auto texel = 1.f / static_cast<float>(size);
    auto colours = ColourImage {size, size};
    auto wet = ColourImage {size / 2, size / 2};
    forEachRow(size,
               [&](int row)
               {
                   for (int x = 0; x < size; ++x)
                   {
                       auto uv = Vec2 {(static_cast<float>(x) + 0.5f) * texel,
                                       (static_cast<float>(row) + 0.5f) * texel};
                       auto paint = paintAt(surface, options, lines.spotAt(uv));
                       colours.at(x, row) = paint.colour;

                       if (row % 2 == 0 && x % 2 == 0)
                           wet.at(x / 2, row / 2) = Vec3 {1.f, 1.f, 1.f} * paint.wetness;
                   }
               });

    auto sampler = EACPModels::Sampler {};
    sampler.wrapS = EACPModels::Wrap::Repeat;
    sampler.wrapT = EACPModels::Wrap::ClampToEdge;

    auto material = Materials::skin(
        builder, {.tone = options.skinTone, .variation = 0.6f, .shine = options.skinShine});
    material.name = options.name + "Skin";

    if (material.sheen)
        material.sheen->colourFactor = material.sheen->colourFactor * options.blush;

    material.baseColourFactor = {1.f, 1.f, 1.f, 1.f};
    material.baseColourTexture =
        builder.texture(packColour(colours, options.name + "-paint"), true, sampler);
    material.baseColourTexture.texCoord = 1;

    auto coat = ClearcoatLayer {.factor = 1.f, .roughnessFactor = 0.3f};
    auto flat = FloatImage {size / 2, size / 2, 0.f};
    auto wetness = FloatImage {size / 2, size / 2, 0.f};

    for (int i = 0; i < wetness.texels.size(); ++i)
        wetness.texels[i] = wet.texels[i].x;

    coat.texture = builder.texture(
        packSurface(wetness, flat, flat, options.name + "-wet"), false, sampler);
    coat.texture.texCoord = 1;
    material.clearcoat = coat;
    return builder.material(std::move(material));
}

// The insides of a sculpted mouth: no pores, paint or coat of the skin's, whose
// texels are stretched over it. Softly wet, coloured by its vertices.
MaterialHandle addLiningMaterial(StageBuilder& builder)
{
    auto material = dielectric("MouthLining", {1.f, 1.f, 1.f}, 0.55f);
    material.specular = EACPModels::SpecularLayer {.factor = 0.35f};
    return builder.material(std::move(material));
}

bool coversEars(const HeadAccessories& worn)
{
    return worn.headphones != HeadphoneStyle::None
           && worn.headphoneWear != HeadphoneWear::RoundNeck;
}

void addEars(StageBuilder& builder,
             const HeadSurface& surface,
             const SkinNet& net,
             MaterialHandle skin,
             const HeadOptions& options,
             HeadParts& parts)
{
    auto root = parts.root;
    auto spot = SkinSpot {96.f, 0.040f};
    auto foot = surface.point(spot);
    auto size = options.shape.ears;
    auto ear = transformed(makeEar(), at({}, turnX(-9.f)));

    // All in the paint's colour beside the ear; the hollows have their shade.
    const auto& lines = net.getLines();
    auto column = 0;
    auto row = 0;

    while (lines.azimuths[column] < spot.azimuth)
        ++column;

    while (lines.rows[row].under > 0.f || lines.rows[row].height < spot.height)
        ++row;

    for (auto& vertex: ear.vertices)
    {
        auto p = vertex.position;
        vertex.uv1 = lines.uvOf(column, row);
        vertex.uv1.x += (p.z + p.y) * 0.02f;
    }

    // Pressed flat under headphones.
    auto placeOf = [&](int side, bool isCovered)
    {
        auto sign = side == 0 ? 1.f : -1.f;
        auto x = foot.x + (isCovered ? 0.001f : 0.0055f);
        return at({sign * x, foot.y + 0.002f, foot.z + 0.004f},
                  turnY(sign * (isCovered ? -8.f : -24.f)),
                  size);
    };
    auto covered = coversEars(accessoriesOf(options));
    auto place = placeOf(0, covered).translation;
    auto left = builder.mesh(options.name + "EarLeft", ear, skin);
    auto right = builder.mesh(options.name + "EarRight", mirrored(ear, Axis::X), skin);

    for (auto side: {0, 1})
    {
        parts.pressedEars[side] = placeOf(side, true);
        parts.freeEars[side] = placeOf(side, false);
        parts.ears[side] = builder.add(side == 0 ? "EarLeft" : "EarRight",
                                       side == 0 ? left : right,
                                       placeOf(side, covered),
                                       root);
    }

    if (options.earStud)
    {
        auto black = builder.material("EarStud", {0.01f, 0.01f, 0.01f}, 0.25f);
        builder.add("EarStud",
                    makeSphere(0.0026f, 16),
                    black,
                    at(place + Vec3 {0.0065f, -0.0245f, 0.007f}),
                    root);
    }
}

// A row of teeth around the front of a jaw, `edge` the height they bite at.
// One closed band with shallow, shaded seams: teeth of their own, with gaps
// between them, look like fangs from below.
Primitive makeTeeth(float front, float edge, bool isUpper)
{
    static constexpr float widths[] = {0.0083f, 0.0067f, 0.0073f, 0.0066f};
    static constexpr float shares[] = {0.f, 0.14f, 0.5f, 0.86f};

    // Down the front, round the thin edge and up the back.
    struct Level
    {
        float height, out, shade;
    };

    static constexpr Level levels[] = {{1.f, 0.0016f, 0.55f},
                                       {0.65f, 0.0023f, 0.92f},
                                       {0.25f, 0.0024f, 1.f},
                                       {0.05f, 0.0019f, 0.97f},
                                       {0.f, 0.0011f, 0.80f},
                                       {0.06f, 0.0001f, 0.35f},
                                       {0.6f, -0.0014f, 0.12f}};
    constexpr auto levelCount = static_cast<int>(std::size(levels));

    struct Column
    {
        float x = 0.f;
        float seam = 0.f;
    };

    auto half = Vector<Column> {};
    auto x = 0.f;

    // Four a side: the fifth would come through the cheek.
    for (int i = 0; i < 4; ++i)
    {
        auto width = widths[i] * (isUpper ? 1.f : i > 1 ? 0.8f : 0.7f);
        auto step = width * std::cos(std::atan(2.f * 30.f * (x + 0.5f * width)));

        for (auto share: shares)
            half.add({x + share * step, share == 0.f ? 1.f : share == 0.5f ? 0.f : 0.12f});

        x += step;
    }

    half.add({x, 1.f});

    auto columns = Vector<Column> {};

    for (int i = half.size() - 1; i > 0; --i)
        columns.add({-half[i].x, half[i].seam});

    for (const auto& column: half)
        columns.add(column);

    auto mesh = Primitive {};
    auto tall = isUpper ? 0.0098f : 0.0082f;
    auto up = isUpper ? 1.f : -1.f;

    for (const auto& column: columns)
    {
        auto lean = std::atan(2.f * 30.f * column.x);
        auto foot = Vec3 {column.x, edge, front - 30.f * column.x * column.x};
        auto out = Vec3 {std::sin(lean), 0.f, std::cos(lean)};

        // The mouth is dark at its sides.
        auto light = (isUpper ? 1.f : 0.85f)
                     - (isUpper ? 0.6f : 0.7f) * smoothStep(0.006f, 0.018f, std::abs(column.x));

        for (const auto& level: levels)
        {
            auto isEdge = level.height < 0.1f ? 1.f : 0.f;
            auto shade = level.shade * light * (1.f - 0.42f * column.seam);
            auto vertex = Vertex {};
            vertex.position =
                foot + out * (level.out - 0.0005f * column.seam)
                + Vec3 {0.f, up * (level.height * tall + 0.0004f * column.seam * isEdge), 0.f};
            vertex.normal = out;
            vertex.uv0 = {column.x, level.height * tall};

            // Yellower towards the gums.
            vertex.colour = {
                shade, shade * (1.f - 0.05f * level.height), shade * (1.f - 0.14f * level.height), 1.f};
            mesh.vertices.add(vertex);
        }
    }

    for (int i = 0; i + 1 < columns.size(); ++i)
        for (int level = 0; level + 1 < levelCount; ++level)
        {
            auto a = static_cast<Index>(i * levelCount + level);
            auto b = a + 1;
            auto c = b + levelCount;
            auto d = a + levelCount;

            for (auto corner: {a, b, c, a, c, d})
                mesh.indices.add(corner);

            if (!isUpper)
                for (auto k = mesh.indices.size() - 6; k < mesh.indices.size(); k += 3)
                    std::swap(mesh.indices[k + 1], mesh.indices[k + 2]);
        }

    mesh = withTangents(withSmoothNormals(std::move(mesh), 80.f));
    mesh.bounds = boundsOf(mesh);
    return mesh;
}

Primitive makeGums(float front, float height, float radius)
{
    auto path = Vector<Vec3> {};

    for (int i = -6; i <= 6; ++i)
    {
        auto x = 0.0031f * static_cast<float>(i);
        path.add({x, height, front - 0.0008f - 30.f * x * x});
    }

    return sweep(path, radius, {.samplesPerSpan = 2, .around = 10});
}

void addMouth(StageBuilder& builder, const HeadSurface& surface, HeadParts& parts)
{
    auto enamel = dielectric("Teeth", {0.72f, 0.66f, 0.54f}, 0.28f);
    enamel.clearcoat = ClearcoatLayer {.factor = 0.6f, .roughnessFactor = 0.1f};
    auto teeth = builder.material(std::move(enamel));
    auto flesh = dielectric("Gums", {0.20f, 0.05f, 0.045f}, 0.5f);
    flesh.clearcoat = ClearcoatLayer {.factor = 0.4f, .roughnessFactor = 0.3f};
    auto gums = builder.material(std::move(flesh));

    auto line = HeadSurface::mouthLine;
    auto lips = surface.point(surface.spotAt(0.f, line)).z;
    auto front = lips - 0.0088f;

    // A spot's height is not the one in space there.
    if (parts.isSculpted)
        line -= CageSurface::mouthDrop;

    builder.add("UpperTeeth", makeTeeth(front, line - 0.0008f, true), teeth, {}, parts.root);
    builder.add("UpperGums", makeGums(front, line + 0.0128f, 0.0044f), gums, {}, parts.root);

    auto hinge = HeadSurface::jawHinge();
    parts.jaw = builder.group("Jaw", at(hinge), parts.root);
    auto back = at(-hinge);
    builder.add(
        "LowerTeeth", makeTeeth(front - 0.0026f, line - 0.0028f, false), teeth, back, parts.jaw);
    builder.add(
        "LowerGums", makeGums(front - 0.0022f, line - 0.0102f, 0.0042f), gums, back, parts.jaw);

    auto deep = 0.0016f * surface.getShape().tongueGroove;
    auto tongue = blob({0.034f, 0.0130f, 0.030f},
                       {.boxiness = 0.2f,
                        .detail = 8,
                        .deform = [deep](const Vec3& p)
                        {
                            auto groove = deep * bell(p.x, 0.004f) * smoothStep(0.f, 0.005f, p.y);
                            return Vec3 {p.x, p.y - groove + 3.f * p.z * p.z * -1.f, p.z};
                        }});
    auto tongueMaterial = gums;
    auto place = Vec3 {0.f, line - 0.0050f, front - 0.0180f};

    // Dark and low behind the lower teeth: under his lamps a wet one is a pale lump.
    if (parts.isSculpted)
    {
        auto wet = dielectric("Tongue", {0.10f, 0.025f, 0.024f}, 0.6f);
        wet.specular = EACPModels::SpecularLayer {.factor = 0.5f};
        tongueMaterial = builder.material(std::move(wet));
        place = {0.f, line - 0.0125f, front - 0.0215f};

        // Its back goes into the dark before it goes through the lining.
        for (auto& vertex: tongue.vertices)
        {
            auto light = 0.12f + 0.58f * smoothStep(-0.006f, 0.014f, vertex.position.z);
            vertex.colour = {light, light, light, 1.f};
        }
    }

    builder.add("Tongue",
                std::move(tongue),
                tongueMaterial,
                at(place - hinge, turnX(24.f)),
                parts.jaw);
}

void addBust(StageBuilder& builder, const HeadOptions& options, HeadParts& parts)
{
    parts.bust = builder.group("Bust", {}, parts.root);
    auto skin = builder.material(
        Materials::skin(builder,
                        {.tone = options.skinTone, .variation = 0.6f, .shine = options.skinShine}));
    auto shirt = builder.material(Materials::cottonJersey(builder, {0.10f, 0.105f, 0.115f}));

    auto neck = Shapes::blend({limb({0.f, -0.046f, -0.004f}, {0.f, -0.15f, -0.022f}, 0.054f, 0.062f),
                       limb({0.f, -0.004f, -0.012f}, {0.f, -0.10f, -0.012f}, 0.049f, 0.052f),
                       limb({0.020f, -0.13f, 0.030f}, {0.044f, -0.02f, -0.004f}, 0.010f, 0.012f)
                           .soft(0.02f),
                       limb({-0.020f, -0.13f, 0.030f}, {-0.044f, -0.02f, -0.004f}, 0.010f, 0.012f)
                           .soft(0.02f),
                       ball({0.f, -0.065f, 0.048f}, {0.010f, 0.014f, 0.010f}).soft(0.015f)},
                      {.cell = 0.006f});
    builder.add("Neck", std::move(neck), skin, {}, parts.bust);

    auto shoulders =
        Shapes::blend({limb({-0.15f, -0.19f, -0.03f}, {0.15f, -0.19f, -0.03f}, 0.062f),
               ball({0.f, -0.25f, -0.015f}, {0.17f, 0.12f, 0.11f}).soft(0.05f),
               limb({-0.10f, -0.155f, -0.035f}, {0.f, -0.105f, -0.035f}, 0.035f, 0.05f)
                   .soft(0.05f),
               limb({0.10f, -0.155f, -0.035f}, {0.f, -0.105f, -0.035f}, 0.035f, 0.05f)
                   .soft(0.05f),
               block({0.f, -0.45f, 0.f}, {0.6f, 0.2f, 0.4f}, 0.01f).soft(0.01f).carved()},
              {.softness = 0.05f, .cell = 0.011f});
    builder.add("Shoulders", std::move(shoulders), shirt, {}, parts.bust);
}

int trianglesSince(const EACPModels::Model& model, int firstNode)
{
    auto count = 0;

    for (int i = firstNode; i < model.nodes.size(); ++i)
        if (model.nodes[i].meshIndex >= 0)
            for (const auto& primitive: model.meshes[model.nodes[i].meshIndex].primitives)
                count += primitive.indices.size() / 3;

    return count;
}
void addAccessories(StageBuilder& builder,
                    const HeadSurface& surface,
                    const HeadOptions& options,
                    HeadParts& parts)
{
    auto sets = Vector<HeadAccessories> {accessoriesOf(options)};

    for (const auto& more: options.moreAccessories)
        sets.add(more);

    for (int i = 0; i < sets.size(); ++i)
    {
        const auto& set = sets[i];
        auto worn = HeadParts::Worn {.coversEars = coversEars(set)};
        auto hasGlasses = false;
        auto hasCable = false;

        // The same thing in an earlier set serves for this one too.
        for (int earlier = 0; earlier < i; ++earlier)
        {
            const auto& other = sets[earlier];
            const auto& ready = parts.accessories[earlier];

            if (set.glasses == other.glasses)
            {
                worn.glasses = ready.glasses;
                hasGlasses = true;
            }

            if (set.cableRoundHead == other.cableRoundHead)
            {
                worn.cable = ready.cable;
                hasCable = true;
            }

            if (set.headphones == other.headphones
                && set.headphoneWear == other.headphoneWear
                && set.headphoneCable == other.headphoneCable)
            {
                worn.headphones = ready.headphones;
                worn.cableAnchor = ready.cableAnchor;
                worn.cups[0] = ready.cups[0];
                worn.cups[1] = ready.cups[1];
            }
        }

        if (!hasGlasses)
            worn.glasses = addGlasses(builder, surface, set.glasses, parts.root);

        if (!hasCable && set.cableRoundHead)
            worn.cable = addCableRoundHead(builder, surface, parts.root);

        if (!worn.headphones.isValid() && set.headphones != HeadphoneStyle::None)
        {
            auto isLoose = set.headphoneWear == HeadphoneWear::RoundNeck;
            auto wearing = options;
            wearing.headphones = set.headphones;
            wearing.headphoneWear = set.headphoneWear;
            wearing.headphoneCable = set.headphoneCable;
            auto made = HeadParts {};
            made.root = isLoose && options.collar.isValid() ? options.collar : parts.root;
            addHeadphones(builder, wearing, made);
            worn.headphones = made.headphones;
            worn.cableAnchor = made.cableAnchor;
            worn.cups[0] = made.cups[0];
            worn.cups[1] = made.cups[1];
        }

        parts.accessories.add(worn);
    }

    const auto& first = parts.accessories[0];
    parts.glasses = first.glasses;
    parts.headphones = first.headphones;
    parts.cableAnchor = first.cableAnchor;
    parts.cups[0] = first.cups[0];
    parts.cups[1] = first.cups[1];
}

// The upper lid at rest covers the top of the iris: with all of it in view the
// eyes stare. Only a pose with wide lids shows it.
HeadShape relaxed(HeadShape shape)
{
    shape.heavyLids = 0.6f + 0.4f * shape.heavyLids;
    return shape;
}

// Of the triangles as made: the face itself keeps all of its own, for it moves,
// and the eyes and lashes have none to spare.
float shareOf(const std::string& mesh)
{
    if (mesh.starts_with("Face") || mesh.starts_with("Lashes")
        || mesh.find("Eye") != std::string::npos)
        return 1.f;

    return mesh.starts_with("Hair") || mesh == "Ringlets" ? 0.6f : 0.5f;
}
} // namespace

HeadAccessories accessoriesOf(const HeadOptions& options)
{
    return {.glasses = options.glasses,
            .headphones = options.headphones,
            .headphoneWear = options.headphoneWear,
            .headphoneCable = options.headphoneCable,
            .cableRoundHead = options.cableRoundHead};
}

void showAccessories(StagePose& pose, const HeadParts& head, int index)
{
    if (head.accessories.size() < 2)
        return;

    auto forEach = [](const HeadParts::Worn& worn, auto&& act)
    {
        for (auto node: {worn.glasses, worn.headphones, worn.cable})
            if (node.isValid())
                act(node);
    };

    for (const auto& worn: head.accessories)
        forEach(worn, [&](NodeHandle node) { pose.hide(node); });

    const auto& chosen =
        head.accessories[std::clamp(index, 0, head.accessories.size() - 1)];
    forEach(chosen, [&](NodeHandle node) { pose.show(node); });

    for (auto side: {0, 1})
        pose.place(head.ears[side],
                   chosen.coversEars ? head.pressedEars[side] : head.freeEars[side]);
}

HeadParts addHead(StageBuilder& builder,
                  const HeadOptions& options,
                  const TRS& placement,
                  NodeHandle parent)
{
    auto firstNode = builder.getModel().nodes.size();
    auto firstMesh = builder.getModel().meshes.size();
    auto parts = HeadParts {};
    parts.root = builder.group(options.name, placement, parent);

    auto surface = HeadSurface {relaxed(options.shape), options.age};
    auto net = SkinNet {surface};
    parts.isSculpted = surface.getCage() != nullptr;
    parts.jawDegrees = parts.isSculpted ? cageJawDegrees : HeadSurface::jawDegrees;
    auto skin =addPaintedSkin(builder, surface, net.getLines(), options);
    parts.lowerFace.add(
        addOnFace(builder, "FaceLower", net.mesh(FaceRegion::Lower, 0), skin, parts.root));

    if (parts.isSculpted)
        parts.lowerFace.add(addOnFace(builder,
                                      "FaceMouthLining",
                                      net.mesh(FaceRegion::Lower, 0, true),
                                      addLiningMaterial(builder),
                                      parts.root));

    for (auto side: {0, 1})
        parts.upperFace[side].add(addOnFace(builder,
                                            side == 0 ? "FaceUpperLeft" : "FaceUpperRight",
                                            net.mesh(FaceRegion::Upper, side),
                                            skin,
                                            parts.root));

    addEars(builder, surface, net, skin, options, parts);
    addEyes(builder, surface, options, parts);
    addMouth(builder, surface, parts);
    addBrowsAndLashes(builder, surface, options, parts);
    addFacialHair(builder, surface, options, parts);

    // The hair lies flat enough for all that is ever put over it.
    auto combed = options;

    for (const auto& more: options.moreAccessories)
        if (coversEars(more))
        {
            combed.headphones = more.headphones;
            combed.headphoneWear = more.headphoneWear;
        }

    addHair(builder, surface, combed, parts.root);
    addAccessories(builder, surface, options, parts);

    auto lips = surface.point(surface.spotAt(0.f, HeadSurface::mouthLine));
    parts.mouthAnchor = builder.group("MouthAnchor", at(lips), parts.root);

    auto& meshes = builder.getModel().meshes;

    for (int i = firstMesh; i < meshes.size(); ++i)
        for (auto& primitive: meshes[i].primitives)
            if (auto share = shareOf(meshes[i].name); share < 1.f)
                primitive = lightened(std::move(primitive), share, 0.00015f);

    parts.triangles = trianglesSince(builder.getModel(), firstNode);

    if (options.bust)
        addBust(builder, options, parts);

    return parts;
}

Vec3 skinPaintNear(const HeadSurface& surface,
                   const HeadOptions& options,
                   const SkinSpot& spot)
{
    auto sum = Vec3 {};

    for (auto aside: {-1.4f, 0.f, 1.4f})
        for (auto up: {-0.0013f, 0.0013f})
        {
            auto next = spot;
            next.azimuth += aside;

            if (spot.under <= 0.f)
                next.height += up;

            sum += surface.getCage() != nullptr
                       ? skinDetailAt(surface, options, next, surface.point(next)).colour
                       : paintAt(surface, options, next).colour;
        }

    auto mean = sum / 6.f;
    const auto& tone = options.skinTone;
    return {mean.x / tone.x, mean.y / tone.y, mean.z / tone.z};
}
} // namespace Avenger::Characters
