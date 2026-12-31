#include "Film/Characters/Hand.h"
#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
using namespace Characters;

// Pairs of hands that face the camera, as a performer's do: the right one is on
// the left. Four to a row; from the front row to the back and from left to right:
enum Exhibit
{
    Relaxed,
    Flat,
    Keys,
    Pointing,

    // The left hand frets, the right one holds a barre.
    Fretting,
    Pick,
    Plucking,
    Stick,

    Fist,
    Open,
    Tablet,
    ExhibitCount
};

Vec3 placeOf(int exhibit)
{
    auto column = static_cast<float>(exhibit % 4);
    auto row = static_cast<float>(exhibit / 4);
    return {(column - 1.5f) * 0.56f, 0.2f + 0.2f * row, 0.5f - 0.5f * row};
}

struct ShownHand
{
    int exhibit = 0;
    HandParts parts;
};

class HandsGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        builder.add("Ground",
                    makeFloor(14.f, 12.f),
                    builder.material("Floor", {0.2f, 0.2f, 0.21f}, 0.9f));
        plain = builder.material("StandIn", {0.045f, 0.048f, 0.055f}, 0.35f);
        pale = builder.material("StandInKeys", {0.62f, 0.61f, 0.58f}, 0.3f);
        wood = builder.material("StandInStick", {0.55f, 0.36f, 0.17f}, 0.5f);

        for (int exhibit = 0; exhibit < ExhibitCount; ++exhibit)
            for (auto side: {HandSide::Right, HandSide::Left})
                addShownHand(builder, exhibit, side);

        addSlab(builder, Flat, flatHandHeight(makeHandSkeleton()), plain);
        addSlab(builder, Keys, keyboardHandHeight(makeHandSkeleton()), pale);
        auto tapping = fingertip(makeHandSkeleton(), pointingHand(1.f), Finger::Index);
        addSlab(builder, Pointing, tapping.radius - tapping.centre.y, plain);

        builder.spot({.name = "Key", .intensity = 30.f, .size = 0.35f},
                     {-1.5f, 2.6f, 2.2f},
                     {0.f, 0.3f, 0.1f},
                     22.f,
                     34.f);
        builder.spot(
            {.name = "Rim", .intensity = 14.f, .size = 0.4f, .castsShadows = false},
            {2.f, 1.9f, -2.f},
            {0.f, 0.3f, 0.f},
            40.f,
            55.f);
        builder.setEnvironment({}, 0.5f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        for (const auto& hand: hands)
            applyHandPose(pose, hand.parts, poseOf(hand, filmTime));
    }

private:
    static HandPose poseOf(const ShownHand& hand, double filmTime)
    {
        const auto& skeleton = hand.parts.skeleton;
        auto isLeft = skeleton.side == HandSide::Left;

        auto wave = [&](double turnsPerSecond, double offset)
        {
            auto angle = 6.283185307 * (filmTime * turnsPerSecond + offset);
            return 0.5f + 0.5f * static_cast<float>(std::sin(angle));
        };

        switch (hand.exhibit)
        {
            case Relaxed:
                return relaxedHand();
            case Flat:
                return flatHand();
            case Keys:
            {
                auto grip = KeyboardGrip {};

                for (size_t i = 0; i < grip.pressed.size(); ++i)
                    grip.pressed[i] = std::clamp(
                        3.f * wave(1., 0.37 * double(i) + (isLeft ? 0.4 : 0.))
                            - 1.6f,
                        -0.6f,
                        1.f);

                return keyboardHand(skeleton, grip);
            }
            case Pointing:
                return pointingHand(isLeft ? 1.f - wave(1., 0.25) : wave(1., 0.25));
            case Fretting:
                if (isLeft)
                    return frettingHand(skeleton,
                                        {{{.string = 2.f},
                                          {.string = 4.f},
                                          {.string = 3.f},
                                          {.string = 1.f, .press = wave(1., 0.75)}}});

                return barreHand(
                    skeleton, {{{.string = 3.f}, {.string = 5.f}, {.string = 4.f}}});
            case Pick:
                return pickHand(skeleton);
            case Plucking:
                return pluckingHand(wave(1., isLeft ? 0.25 : 0.75),
                                    wave(1., isLeft ? 0.75 : 0.25));
            case Stick:
                return stickHand(skeleton);
            case Fist:
                return fistHand();
            case Open:
                return openHand();
            default:
                return tabletHand(skeleton);
        }
    }

    void addShownHand(StageBuilder& builder, int exhibit, HandSide side)
    {
        static constexpr auto tones = std::array {
            Materials::skinFair, Materials::skinOlive, Materials::skinTan};
        auto tone = tones[size_t(exhibit % 3)];
        auto skeleton = makeHandSkeleton(side);
        auto isLeft = side == HandSide::Left;
        auto place = placeOf(exhibit) + Vec3 {isLeft ? 0.1f : -0.1f, 0.f, 0.f};
        auto wristPlace = at(place);

        if (exhibit == Fretting)
        {
            // Its +Y faces the camera, its +X the nut, on the thumb's side.
            auto turn = isLeft ? turnX(90.f) : turnY(180.f) * turnX(-90.f);
            auto neck = at(place, turn);
            wristPlace = wristHolding(neck, neckInHand(skeleton));
            addNeck(builder, neck);
        }

        if (exhibit == Tablet)
            wristPlace.rotation = turnX(-20.f) * turnZ(isLeft ? -100.f : 100.f);

        if (exhibit == Fist || exhibit == Open)
            wristPlace.rotation = turnX(-70.f);

        auto wrist = builder.group("Wrist", wristPlace);
        auto parts = addHand(builder, {.side = side, .tone = tone}, wrist);
        addForearm(builder, tone, wrist);
        addHeldThing(builder, exhibit, parts);
        hands.add({exhibit, parts});
    }

    static void addForearm(StageBuilder& builder, const Vec3& tone, NodeHandle wrist)
    {
        auto skin = builder.material(Materials::skin(builder, {.tone = tone}));
        auto lying = Shapes::transformed(Shapes::capsule(0.0186f, 0.13f, 0.026f, 48),
                                         at({}, turnX(-90.f)));
        auto widened = Shapes::deformed(
            std::move(lying),
            [](const Vec3& p) { return Vec3 {p.x * 1.4f, p.y, p.z}; });
        builder.add("Forearm", std::move(widened), skin, {}, wrist);
    }

    void addHeldThing(StageBuilder& builder, int exhibit, const HandParts& parts)
    {
        const auto& skeleton = parts.skeleton;

        if (exhibit == Stick)
        {
            auto stick = Shapes::transformed(
                Shapes::lathe({{0.f, -0.11f},
                               {stickRadius, -0.11f},
                               {stickRadius, 0.2f},
                               {0.0035f, 0.275f},
                               {0.005f, 0.282f},
                               {0.f, 0.29f}},
                              {.edge = 0.002f}),
                at({}, turnX(90.f)));
            builder.add(
                "Stick", std::move(stick), wood, stickInHand(skeleton), parts.root);
        }

        if (exhibit == Pick)
        {
            auto outline = Shapes::smoothOutline(
                {{0.f, 0.017f}, {-0.012f, -0.008f}, {0.f, -0.012f}, {0.012f, -0.008f}});
            auto red = builder.material("StandInPick", {0.6f, 0.05f, 0.02f}, 0.35f);

            // From XY, tip at +Y, to the pick's frame.
            auto flat = Shapes::transformed(
                Shapes::extrude(outline, 0.0008f),
                at({}, turnX(90.f) * turnY(90.f)));
            builder.add(
                "Pick", std::move(flat), red, pickInHand(skeleton), parts.root);
        }

        if (exhibit == Tablet)
        {
            auto frame = tabletInHand(skeleton);
            auto slab = Shapes::roundedBox({0.19f, 0.0098f, 0.12f}, 0.003f);
            slab = Shapes::transformed(std::move(slab),
                                       at({0.f, 0.005f, 0.06f - tabletGripDepth}));
            builder.add("Slab", std::move(slab), plain, frame, parts.root);
        }
    }

    void addNeck(StageBuilder& builder, const TRS& neck) const
    {
        auto shape = NeckShape {};
        auto body = Shapes::roundedBox(
            {0.19f, shape.depth, shape.width}, 0.0095f, 6);
        builder.add("Neck",
                    std::move(body),
                    plain,
                    at(neck.translation
                           - neck.rotation * Vec3 {0.f, 0.5f * shape.depth, 0.f},
                       neck.rotation));

        for (int i = 0; i < shape.strings; ++i)
        {
            auto across = 0.5f * shape.width - 0.0045f
                          - static_cast<float>(i) * (shape.width - 0.009f) / 5.f;
            auto offset =
                neck.rotation * Vec3 {0.f, 0.001f, across} + Vec3 {0.095f, 0.f, 0.f};
            builder.add("String",
                        makeCylinder(0.0004f, 0.19f),
                        pale,
                        at(neck.translation + offset, turnZ(90.f)));
        }
    }

    static void addSlab(StageBuilder& builder,
                        int exhibit,
                        float underWrist,
                        MaterialHandle material)
    {
        auto top = placeOf(exhibit) - Vec3 {0.f, underWrist, 0.f};
        builder.add("Slab",
                    Shapes::roundedBox({0.42f, 0.014f, 0.17f}, 0.003f),
                    material,
                    at(top + Vec3 {0.f, -0.007f, 0.12f}));
    }

    MaterialHandle plain, pale, wood;
    EACPModels::Vector<ShownHand> hands;
};

CameraPose nearExhibit(int exhibit, const Vec3& eye, const Vec3& target, float angle)
{
    auto place = placeOf(exhibit);
    return {.eye = place + eye, .target = place + target, .fieldOfView = angle};
}

CameraPose wide(double)
{
    return {.eye = {0.f, 1.75f, 2.7f},
            .target = {0.f, 0.3f, 0.1f},
            .fieldOfView = 32.f};
}

CameraPose keys(double)
{
    return nearExhibit(Keys, {0.06f, 0.4f, 0.42f}, {0.f, -0.03f, 0.08f}, 30.f);
}

CameraPose fret(double)
{
    return nearExhibit(Fretting, {0.12f, 0.03f, 0.55f}, {0.1f, -0.015f, 0.f}, 22.f);
}

CameraPose stick(double)
{
    return nearExhibit(Stick, {0.1f, 0.32f, 0.55f}, {0.f, -0.03f, 0.08f}, 30.f);
}

CameraPose tap(double)
{
    return nearExhibit(
        Pointing, {-0.17f, 0.15f, 0.27f}, {-0.075f, -0.015f, 0.13f}, 34.f);
}
} // namespace

AVENGER_STAGE("characters/hands", HandsGallery)

AVENGER_TAKE("characters/hands-wide", "characters/hands", wide, Look {})
AVENGER_TAKE("characters/hands-keys", "characters/hands", keys, Look {})
AVENGER_TAKE("characters/hands-fret", "characters/hands", fret, Look {})
AVENGER_TAKE("characters/hands-stick", "characters/hands", stick, Look {})
AVENGER_TAKE("characters/hands-tap", "characters/hands", tap, Look {})
} // namespace Avenger
