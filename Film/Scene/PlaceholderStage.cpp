#include "Film/Scene/PlaceholderStage.h"

#include "Film/Core/Shapes.h"

#include <cmath>
#include <utility>

namespace Avenger
{
namespace
{
PlaceholderParts& parts()
{
    static auto handles = PlaceholderParts {};
    return handles;
}

// A few solids in distinct materials on a concrete floor under a sun. The ball
// slides a metre to the right every second and jumps back after two; the block
// turns.
class PlaceholderStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto concrete = builder.material("Concrete", {0.42f, 0.41f, 0.39f}, 0.9f);
        auto metal =
            builder.material("BrushedMetal", {0.77f, 0.78f, 0.8f}, 0.35f, 1.f);
        auto plaster = builder.material("BluePlaster", {0.1f, 0.2f, 0.42f}, 0.7f);

        auto coat = EACPModels::ClearcoatLayer {};
        coat.factor = 1.f;
        coat.roughnessFactor = 0.04f;

        auto lacquer = EACPModels::Material {};
        lacquer.name = "RedLacquer";
        lacquer.baseColourFactor = {0.6f, 0.02f, 0.02f, 1.f};
        lacquer.metallicFactor = 0.f;
        lacquer.roughnessFactor = 0.4f;
        lacquer.clearcoat = coat;
        auto paint = builder.material(std::move(lacquer));

        builder.add("Ground", makeFloor(24.f, 24.f), concrete);
        builder.add("MetalColumn",
                    makeCylinder(0.4f, 1.8f, 64),
                    metal,
                    at({1.9f, 0.f, -0.6f}));
        builder.add("PlasterBrick",
                    makeBox({0.7f, 0.35f, 0.35f}),
                    plaster,
                    at({-0.9f, 0.175f, 1.2f}, turnY(-23.f)));

        ball = builder.add(
            "Ball", makeSphere(0.6f, 96), paint, at({-0.3f, 0.6f, 0.3f}));
        block = builder.add("Block",
                            makeBox({1.2f, 1.2f, 1.2f}),
                            concrete,
                            at({-1.9f, 0.6f, -0.5f}, turnY(28.f)));

        // The block's child, to show that children follow.
        builder.add(
            "BlockKnob", makeSphere(0.2f), paint, at({0.4f, 0.8f, 0.4f}), block);

        addTotem(builder);
        addLamp(builder, concrete);

        addScreen(builder);

        parts().sun = builder.sun(
            {.name = "Sun", .colour = {1.f, 0.93f, 0.82f}, .intensity = 3.5f},
            {-0.525f, -0.68f, -0.51f});
        parts().sideKey = builder.spot({.name = "SideKey",
                                        .colour = {0.8f, 0.9f, 1.f},
                                        .intensity = 110.f,
                                        .size = 0.15f,
                                        .isOn = false},
                                       {-4.2f, 3.2f, 3.4f},
                                       {0.2f, 0.3f, 0.f},
                                       25.f,
                                       40.f);
        builder.setEnvironment({}, 0.5f);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        auto slide = static_cast<float>(std::fmod(filmTime, 2.0));
        auto angle = static_cast<float>(std::fmod(filmTime * 60.0, 360.0));
        pose.shift(ball, {slide, 0.f, 0.f});
        pose.turn(block, turnY(angle));
        pose.hide(parts().screen);
    }

private:
    static void addScreen(StageBuilder& builder)
    {
        auto casing = builder.material("ScreenCasing", {0.02f, 0.02f, 0.02f}, 0.4f);

        auto glow = EACPModels::Material {};
        glow.name = "ScreenGlow";
        glow.baseColourFactor = {0.02f, 0.02f, 0.02f, 1.f};
        glow.metallicFactor = 0.f;
        glow.emissiveFactor = {0.1f, 0.35f, 1.f};
        glow.emissiveStrength = 2.5f;
        parts().screenGlow = builder.material(std::move(glow));

        auto screen = builder.group("Screen", at({0.f, 0.f, -1.9f}));
        parts().screen = screen;

        builder.add("ScreenCasing",
                    makeBox({1.7f, 1.8f, 0.1f}),
                    casing,
                    at({0.f, 0.9f, 0.f}),
                    screen);
        builder.add("ScreenPicture",
                    makeBox({1.6f, 0.9f, 0.02f}),
                    parts().screenGlow,
                    at({0.f, 1.3f, 0.06f}),
                    screen);
    }

    static void addTotem(StageBuilder& builder)
    {
        auto green = builder.material("GreenPlaster", {0.05f, 0.45f, 0.08f}, 0.6f);
        auto totem = builder.group("Totem", at({2.f, 0.f, 1.f}));
        parts().totem = totem;

        builder.add("TotemCone", makeCylinder(0.3f, 0.8f, 48, 0.08f), green, {}, totem);
        builder.add(
            "TotemKnob", makeSphere(0.14f), green, at({0.f, 0.86f, 0.f}), totem);
    }

    static void addLamp(StageBuilder& builder, MaterialHandle foot)
    {
        auto glow = EACPModels::Material {};
        glow.name = "OrangeGlow";
        glow.baseColourFactor = {0.8f, 0.3f, 0.05f, 1.f};
        glow.metallicFactor = 0.f;
        glow.emissiveFactor = {1.f, 0.3f, 0.04f};
        glow.emissiveStrength = 8.f;

        auto lamp = builder.group("Lamp", at({-2.f, 0.f, 1.6f}));
        parts().lamp = lamp;

        builder.add("LampFoot",
                    makeBox({0.3f, 0.4f, 0.3f}),
                    foot,
                    at({0.f, 0.2f, 0.f}),
                    lamp);
        builder.add("LampBall",
                    makeSphere(0.25f, 48),
                    builder.material(std::move(glow)),
                    at({0.f, 0.65f, 0.f}),
                    lamp);

        // Above the ball, which would keep the light to itself.
        parts().lampLight = builder.point({.name = "LampLight",
                                           .colour = {1.f, 0.5f, 0.2f},
                                           .intensity = 9.f,
                                           .isOn = false},
                                          {0.f, 1.1f, 0.f},
                                          lamp);
    }

    NodeHandle ball;
    NodeHandle block;
};
} // namespace

const PlaceholderParts& placeholderStage()
{
    findStage(placeholderStageId);
    return parts();
}

AVENGER_STAGE(placeholderStageId, PlaceholderStage)
} // namespace Avenger
