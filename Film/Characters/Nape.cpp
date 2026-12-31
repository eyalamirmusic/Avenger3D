#include "Film/Characters/Nape.h"

#include "Film/Characters/NeckFold.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Characters
{
namespace
{
constexpr auto toDegrees = 180.f / std::numbers::pi_v<float>;

// Traced light sees a skin as it is built, not as it is posed. So it is built as
// a speck inside the chest, which its joints blow up again.
constexpr auto speck = 0.05f;

constexpr auto columns = 72;
constexpr auto stride = columns + 1;

// The first of them goes down inside the shirt.
constexpr auto rows = 30;

float smoothStep(float from, float to, float value)
{
    auto share = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

// One line up the skin, at an angle from the front, from the chest's joint.
class NapeLine
{
public:
    NapeLine(const NapeOptions& options,
             const HeadSurface& skull,
             const BodySkeleton& skeleton,
             float azimuthToUse)
        : azimuth(azimuthToUse)
        , off(std::abs(azimuthToUse))
        , form(skeleton)
        , scale(skeleton.scale)
        , neck(skeleton.bindOf(Joint::Neck).translation)
        , head(neck + skeleton.bindOf(Joint::Head).translation)
        , inFront(smoothStep(110.f, 66.f, off))
    {
        const auto& outfit = options.outfit;
        auto edge = collarEdge(outfit.shirt);
        auto outwards = Vec3 {std::sin(azimuth / toDegrees), 0.f, std::cos(azimuth / toDegrees)};
        auto onShirt = [&](float under, float inside)
        {
            return pointOnShirt(skeleton, outfit, azimuth, edge - under)
                   - outwards * inside * scale;
        };

        hidden = onShirt(0.034f, 0.013f);
        start = onShirt(0.007f, 0.0055f);
        startWay = normalize(onShirt(0.f, 0.0055f) - onShirt(0.014f, 0.0055f));

        // On the skull behind, low on the neck in front.
        headSpot = {.azimuth = azimuth,
                    .height = std::lerp(0.016f, 0.036f, smoothStep(105.f, 160.f, off))};
        auto higher = headSpot;
        auto lower = headSpot;
        higher.height += 0.003f;
        lower.height -= 0.003f;
        headNormal = skull.normal(headSpot);
        auto onHead = head + skull.point(headSpot) * scale;
        auto headWay = normalize(skull.point(higher) - skull.point(lower));

        constexpr auto throat = 0.42f;
        auto onNeck = neck + neckPoint(throat) * scale;
        auto neckWay = normalize(neckPoint(throat + 0.05f) - neckPoint(throat - 0.05f));
        end = lerp(onHead, onNeck, inFront) - outwards * 0.012f * inFront * (1.f - inFront);
        endWay = normalize(lerp(headWay, neckWay, inFront));
        reach = length(end - start);
    }

    Vec3 at(float up) const
    {
        if (up < 0.f)
            return hidden;

        auto t = up;
        auto t2 = t * t;
        auto t3 = t2 * t;
        auto point = start * (2.f * t3 - 3.f * t2 + 1.f)
                     + startWay * (0.95f * reach * (t3 - 2.f * t2 + t))
                     + end * (3.f * t2 - 2.f * t3)
                     + endWay * (0.8f * reach * (t3 - t2));
        auto outwards = Vec3 {std::sin(azimuth / toDegrees), 0.f, std::cos(azimuth / toDegrees)};

        // Never under the plain neck, but for the upper edge, which goes under
        // the skin it lies on.
        auto away = form.distance((point - head) / scale);
        auto cover = smoothStep(0.97f, 0.88f, t);
        point += outwards * (std::max(0.0018f - away, 0.f) * cover * scale);
        point += outwards * (relief(t) * scale);
        return point - outwards * (0.0016f * smoothStep(0.88f, 1.f, t) * scale);
    }

    // Rolls of skin, once the head is thrown back.
    Vec3 rolled(float up) const
    {
        auto outwards = Vec3 {std::sin(azimuth / toDegrees), 0.f, std::cos(azimuth / toDegrees)};
        auto wavy = up + 0.02f * uneven(5.f);
        auto roll = std::cos((wavy - 0.47f) / 0.17f * 2.f * std::numbers::pi_v<float>);
        auto inside = smoothStep(0.2f, 0.34f, wavy) * smoothStep(0.86f, 0.72f, wavy);
        return outwards * (0.0040f * (0.6f + roll) * inside * behind(62.f) * scale);
    }

    // The two creases that stay.
    float creaseAt(float up) const
    {
        auto wavy = up + 0.018f * uneven(6.f) - 0.03f * behind(40.f);
        return behind(50.f) * (bell(wavy - 0.46f, 0.050f) + 0.8f * bell(wavy - 0.68f, 0.048f));
    }

    Vec3 colourAt(float up, const HeadSurface& skull, const HeadOptions& options) const
    {
        auto spot = headSpot;
        spot.height -= 0.055f * (1.f - std::max(up, 0.f));
        spot.height = std::max(spot.height, HeadSurface::jawLine);
        auto painted = skinPaintNear(skull, options, spot);
        auto share = smoothStep(0.25f, 0.85f, up) * (1.f - inFront);

        // Weathered by the sun above the collar.
        auto plain = lerp(Vec3 {1.f, 1.f, 1.f}, Vec3 {0.90f, 0.72f, 0.69f}, behind(80.f));
        auto colour = lerp(plain, painted, share);
        return colour * lerp(Vec3 {1.f, 1.f, 1.f}, Vec3 {0.80f, 0.70f, 0.68f}, creaseAt(up));
    }

    // Of the skin that the upper edge goes into.
    Vec3 edgeNormal() const
    {
        auto round = Vec3 {std::sin(azimuth / toDegrees), 0.f, std::cos(azimuth / toDegrees)};
        return normalize(lerp(headNormal, round, inFront));
    }

    float headShare(float up) const
    {
        return smoothStep(0.30f, 0.92f, up) * (1.f - inFront);
    }

    static float chestShare(float up) { return 1.f - smoothStep(0.02f, 0.45f, up); }

private:
    // 1 at the back's middle, a third at `width` degrees from it.
    float behind(float width) const { return bell(180.f - off, width); }

    // -1 to 1, in whole waves around: the first and last line are one and the
    // same, and would part otherwise.
    float uneven(float waves) const { return std::sin(waves * azimuth / toDegrees); }

    // From the neck's joint, `up` it from 0 to 1.
    Vec3 neckPoint(float up) const
    {
        auto wide = std::lerp(form.lowWidth, form.topWidth, up);
        auto deep = std::lerp(form.lowDepth, NeckForm::topDepth, up);
        auto out = NeckForm::relief(azimuth, up);
        return {(wide + out) * std::sin(azimuth / toDegrees),
                form.length * up,
                (deep + out) * std::cos(azimuth / toDegrees) + NeckForm::topForward * up};
    }

    // The trapezius to both sides of the spine, and its last bone at the collar.
    float relief(float up) const
    {
        auto middle = smoothStep(0.f, 0.2f, up) * smoothStep(1.f, 0.7f, up);
        auto muscle = bell(180.f - off - 24.f, 15.f);
        auto groove = bell(180.f - off, 9.f);
        auto bone = bell(180.f - off, 10.f) * bell(up - 0.12f, 0.12f);
        return middle * (0.0026f * muscle - 0.0016f * groove) + 0.0028f * bone
               - 0.0007f * creaseAt(up);
    }

    float azimuth;
    float off;
    NeckForm form;
    float scale;
    Vec3 neck, head;
    float inFront;
    Vec3 hidden, start, startWay, end, endWay, headNormal;
    float reach = 0.f;
    SkinSpot headSpot;
};

float shareOf(int row)
{
    return static_cast<float>(row - 1) / static_cast<float>(rows - 1);
}

Vector<Vec3> normalsOf(const Vector<Vec3>& points)
{
    auto result = Vector<Vec3> {};

    for (int row = 0; row <= rows; ++row)
        for (int column = 0; column < stride; ++column)
        {
            // The first and the last column are the same line.
            auto left = column == 0 ? columns - 1 : column - 1;
            auto right = column == columns ? 1 : column + 1;
            auto across = points[row * stride + right] - points[row * stride + left];
            auto up = points[std::min(row + 1, rows) * stride + column]
                      - points[std::max(row - 1, 0) * stride + column];
            result.add(normalize(cross(across * 1e3f, up * 1e3f)));
        }

    return result;
}
} // namespace

NodeHandle addNape(StageBuilder& builder,
                   const NapeOptions& options,
                   const BodySkeleton& skeleton,
                   const PerJoint<NodeHandle>& joints)
{
    auto skull = HeadSurface {options.head.shape, options.head.age};
    auto lines = std::vector<NapeLine> {};

    for (int column = 0; column < stride; ++column)
        lines.emplace_back(options,
                           skull,
                           skeleton,
                           360.f * static_cast<float>(column) / columns - 180.f);

    auto points = Vector<Vec3> {};
    auto rolled = Vector<Vec3> {};

    for (int row = 0; row <= rows; ++row)
        for (const auto& line: lines)
        {
            auto up = shareOf(row);
            auto point = line.at(up);
            points.add(point);
            rolled.add(point + (row > 0 ? line.rolled(up) : Vec3 {}));
        }

    auto normals = normalsOf(points);
    auto rolledNormals = normalsOf(rolled);
    auto middle = skeleton.bindOf(Joint::Neck).translation;
    auto mesh = Primitive {};
    auto folds = EACPModels::MorphTarget {};

    for (int i = 0; i < points.size(); ++i)
    {
        const auto& line = lines[static_cast<std::size_t>(i % stride)];
        auto up = shareOf(i / stride);
        auto vertex = EACPModels::Vertex {};
        auto edge = smoothStep(0.72f, 0.97f, up);
        auto colour = line.colourAt(up, skull, options.head);
        vertex.position = (points[i] - middle) * speck;
        vertex.normal = normalize(lerp(normals[i], line.edgeNormal(), edge));
        vertex.uv0 = {0.36f * static_cast<float>(i % stride) / columns, 0.09f * up};
        vertex.uv1 = vertex.uv0;
        vertex.colour = {colour.x, colour.y, colour.z, 1.f};

        auto ofHead = line.headShare(up);
        auto ofChest = NapeLine::chestShare(up) * (1.f - ofHead);
        vertex.joints[0] = 0;
        vertex.joints[1] = 1;
        vertex.joints[2] = 2;
        vertex.joints[3] = 0;
        vertex.weights = {ofChest, 1.f - ofChest - ofHead, ofHead, 0.f};
        mesh.vertices.add(vertex);
        folds.positions.add((rolled[i] - points[i]) * speck);
        folds.normals.add(rolledNormals[i] - normals[i]);
    }

    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
        {
            auto low = static_cast<std::uint32_t>(row * stride + column);
            auto high = low + static_cast<std::uint32_t>(stride);

            for (auto index: {low, low + 1, high + 1, low, high + 1, high})
                mesh.indices.add(index);
        }

    mesh = Shapes::withTangents(std::move(mesh));
    mesh.morphTargets.add(std::move(folds));
    mesh.bounds = Shapes::boundsOf(mesh);

    auto material = builder.material(Materials::skin(
        builder,
        {.tone = options.head.skinTone, .variation = 0.6f, .shine = options.skinShine}));
    auto node = builder.add(
        "Nape", std::move(mesh), material, {}, joints[indexOf(Joint::Chest)]);

    auto skin = EACPModels::Skin {};
    skin.name = "Nape";

    auto addJoint = [&](Joint joint, const Vec3& place)
    {
        skin.joints.add(joints[indexOf(joint)].index);
        skin.inverseBindMatrices.add(Mat4::translation(middle - place)
                                     * Mat4::scale(1.f / speck));
    };

    addJoint(Joint::Chest, {});
    addJoint(Joint::Neck, middle);
    addJoint(Joint::Head, middle + skeleton.bindOf(Joint::Head).translation);

    auto weights = Vector<float> {};
    weights.resize(1, 0.f);
    auto& model = builder.getModel();
    auto& added = model.nodes[node.index];
    added.weights = weights;
    added.skinIndex = model.skins.size();
    model.meshes[added.meshIndex].weights = weights;
    model.skins.add(std::move(skin));
    return node;
}

void applyNape(StagePose& stage, NodeHandle nape, const Quat& head)
{
    auto ahead = head * Vec3 {0.f, 0.f, 1.f};
    auto back = std::atan2(ahead.y, std::hypot(ahead.x, ahead.z)) * toDegrees;
    stage.setMorphWeight(nape, 0, smoothStep(3.f, 24.f, back));
}
} // namespace Avenger::Characters
