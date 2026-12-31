#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Amp.h"
#include "Film/Props/Bass.h"
#include "Film/Props/Cables.h"
#include "Film/Props/Pedals.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
using namespace Props;

Vec3 placed(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * point;
}

// Held as a player who sits facing +Z would, but by a stand.
TRS bassPlacement()
{
    return at({-0.62f, 0.72f, 0.f}, turnZ(24.f));
}

// Turned for a player behind the camera, who looks towards -Z.
TRS redPlacement()
{
    return at({-0.3f, 0.f, 0.72f}, turnY(4.f));
}

TRS bluePlacement()
{
    return at({0.12f, 0.f, 0.7f}, turnY(-5.f));
}

TRS ampPlacement()
{
    return at({0.82f, 0.f, -0.1f}, turnY(-12.f));
}

CableEnd endAt(const TRS& placement, const Vec3& position, const Vec3& outwards)
{
    return {.position = placed(placement, position), .outwards = placement.rotation * outwards};
}

CableEnd endAt(const TRS& placement, const PedalJack& jack)
{
    return endAt(placement, jack.position, jack.outwards);
}

class BassRigGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto boards = builder.material(
            Materials::floorboards(builder, {.tone = Materials::WoodTone::Birch}));
        auto ground = Shapes::mapPlanar(Shapes::roundedBox({6.f, 0.02f, 5.f}, 0.002f, 1), {0.f, 1.f, 0.f});
        builder.add("Ground", ground, boards, at({0.f, -0.01f, 0.f}));
        addStand(builder);

        bass = addBass(builder, {.placement = bassPlacement()});
        addBassStrap(builder, bass);
        auto amp = addAmp(builder, {.placement = ampPlacement()});
        red = addPedal(builder, {.kind = PedalKind::Red, .placement = redPlacement()});
        blue = addPedal(builder, {.kind = PedalKind::Blue, .placement = bluePlacement()});
        addCables(builder, amp);
        addLights(builder);
    }

    void pose(double filmTime, StagePose& pose) const override
    {
        // Still at 0; then a string at a time is plucked, and the switches go
        // down in turns.
        auto beat = static_cast<int>(std::floor(filmTime * 2.0));
        auto since = static_cast<float>(filmTime * 2.0 - std::floor(filmTime * 2.0)) * 0.5f;

        if (beat <= 0)
            return;

        auto swing = 0.0018f * std::exp(-5.f * since) * std::sin(2.f * 3.14159f * 31.f * since);
        pluckString(pose, bass, beat % bassStrings, {0.f, swing, 0.f});

        auto isDown = beat % 2 == 1;
        pressFootswitch(pose, red, 0, isDown ? 1.f : 0.f);
        pressFootswitch(pose, blue, 1, isDown ? 1.f : 0.f);
        setPedalLamp(pose, red, 1, !isDown);
        setPedalLamp(pose, blue, 1, !isDown);
    }

private:
    static void addStand(StageBuilder& builder)
    {
        auto steel = builder.material(Materials::powderCoat(builder));
        auto foot = Shapes::frustum(0.17f, 0.16f, 0.014f, {.edge = 0.003f});
        builder.add("StandFoot", foot, steel, at({-0.6f, 0.f, -0.12f}));
        builder.add("StandPost",
                    Shapes::sweep({{-0.6f, 0.01f, -0.12f}, {-0.6f, 0.62f, -0.12f}, {-0.6f, 0.7f, -0.06f}, {-0.6f, 0.71f, 0.f}}, 0.012f),
                    steel);
    }

    void addCables(StageBuilder& builder, const AmpParts& amp) const
    {
        auto loops = cableLoops({-1.05f, 0.f, 0.62f}, 0.19f, 2.3f, 120.f);
        addCable(builder,
                 endAt(bassPlacement(), bass.jack, bass.jackOutwards),
                 endAt(redPlacement(), red.input),
                 {.name = "BassCable", .through = {{-0.75f, 0.f, 1.05f}, {-0.3f, 0.f, 1.12f}, {-0.02f, 0.f, 0.95f}}});
        addCable(builder,
                 endAt(redPlacement(), red.output),
                 endAt(bluePlacement(), blue.input),
                 {.name = "PatchCable", .through = {{-0.55f, 0.f, 0.55f}, {-0.3f, 0.f, 0.42f}, {0.1f, 0.f, 0.44f}, {0.33f, 0.f, 0.55f}}});
        addCable(builder,
                 endAt(bluePlacement(), blue.output),
                 endAt(ampPlacement(), amp.input, amp.inputOutwards),
                 {.name = "AmpCable", .slack = 0.12f, .seed = 5});
        addCable(builder,
                 {.position = {-1.3f, 0.0075f, 0.3f}, .outwards = {-0.4f, 0.f, 1.f}},
                 {.position = {-0.78f, 0.0075f, 1.3f}, .outwards = {-0.8f, 0.f, -0.5f}},
                 {.name = "SpareCable", .through = loops});

        auto curly = CoiledCableOptions {};
        curly.floor = 0.f;
        addCoiledCable(builder,
                       {.position = {0.55f, 0.012f, 1.15f}, .outwards = {1.f, 0.f, 0.15f}},
                       {.position = {1.35f, 0.012f, 0.75f}, .outwards = {-0.6f, 0.f, 0.8f}},
                       curly);
    }

    static void addLights(StageBuilder& builder)
    {
        builder.spot({.name = "Key", .intensity = 70.f, .size = 0.35f},
                     {1.4f, 2.9f, 2.6f},
                     {-0.05f, 0.35f, 0.2f},
                     35.f,
                     50.f);
        builder.rect({.name = "Fill", .intensity = 12.f},
                     {-2.6f, 1.9f, 2.f},
                     {-0.3f, 0.5f, 0.f},
                     {1.6f, 1.2f});
        builder.spot({.name = "Rim", .colour = {1.f, 0.93f, 0.85f}, .intensity = 28.f, .size = 0.4f, .castsShadows = false},
                     {-1.8f, 2.4f, -2.4f},
                     {0.f, 0.5f, 0.f},
                     35.f,
                     50.f);
        builder.setEnvironment({}, 0.4f);
    }

    BassParts bass;
    PedalParts red;
    PedalParts blue;
};

CameraPose wide(double)
{
    return {.eye = {0.1f, 1.35f, 3.3f}, .target = {0.05f, 0.45f, 0.1f}, .fieldOfView = 34.f};
}

CameraPose fromBass(const Vec3& eye, const Vec3& target, float fieldOfView, float roll = 0.f)
{
    return {.eye = placed(bassPlacement(), eye),
            .target = placed(bassPlacement(), target),
            .roll = roll,
            .fieldOfView = fieldOfView,
            .nearPlane = 0.02f};
}

// Low from the tail, along the strings.
CameraPose bridge(double)
{
    return fromBass({-0.245f, -0.075f, 0.165f}, {-0.03f, 0.002f, 0.045f}, 46.f);
}

CameraPose pickups(double)
{
    return fromBass({-0.03f, -0.13f, 0.2f}, {-0.062f, 0.f, 0.05f}, 36.f);
}

CameraPose headstock(double)
{
    return fromBass({0.93f, 0.12f, 0.36f}, {0.78f, 0.f, 0.02f}, 40.f);
}

CameraPose pedals(double)
{
    return {.eye = {-0.09f, 0.62f, 0.74f}, .target = {-0.09f, 0.03f, 0.715f}, .fieldOfView = 36.f};
}

CameraPose amplifier(double)
{
    return {.eye = {0.25f, 0.95f, 1.35f}, .target = {0.82f, 0.28f, -0.05f}, .fieldOfView = 34.f};
}

Look makeLook(float aperture)
{
    auto look = Look {};
    look.focus.aperture = aperture;
    look.tracedShadows = true;
    return look;
}
} // namespace

AVENGER_STAGE("props/bass-rig", BassRigGallery)
AVENGER_TAKE("props/bass-rig-wide", "props/bass-rig", wide, makeLook(0.f))
AVENGER_TAKE("props/bass-rig-bass-bridge", "props/bass-rig", bridge, makeLook(11.f))
AVENGER_TAKE("props/bass-rig-bass-pickups", "props/bass-rig", pickups, makeLook(16.f))
AVENGER_TAKE("props/bass-rig-bass-headstock", "props/bass-rig", headstock, makeLook(11.f))
AVENGER_TAKE("props/bass-rig-pedals-topdown", "props/bass-rig", pedals, makeLook(0.f))
AVENGER_TAKE("props/bass-rig-amp", "props/bass-rig", amplifier, makeLook(0.f))
} // namespace Avenger
