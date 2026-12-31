#include "Film/Core/Shapes.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Props/DrumKit.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
// The kit alone at rest for the first second, then everything on it that moves,
// each part in its turn, over and over.
class DrumKitGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        auto floor = makeFloor(9.f, 9.f);

        for (auto& vertex: floor.vertices)
            vertex.uv0 = {vertex.position.x, -vertex.position.z};

        builder.add("Ground", std::move(floor), grey);
        kit = Props::addDrumKit(builder);

        auto rightHand = builder.group(
            "RightStickRest", at({-0.10f, 0.722f, 0.52f}, turnY(26.f) * turnX(5.f)));
        auto leftHand = builder.group(
            "LeftStickRest", at({0.22f, 0.722f, 0.50f}, turnY(-34.f) * turnX(5.f)));
        Props::addDrumSticks(builder, rightHand, leftHand);

        // One hard lamp over the drummer's left shoulder, as in the booth.
        builder.spot({.name = "Key", .intensity = 75.f, .size = 0.22f},
                     {1.0f, 2.9f, -0.5f},
                     {-0.1f, 0.6f, 0.75f},
                     32.f,
                     52.f);
        builder.spot(
            {.name = "Fill", .intensity = 22.f, .size = 0.6f, .castsShadows = false},
            {2.4f, 1.8f, 2.8f},
            {0.f, 0.6f, 0.7f},
            35.f,
            55.f);
        builder.setEnvironment({}, 0.35f);

        // Pale walls out of the cameras' way, for the chrome to have something
        // to show.
        auto glow = EACPModels::Material {};
        glow.name = "SoftBox";
        glow.baseColourFactor = {0.f, 0.f, 0.f, 1.f};
        glow.emissiveFactor = {0.55f, 0.56f, 0.58f};
        glow.doubleSided = true;
        auto softBox = builder.material(std::move(glow));
        auto panel = builder.mesh("SoftBox", makeBox({2.4f, 1.6f, 0.02f}), softBox);
        builder.add("SoftBox left", panel, at({3.4f, 1.5f, 0.2f}, turnY(90.f)));
        builder.add("SoftBox front", panel, at({1.3f, 1.6f, 3.9f}));
        builder.add("SoftBox above", panel, at({0.f, 3.4f, 0.8f}, turnX(90.f)));
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        auto time = static_cast<float>(filmTime);

        if (time < 1.f)
            return;

        auto beat = [&](float offset)
        {
            auto phase = std::fmod(time + offset, 1.f);
            return phase < 0.12f ? phase / 0.12f : std::max(0.f, 1.f - (phase - 0.12f) * 4.f);
        };
        Props::poseKickPedal(pose, kit.rightPedal, beat(0.f));
        Props::poseKickPedal(pose, kit.leftPedal, beat(0.5f));
        Props::poseHiHat(pose, kit.hiHat, beat(0.25f));

        for (std::size_t i = 0; i < kit.cymbals.size(); ++i)
        {
            auto since = std::fmod(time + 0.37f * static_cast<float>(i), 3.f);
            auto swing = 14.f * std::exp(-1.2f * since) * std::sin(9.f * since);
            pose.turn(kit.cymbals[i].cymbal, turnX(swing) * turnZ(swing * 0.4f));
        }
    }

private:
    Props::DrumKitParts kit;
};

// As shot 010: head height, front left, outside the hi-hat.
CameraPose wide(double)
{
    return {.eye = {1.70f, 1.55f, 2.30f},
            .target = {-0.06f, 0.70f, 0.66f},
            .fieldOfView = 34.f};
}

// As shot 060.
CameraPose overhead(double)
{
    return {.eye = {0.89f, 1.60f, -0.07f},
            .target = {-0.21f, 0.85f, 0.69f},
            .fieldOfView = 36.4f};
}

// As shot 004: on the floor in front of the hi-hat, looking back along the drive
// shaft at the bass drum's edge.
CameraPose pedals(double)
{
    return {.eye = {0.54f, 0.16f, 0.92f},
            .target = {-0.12f, 0.18f, 0.46f},
            .fieldOfView = 45.f};
}

// As shot 033, upright.
CameraPose snare(double)
{
    return {.eye = {1.02f, 0.66f, 0.36f},
            .target = {0.08f, 0.62f, 0.66f},
            .fieldOfView = 34.f};
}
} // namespace

AVENGER_STAGE("props/drum-kit", DrumKitGallery)
AVENGER_TAKE("props/drum-kit-wide", "props/drum-kit", wide, Look {})
AVENGER_TAKE("props/drum-kit-overhead", "props/drum-kit", overhead, Look {})
AVENGER_TAKE("props/drum-kit-pedals", "props/drum-kit", pedals, Look {})
AVENGER_TAKE("props/drum-kit-snare", "props/drum-kit", snare, Look {})
} // namespace Avenger
