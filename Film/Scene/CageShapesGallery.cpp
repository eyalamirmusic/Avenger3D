#include "Film/Characters/CageShapes.h"
#include "Film/Characters/CastHeads.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

// The cage face's expressions, 0.6 m apart: each one alone at full strength in the
// order of CageShape, then sums that singing uses, then four moments of the film.
namespace Avenger
{
namespace
{
using namespace Characters;

struct Shown
{
    FacePose face;
    float teethBared = 0.f;
};

// `face.jawOpen` is in units of cageJawDegrees here.
constexpr Shown sums[] = {
    {{.jawOpen = 1.f, .mouthWide = 1.f}},
    {{.jawOpen = 1.f, .mouthRound = 1.f}},
    {{.smile = 1.f, .lids = {1.f, 1.f}}},
    {{.jawOpen = 1.f, .strain = 1.f}},

    // Round mouths: "oh" wide and small, the way to it, "oo".
    {{.jawOpen = 0.9f, .mouthRound = 1.f}},
    {{.jawOpen = 0.5f, .mouthRound = 1.f}},
    {{.jawOpen = 0.5f, .mouthRound = 0.5f}},
    {{.jawOpen = 0.12f, .mouthRound = 0.9f}},
};

constexpr auto roundSums = 4;

constexpr Shown moments[] = {
    // 67.78 s
    {{.jawOpen = 0.8f,
      .mouthWide = 0.4f,
      .upperLipRaise = 0.3f,
      .strain = 0.2f,
      .brows = {-0.5f, -0.5f},
      .gaze = {-16.f, 0.f}}},
    // 105.04 s
    {{.lowerLipDrop = 0.35f, .strain = 0.3f, .brows = {-0.7f, -0.7f}, .gaze = {16.f, -4.f}}, 1.f},
    // 74.5 s
    {{.jawOpen = 1.3f,
      .mouthWide = 0.35f,
      .upperLipRaise = 0.7f,
      .strain = 0.3f,
      .brows = {0.2f, 0.2f}}},
    // 92.9 s
    {{.jawOpen = 0.15f,
      .mouthRound = 0.55f,
      .upperLipRaise = 0.3f,
      .lowerLipDrop = 0.7f,
      .brows = {-0.7f, -0.7f}}},
};

constexpr auto sumStart = cageShapeCount;
constexpr auto momentStart = sumStart + static_cast<int>(std::size(sums));
constexpr auto shownCount = momentStart + static_cast<int>(std::size(moments));
constexpr auto spacing = 0.6f;
constexpr auto headHeight = 1.4f;

Vec3 placeOf(int index)
{
    return {spacing * static_cast<float>(index), headHeight, 0.f};
}

CageWeights weightsOf(int index)
{
    if (index >= sumStart)
    {
        const auto& shown = index >= momentStart ? moments[index - momentStart] : sums[index - sumStart];
        return cageWeights(shown.face, shown.teethBared);
    }

    auto weights = CageWeights {};
    weights.values[index] = 1.f;
    return weights;
}

// For the parts that are not the cage's: teeth, brows, lashes.
FacePose poseOf(int index)
{
    auto face = FacePose {};

    if (index >= momentStart)
        face = moments[index - momentStart].face;
    else if (index >= sumStart)
        face = sums[index - sumStart].face;
    else if (index == static_cast<int>(CageShape::JawOpen))
        face.jawOpen = 1.f;
    else if (index == static_cast<int>(CageShape::BrowUp))
        face.brows[0] = face.brows[1] = 1.f;
    else if (index == static_cast<int>(CageShape::BrowDown))
        face.brows[0] = face.brows[1] = -1.f;
    else if (index == static_cast<int>(CageShape::Strain))
        face.strain = 1.f;

    face.jawOpen *= cageJawDegrees / HeadSurface::jawDegrees;
    return face;
}

NodeHandle momentLights[std::size(moments)];
NodeHandle plainLights;

class CageShapesGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        auto middle = 0.5f * spacing * static_cast<float>(shownCount - 1);
        builder.add("Ground", makeFloor(24.f, 8.f), grey, at({middle, 0.f, 0.f}));
        builder.add("Backdrop", makeBox({24.f, 4.f, 0.05f}), grey, at({middle, 2.f, -1.6f}));

        auto options = castHead(CastMember::Vocalist);
        options.bust = true;
        auto hair = options.hair;
        auto glasses = options.glasses;
        auto headphones = options.headphones;
        auto surface = HeadSurface {options.shape, options.age};
        auto shapes = CageShapes {surface};
        auto skin = builder.material(Materials::skin(
            builder,
            {.tone = options.skinTone, .variation = 0.5f, .shine = options.skinShine + 0.2f}));

        for (int i = 0; i < shownCount; ++i)
        {
            auto isMoment = i >= momentStart;
            options.name = "ShapeHead" + std::to_string(i);
            options.hair = isMoment ? hair : HairStyle::Bald;
            options.glasses = isMoment ? glasses : GlassesStyle::None;
            options.headphones = isMoment ? headphones : HeadphoneStyle::None;
            auto head = addHead(builder, options, at(placeOf(i)));
            hideOld(builder, head, isMoment);
            builder.add("CageShape", shapes.posed(weightsOf(i)), skin, {}, head.root);
            heads.add(head);
        }

        addLights(builder);
    }

    void pose(double, StagePose& pose) const override
    {
        for (int i = 0; i < heads.size(); ++i)
            applyFacePose(pose, heads[i], poseOf(i));

        for (auto node: hidden)
            pose.hide(node);
    }

private:
    static void addLights(StageBuilder& builder)
    {
        plainLights = builder.group("PlainLights");
        builder.sun({.name = "Key", .colour = {1.f, 0.95f, 0.88f}, .intensity = 4.2f, .size = 0.06f},
                    {0.55f, -0.75f, -0.8f},
                    plainLights);
        builder.sun({.name = "Fill",
                     .colour = {0.82f, 0.9f, 1.f},
                     .intensity = 0.7f,
                     .castsShadows = false},
                    {-0.8f, -0.1f, -0.7f},
                    plainLights);

        struct Lamp
        {
            Vec3 direction;
            float intensity, size;
        };

        static constexpr Lamp lamps[] = {{{-0.25f, -0.62f, -0.8f}, 8.f, 0.25f},
                                         {{-0.25f, -0.95f, -0.62f}, 4.f, 0.12f},
                                         {{0.55f, -0.7f, -0.5f}, 4.f, 0.12f},
                                         {{0.1f, -0.9f, -0.75f}, 4.5f, 0.15f}};

        for (int i = 0; i < static_cast<int>(std::size(moments)); ++i)
        {
            momentLights[i] = builder.group("MomentLight" + std::to_string(i));
            builder.sun({.name = "Lamp" + std::to_string(i),
                         .colour = {1.f, 0.97f, 0.9f},
                         .intensity = lamps[i].intensity,
                         .size = lamps[i].size,
                         .isOn = false},
                        lamps[i].direction,
                        momentLights[i]);
        }

        builder.setEnvironment({}, 0.45f);
    }

    // The old skin goes. Lashes and what lies round the eyes stay where the film
    // is matched, and brows everywhere.
    void hideOld(StageBuilder& builder, const HeadParts& head, bool isDressed)
    {
        static constexpr const char* kept[] = {
            "EyeLeft", "EyeRight", "UpperTeeth", "UpperGums", "Jaw", "Bust", "EarLeft", "EarRight"};
        const auto& nodes = builder.getModel().nodes;

        if (isDressed)
        {
            for (const auto* parts: {&head.lowerFace, &head.upperFace[0], &head.upperFace[1]})
                for (auto part: *parts)
                    if (!nodes[part.index].name.starts_with("Eyebrow")
                        && !nodes[part.index].name.starts_with("Lashes"))
                        hidden.add(part);

            return;
        }

        for (auto child: nodes[head.root.index].children)
        {
            const auto& name = nodes[child].name;
            auto isKept = name.starts_with("Eyebrow")
                          || std::any_of(std::begin(kept),
                                         std::end(kept),
                                         [&](const char* one) { return name == one; });

            if (!isKept)
                hidden.add(NodeHandle {child});
        }
    }

    Vector<HeadParts> heads;
    Vector<NodeHandle> hidden;
};

// Looking at a point of the head, in millimetres, from `turn` degrees to his left
// and `rise` degrees above.
struct View
{
    float turn, rise;
    Vec3 target;
    float roll, fieldOfView;
};

constexpr View views[] = {{-31.f, 2.f, {-20.f, 33.f, 84.f}, 9.f, 20.f},
                          {27.f, 2.f, {24.f, 26.f, 73.f}, 6.f, 14.f},
                          {38.f, -30.f, {18.f, 28.f, 60.f}, -14.f, 25.f},
                          {3.f, 0.f, {4.f, 28.f, 85.f}, -2.f, 21.f}};

template <int index>
CameraPose momentCamera(double)
{
    constexpr auto radians = std::numbers::pi_v<float> / 180.f;
    const auto& view = views[index];
    auto turn = view.turn * radians;
    auto rise = view.rise * radians;
    auto aim = placeOf(momentStart + index) + view.target * 0.001f;
    auto away = Vec3 {
        std::sin(turn) * std::cos(rise), std::sin(rise), std::cos(turn) * std::cos(rise)};
    return {.eye = aim + away * 0.45f,
            .target = aim,
            .roll = view.roll,
            .fieldOfView = view.fieldOfView};
}

template <int index>
void momentLight(double, StagePose& pose)
{
    pose.switchOff(plainLights);
    pose.switchOn(momentLights[index]);
}

// The round sums side by side: `--crop 0.5,0.5,1,0.3`.
CameraPose roundCamera(double)
{
    auto middle = placeOf(momentStart - roundSums) * 0.5f + placeOf(momentStart - 1) * 0.5f
                  + Vec3 {0.f, 0.02f, 0.08f};
    return {.eye = middle + Vec3 {0.f, 0.1f, 4.f}, .target = middle, .fieldOfView = 17.5f};
}

Look momentLook(float exposure)
{
    auto look = Look {};
    look.exposure = exposure;
    look.grade.contrast = 1.12f;
    look.grade.saturation = 0.7f;
    return look;
}

AVENGER_STAGE("characters/cage-shapes", CageShapesGallery)
AVENGER_TAKE("characters/cage-shapes-round", "characters/cage-shapes", roundCamera, Look {})
AVENGER_TAKE_BLOCKED("characters/cage-shapes-67",
                     "characters/cage-shapes",
                     momentLight<0>,
                     momentCamera<0>,
                     momentLook(1.5f))
AVENGER_TAKE_BLOCKED("characters/cage-shapes-105",
                     "characters/cage-shapes",
                     momentLight<1>,
                     momentCamera<1>,
                     momentLook(0.8f))
AVENGER_TAKE_BLOCKED("characters/cage-shapes-74",
                     "characters/cage-shapes",
                     momentLight<2>,
                     momentCamera<2>,
                     momentLook(0.9f))
AVENGER_TAKE_BLOCKED("characters/cage-shapes-92",
                     "characters/cage-shapes",
                     momentLight<3>,
                     momentCamera<3>,
                     momentLook(0.9f))
} // namespace
} // namespace Avenger
