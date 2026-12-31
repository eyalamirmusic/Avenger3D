#include "Film/Characters/NeckFold.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;

// A turn of the head that the fold is modelled at, down being positive.
struct Turn
{
    float pitch = 0.f;

    // If not, the fold lies just under the skin of head and neck there: it grows
    // out of them from this turn on. The mesh as built is too far below the skin
    // for that, halfway to it the fold would cut through the neck.
    bool isMelted = true;

    // Modelled with the jaw shut and open, not only shut.
    bool hasOpenJaw = true;
};

// All of the 8 morph targets a mesh can have. At smaller turns there is no fold:
// the crease is where it should be then, and a soft one only blurs the shadow of
// the jaw.
constexpr auto turns = std::array {Turn {.pitch = -40.f},
                                   Turn {.pitch = -21.f},
                                   Turn {.pitch = -13.f, .isMelted = false},
                                   Turn {.pitch = 11.f, .isMelted = false, .hasOpenJaw = false},
                                   Turn {.pitch = 24.f, .hasOpenJaw = false}};
constexpr auto forwardTurn = turns[1];
constexpr auto targetCount = 8;

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

float hump(float value)
{
    return std::exp(-value * value);
}

// The lower half of a head as points on its skin, to measure distances from.
class HeadSkin
{
public:
    HeadSkin(const HeadOptions& options, float jaw, bool isPainted)
        : hasNape(options.strongNeck)
    {
        auto surface = HeadSurface {options.shape, options.age};
        auto face = FaceShape {.jaw = jaw};
        constexpr auto around = 72;

        auto addRow = [&](float height, float under)
        {
            for (int i = 0; i < around; ++i)
            {
                auto spot = SkinSpot {.azimuth = 360.f * static_cast<float>(i) / around - 180.f,
                                      .height = height,
                                      .under = under,
                                      .isUpper = false};
                auto at = [&](float azimuth, float up)
                {
                    auto next = spot;
                    next.azimuth += azimuth;

                    // Upwards is towards the jaw line below it.
                    if (under > 0.f)
                        next.under -= up;
                    else
                        next.height += 0.03f * up;

                    return surface.point(next, face);
                };

                auto across = at(1.f, 0.f) - at(-1.f, 0.f);
                auto upwards = at(0.f, 0.03f) - at(0.f, -0.03f);
                samples.add({at(0.f, 0.f),
                             normalize(cross(across * 1e3f, upwards * 1e3f)),
                             isPainted ? skinPaintNear(surface, options, spot)
                                       : Vec3 {1.f, 1.f, 1.f}});
            }
        };

        for (auto under: {1.f, 0.85f, 0.7f, 0.55f, 0.4f, 0.27f, 0.15f, 0.06f})
            addRow(HeadSurface::jawLine, under);

        for (auto height = HeadSurface::jawLine; height < 0.056f; height += 0.006f)
            addRow(height, 0.f);
    }

    struct Reading
    {
        float distance = 0.f;
        Vec3 normal;

        // The paint's, times the skin tone.
        Vec3 colour;
    };

    // From the planes of the nearest points, the nearer the more.
    Reading at(const Vec3& point) const
    {
        constexpr auto reach = 0.0065f;
        auto nearest = 1e9f;

        for (const auto& sample: samples)
        {
            auto away = point - sample.position;
            nearest = std::min(nearest, dot(away, away));
        }

        auto result = Reading {};
        auto total = 0.f;

        for (const auto& sample: samples)
        {
            auto away = point - sample.position;
            auto further = (dot(away, away) - nearest) / (reach * reach);

            if (further > 6.f)
                continue;

            auto weight = std::exp(-further);
            total += weight;
            result.distance += weight * dot(away, sample.normal);
            result.normal += sample.normal * weight;
            result.colour += sample.colour * weight;
        }

        result.distance /= total;
        result.normal = normalize(result.normal);
        result.colour = result.colour / total;
        return result;
    }

    // Nape.h has a skin of its own there: this one stays in front of it.
    bool hasNape = false;

private:
    struct Sample
    {
        Vec3 position;
        Vec3 normal;
        Vec3 colour;
    };

    Vector<Sample> samples;
};

// Head and neck melted together, seen from the neck's top.
class Melted
{
public:
    Melted(const NeckForm& neckToUse, const HeadSkin& headToUse, const Turn& turn)
        : neck(neckToUse)
        , head(headToUse)
        , pitch(turn.pitch)
        , toHead(turnX(-turn.pitch))
        , softness(turn.isMelted ? softest : 0.f)
    {
    }

    // Out of sight under the neck's skin alone. Traced light sees a mesh as it
    // is built, and the jaw's form would throw shadows once the head turns.
    static Melted hidden(const NeckForm& neck, const HeadSkin& head)
    {
        auto result = Melted {neck, head, Turn {}};
        result.isHidden = true;
        return result;
    }

    float at(const Vec3& point) const
    {
        auto b = neck.distance(point);

        if (isHidden)
            return b + 0.006f;

        auto a = head.at(toHead * point).distance;
        auto share = shareAt(point);
        return std::min(a, b) - swellOf(a - b, softness * share) + depth
               + 0.0015f * (1.f - share);
    }

    // How far the melted skin is above that of head and neck.
    float swellAt(const Vec3& point) const
    {
        auto between = head.at(toHead * point).distance - neck.distance(point);
        return swellOf(between, softness * shareAt(point));
    }

    // That of the skin it comes out of, head or neck, so that its rim does not
    // show, and from the one to the other across the crease. Also where the fold
    // is not melted: the turns between are a mix of both.
    Vec3 normalAt(const Vec3& point) const
    {
        auto reading = head.at(toHead * point);
        auto away = neck.distance(point);
        auto between = reading.distance - away;

        constexpr auto near = 0.001f;
        auto ofNeck =
            normalize(Vec3 {neck.distance(point + Vec3 {near, 0.f, 0.f}) - away,
                            neck.distance(point + Vec3 {0.f, near, 0.f}) - away,
                            neck.distance(point + Vec3 {0.f, 0.f, near}) - away}
                      * 1e3f);
        auto ofHead = toHead.conjugate() * reading.normal;
        auto swell = swellOf(between, softest * shareAt(point));
        auto other = 0.5f * smoothStep(softness > 0.f ? 0.0025f : 0.006f, 0.009f, swell);
        return normalize(lerp(ofNeck, ofHead, between < 0.f ? 1.f - other : other));
    }

    // Where the ray leaves the skin for the first time. `share` goes from the
    // neck, 0, to the head, 1, and the rays turn with it.
    Vec3 leaving(float azimuth, float share) const
    {
        auto front = 0.5f + 0.5f * std::cos(azimuth / toDegrees);
        auto low = -50.f - 10.f * front * std::clamp(pitch / 30.f, 0.f, 1.f);
        auto high = 33.f - 54.f * smoothStep(75.f, 25.f, azimuth);
        auto ray = turnX(pitch * smoothStep(0.f, 1.f, share)) * turnY(azimuth)
                   * turnX(-(low + (high - low) * share)) * Vec3 {0.f, 0.f, 1.f};
        auto along = [&](float distance) { return centre + ray * distance; };

        // It is nowhere outside while it is well inside the neck.
        auto inside = 0.022f;

        while (inside < 0.12f && neck.distance(along(inside + step)) < -0.008f)
            inside += step;

        while (inside < 0.12f && at(along(inside + step)) < 0.f)
            inside += step;

        auto outside = inside + step;

        for (int i = 0; i < 8; ++i)
        {
            auto middle = 0.5f * (inside + outside);
            (at(along(middle)) < 0.f ? inside : outside) = middle;
        }

        return along(0.5f * (inside + outside));
    }

    // From the neck's plain skin to the head's painted one.
    Vec3 colourAt(const Vec3& point) const
    {
        auto reading = head.at(toHead * point);
        auto share = smoothStep(-0.02f, 0.012f, neck.distance(point) - reading.distance);
        return lerp(Vec3 {1.f, 1.f, 1.f}, reading.colour, share);
    }

private:
    static float swellOf(float between, float soft)
    {
        if (soft < 1e-5f)
            return 0.f;

        auto closeness = std::max(soft - std::abs(between), 0.f) / soft;
        return 0.25f * closeness * closeness * soft;
    }

    // Where the two melt: not on the face, at the ears, under the hair of the
    // nape or in the collar. A head bowed forward opens the nape.
    float shareAt(const Vec3& point) const
    {
        auto onHead = toHead * point;
        auto nape = head.hasNape ? -0.012f : pitch > 0.f ? -0.038f : -0.050f;
        return smoothStep(0.074f, 0.028f, onHead.z)
               * smoothStep(0.034f, 0.000f, onHead.y)
               * smoothStep(nape, nape + 0.032f, point.z)
               * smoothStep(-0.084f, -0.046f, point.y);
    }

    static constexpr auto step = 0.003f;
    static constexpr auto centre = Vec3 {0.f, -0.012f, -0.004f};

    const NeckForm& neck;
    const HeadSkin& head;
    float pitch;
    Quat toHead;
    static constexpr auto softest = 0.036f;
    float softness = softest;
    bool isHidden = false;

    // Where it hardly swells it is under the skin of head and neck, which would
    // else come through in patches.
    float depth = 0.0012f;
};

class FoldNet
{
public:
    static Vector<Vec3> points(const Melted& melted)
    {
        auto result = Vector<Vec3> {};
        result.resize((rows + 1) * stride);

        for (int row = 0; row <= rows; ++row)
            for (int column = 0; column <= half; ++column)
            {
                auto azimuth = widest * static_cast<float>(column) / half;
                auto point =
                    melted.leaving(azimuth, static_cast<float>(row) / static_cast<float>(rows));
                result[indexOf(half + column, row)] = point;
                point.x = -point.x;
                result[indexOf(half - column, row)] = point;
            }

        return result;
    }

    // Evens out small bumps, which a low light would show, where `amounts` (0 to
    // 1) lets it.
    static Vector<Vec3> smoothed(Vector<Vec3> points, const Vector<float>& amounts)
    {
        for (int pass = 0; pass < 6; ++pass)
        {
            auto before = points;

            for (int row = 1; row < rows; ++row)
                for (int column = 1; column + 1 < stride; ++column)
                {
                    auto i = indexOf(column, row);
                    auto mean = (before[i - 1] + before[i + 1] + before[i - stride]
                                 + before[i + stride])
                                * 0.25f;
                    points[i] = lerp(before[i], mean, 0.6f * amounts[i]);
                }
        }

        return points;
    }

    static Vector<Vec3> normals(const Vector<Vec3>& points)
    {
        auto result = Vector<Vec3> {};

        for (int row = 0; row <= rows; ++row)
            for (int column = 0; column < stride; ++column)
            {
                auto across = points[indexOf(std::min(column + 1, stride - 1), row)]
                              - points[indexOf(std::max(column - 1, 0), row)];
                auto up = points[indexOf(column, std::min(row + 1, rows))]
                          - points[indexOf(column, std::max(row - 1, 0))];
                result.add(normalize(cross(across * 1e3f, up * 1e3f)));
            }

        return result;
    }

    static Primitive mesh(const Vector<Vec3>& points, const Vector<Vec3>& colours)
    {
        auto result = Primitive {};
        auto facing = normals(points);

        for (int i = 0; i < points.size(); ++i)
        {
            auto vertex = EACPModels::Vertex {};
            auto column = i % stride - half;
            vertex.position = points[i];
            vertex.normal = facing[i];
            vertex.uv0 = {0.055f * widest / toDegrees * static_cast<float>(column) / half,
                          0.005f * static_cast<float>(i / stride)};
            vertex.uv1 = vertex.uv0;
            vertex.colour = {colours[i].x, colours[i].y, colours[i].z, 1.f};
            result.vertices.add(vertex);
        }

        for (int row = 0; row < rows; ++row)
            for (int column = 0; column + 1 < stride; ++column)
            {
                auto low = static_cast<std::uint32_t>(indexOf(column, row));
                auto high = low + static_cast<std::uint32_t>(stride);

                for (auto index: {low, low + 1, high + 1, low, high + 1, high})
                    result.indices.add(index);
            }

        return Shapes::withTangents(std::move(result));
    }

private:
    static int indexOf(int column, int row) { return row * stride + column; }

    // No finer: the second man has little left of his triangle budget.
    static constexpr auto half = 20;
    static constexpr auto stride = 2 * half + 1;
    static constexpr auto rows = 18;
    static constexpr auto widest = 140.f;
};

Primitive makeFold(const HeadOptions& options, const NeckForm& neck)
{
    auto shut = HeadSkin {options, 0.f, true};
    auto open = HeadSkin {options, 1.f, false};
    auto rest = FoldNet::points(Melted::hidden(neck, shut));

    // The colours of a head pushed forward, which shows most of it.
    auto forward = Melted {neck, shut, forwardTurn};
    auto colours = Vector<Vec3> {};

    for (const auto& point: FoldNet::points(forward))
        colours.add(forward.colourAt(point));

    auto mesh = FoldNet::mesh(rest, colours);
    auto restNormals = FoldNet::normals(rest);
    auto bounds = Shapes::boundsOf(mesh);

    for (const auto& turn: turns)
        for (const auto* head: {&shut, &open})
        {
            if (head == &open && !turn.hasOpenJaw)
                continue;

            auto melted = Melted {neck, *head, turn};
            auto points = FoldNet::points(melted);
            auto own = Vector<float> {};

            for (const auto& point: points)
                own.add(smoothStep(0.0012f, 0.0055f, melted.swellAt(point)));

            points = FoldNet::smoothed(std::move(points), own);
            auto normals = FoldNet::normals(points);
            auto target = EACPModels::MorphTarget {};

            for (int i = 0; i < points.size(); ++i)
            {
                // Its own only well above the skin, away from its rim.
                auto share = smoothStep(0.003f, 0.007f, melted.swellAt(points[i]));
                auto normal = normalize(lerp(melted.normalAt(points[i]), normals[i], share));
                bounds.include(points[i]);
                target.positions.add(points[i] - rest[i]);
                target.normals.add(normal - restNormals[i]);
            }

            mesh.morphTargets.add(std::move(target));
        }

    mesh.bounds = bounds;
    return mesh;
}
} // namespace

NeckForm::NeckForm(const BodySkeleton& skeleton)
    : length(skeleton.bindOf(Joint::Head).translation.y / skeleton.scale)
{
    auto wide = 1.f + 0.12f * (skeleton.girth / skeleton.scale - 1.f) / 0.13f;
    lowWidth = 0.056f * wide;
    lowDepth = 0.056f * wide;
    topWidth = 0.054f * wide;
}

float NeckForm::relief(float angle, float up)
{
    auto off = std::abs(std::remainder(angle, 360.f));
    auto muscle = hump((off - 28.f - 38.f * up) / 13.f);
    auto throat = hump(off / 14.f) * hump((up - 0.55f) / 0.35f);
    return 0.0018f * muscle + 0.0022f * throat;
}

float NeckForm::distance(const Vec3& point) const
{
    // Its top is a dome, inside the head.
    constexpr auto domeHeight = 0.039f;
    auto up = std::clamp(1.f + point.y / length, 0.f, 1.f);
    auto z = point.z + headForward - topForward * up;
    auto across = point.x / std::lerp(lowWidth, topWidth, up);
    auto along = z / std::lerp(lowDepth, topDepth, up);
    auto over = std::max(point.y, 0.f) / domeHeight;
    auto share = std::sqrt(across * across + along * along + over * over);
    return 0.055f * (share - 1.f) - relief(std::atan2(point.x, z) * toDegrees, up);
}

NodeHandle addNeckFold(StageBuilder& builder,
                       const NeckFoldOptions& options,
                       const BodySkeleton& skeleton,
                       NodeHandle neck)
{
    auto skin = builder.material(Materials::skin(
        builder,
        {.tone = options.head.skinTone, .variation = 0.6f, .shine = options.skinShine}));
    auto weights = Vector<float> {};
    weights.resize(targetCount, 0.f);

    auto node = builder.add("NeckFold",
                            makeFold(options.head, NeckForm {skeleton}),
                            skin,
                            at(skeleton.bindOf(Joint::Head).translation, {}, skeleton.scale),
                            neck);
    auto& model = builder.getModel();
    model.nodes[node.index].weights = weights;
    model.meshes[model.nodes[node.index].meshIndex].weights = weights;
    return node;
}

void applyNeckFold(StagePose& stage, NodeHandle fold, const Quat& head, float jawOpen)
{
    // The neck is round enough for the fold to go around it with the face. A
    // head laid on its side has none.
    auto ahead = head * Vec3 {0.f, 0.f, 1.f};
    auto flat = std::hypot(ahead.x, ahead.z);
    auto yaw = std::atan2(ahead.x, ahead.z) * toDegrees;
    auto pitch = -std::atan2(ahead.y, flat) * toDegrees;
    auto side = (turnY(yaw) * turnX(pitch)).conjugate() * head * Vec3 {1.f, 0.f, 0.f};
    auto roll = std::abs(std::atan2(side.y, side.x)) * toDegrees;
    pitch = std::clamp(pitch, turns.front().pitch, turns.back().pitch)
            * smoothStep(30.f, 14.f, roll);

    // Between the two turns where it is all under the skin.
    auto isUnderSkin = [&](const Turn& turn, const Turn& next)
    { return !turn.isMelted && !next.isMelted && pitch >= turn.pitch && pitch <= next.pitch; };

    if (std::adjacent_find(turns.begin(), turns.end(), isUnderSkin) != turns.end())
    {
        stage.hide(fold);
        return;
    }

    stage.show(fold);
    auto placement = stage.rest(fold);
    placement.rotation = turnY(yaw);
    stage.place(fold, placement);

    // Between the two nearest turns.
    auto jaw = std::clamp(jawOpen, 0.f, 1.f);
    auto target = 0;

    for (int i = 0; i < static_cast<int>(turns.size()); ++i)
    {
        auto here = turns[i].pitch;
        auto below = i == 0 ? here : turns[i - 1].pitch;
        auto above = i + 1 == static_cast<int>(turns.size()) ? here : turns[i + 1].pitch;
        auto next = pitch < here ? below : above;
        auto share = next == here ? 1.f : std::max(0.f, 1.f - (pitch - here) / (next - here));
        auto open = turns[i].hasOpenJaw ? jaw : 0.f;
        stage.setMorphWeight(fold, target++, share * (1.f - open));

        if (turns[i].hasOpenJaw)
            stage.setMorphWeight(fold, target++, share * open);
    }
}
} // namespace Avenger::Characters
