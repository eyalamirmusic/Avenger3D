#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/MicStands.h"
#include "Film/Props/Tablets.h"
#include "Film/Props/WallArt.h"

namespace Avenger
{
namespace
{
using namespace Props;

constexpr auto mouthHeight = 1.5f;

// Everything around the singer. Three stations in front, a plain ball for the
// head at each: silver (x -1.1), dark (0) and pencil (1.1); a hanging silver one
// at x 2.1; the music stand and tablets on the left; the wall pieces behind.
class VocalPropsStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto studio = builder.material(Materials::studioGrey(builder));
        builder.add("Floor", Shapes::scaledUvs(makeFloor(8.f, 6.f), {8.f, 6.f}), studio);
        builder.add("Wall",
                    Shapes::scaledUvs(makeBox({8.f, 3.f, 0.1f}), {8.f, 3.f}),
                    studio,
                    at({0.f, 1.5f, -1.65f}));

        addStations(builder);
        addTablets(builder);
        addBanner(builder, {.placement = at({-0.65f, 1.75f, -1.6f})});
        addFramedSkyline(builder, {.placement = at({0.75f, 1.8f, -1.6f})});

        // A large soft light above on the left that metal can see, and fills.
        auto lamp = EACPModels::Material {};
        lamp.name = "LampFace";
        lamp.baseColourFactor = {0.f, 0.f, 0.f, 1.f};
        lamp.emissiveFactor = {1.f, 0.97f, 0.92f};
        lamp.emissiveStrength = 5.f;
        lamp.doubleSided = true;
        auto lampFace = builder.material(lamp);
        auto lampAt = Vec3 {-2.6f, 2.9f, 2.6f};
        builder.add("LampFace",
                    Shapes::roundedBox({1.4f, 0.9f, 0.04f}, 0.01f),
                    lampFace,
                    at(lampAt, aimAt(lampAt, {0.f, 1.3f, 0.f})));
        builder.spot({.name = "Key", .intensity = 34.f, .size = 0.5f},
                     {-2.4f, 2.75f, 2.4f},
                     {0.f, 1.2f, 0.f},
                     34.f,
                     52.f);
        builder.spot({.name = "Fill", .intensity = 9.f, .castsShadows = false},
                     {3.f, 2.2f, 2.8f},
                     {0.f, 1.2f, 0.f},
                     40.f,
                     60.f);
        builder.setEnvironment({}, 0.55f);
    }

    void pose(double, StagePose&) const override {}

private:
    static void addStations(StageBuilder& builder)
    {
        auto head = builder.mesh(
            "Head", makeSphere(0.095f), builder.material("Mannequin", {0.55f, 0.36f, 0.27f}, 0.55f));
        auto placeHead = [&](float x)
        { builder.add("Head", head, at({x, mouthHeight + 0.02f, -0.092f})); };

        placeHead(-1.1f);
        addVocalMicrophone(builder,
                           {.microphone = MicrophoneKind::Silver,
                            .mouth = {-1.1f, mouthHeight, 0.f},
                            .standAt = {-0.75f, 0.f, 0.8f}});

        placeHead(0.f);
        addVocalMicrophone(builder,
                           {.microphone = MicrophoneKind::Dark,
                            .mouth = {0.f, mouthHeight, 0.f},
                            .standAt = {0.4f, 0.f, 0.75f}});

        placeHead(1.1f);
        addVocalMicrophone(builder,
                           {.microphone = MicrophoneKind::Pencil,
                            .mouth = {1.1f, mouthHeight, 0.f},
                            .standAt = {1.55f, 0.f, 0.85f}});

        placeHead(2.1f);
        addVocalMicrophone(builder,
                           {.microphone = MicrophoneKind::Silver,
                            .grille = Grille::Textured,
                            .mouth = {2.1f, mouthHeight, 0.f},
                            .roll = 180.f,
                            .support = MicrophoneSupport::Ceiling});
    }

    static void addTablets(StageBuilder& builder)
    {
        auto stand = addMusicStand(
            builder, {.placement = at({-2.15f, 0.f, 0.35f}), .height = 0.95f});
        addTablet(builder,
                  {.placement = at({0.f, 0.f, 0.0105f}),
                   .parent = stand.rest,
                   .art = TabletArt::Mist});

        auto shelf = builder.material(Materials::mattePlastic(builder));
        builder.add("Shelf",
                    Shapes::roundedBox({1.3f, 0.03f, 0.2f}, 0.004f),
                    shelf,
                    at({-2.15f, 1.52f, -0.3f}));

        auto lean = turnX(-3.f);
        auto arts = {std::pair {TabletArt::Ember, -2.63f},
                     std::pair {TabletArt::Crouch, -2.36f},
                     std::pair {TabletArt::Sky, -2.09f},
                     std::pair {TabletArt::Wing, -1.8f}};

        for (auto [art, x]: arts)
            addTablet(builder, {.placement = at({x, 1.5365f, -0.29f}, lean), .art = art});
    }
};

Look closeLook(float aperture)
{
    auto look = Look {};
    look.focus.aperture = aperture;
    return look;
}

CameraPose wide(double)
{
    return {.eye = {-0.2f, 1.5f, 5.3f}, .target = {-0.15f, 1.12f, 0.f}, .fieldOfView = 33.f};
}

// The grilles' middles are at z 0.17 and 0.16.
CameraPose silverClose(double)
{
    return {.eye = {-1.205f, 1.555f, 0.262f},
            .target = {-1.098f, 1.503f, 0.172f},
            .fieldOfView = 52.f,
            .nearPlane = 0.02f};
}

CameraPose darkClose(double)
{
    return {.eye = {-0.12f, 1.545f, 0.25f},
            .target = {0.f, 1.495f, 0.158f},
            .fieldOfView = 52.f,
            .nearPlane = 0.02f};
}

CameraPose pencilClose(double)
{
    return {.eye = {0.86f, 1.52f, 0.3f},
            .target = {1.1f, 1.485f, 0.16f},
            .fieldOfView = 40.f,
            .nearPlane = 0.02f};
}

// From beside the microphone, through the gauze to the head.
CameraPose popFilter(double)
{
    return {.eye = {-1.42f, 1.56f, 0.42f},
            .target = {-1.12f, 1.5f, 0.04f},
            .fieldOfView = 34.f};
}

CameraPose tablets(double)
{
    return {.eye = {-2.17f, 1.42f, 1.6f}, .target = {-2.17f, 1.34f, 0.f}, .fieldOfView = 36.f};
}

CameraPose wall(double)
{
    return {.eye = {0.f, 2.3f, 1.2f}, .target = {0.f, 1.75f, -1.6f}, .fieldOfView = 28.f};
}
} // namespace

AVENGER_STAGE("props/vocal", VocalPropsStage)
AVENGER_TAKE("props/vocal-wide", "props/vocal", wide, Look {})
AVENGER_TAKE("props/vocal-silver-close", "props/vocal", silverClose, closeLook(11.f))
AVENGER_TAKE("props/vocal-dark-close", "props/vocal", darkClose, closeLook(11.f))
AVENGER_TAKE("props/vocal-pencil-close", "props/vocal", pencilClose, closeLook(11.f))
AVENGER_TAKE("props/vocal-popfilter", "props/vocal", popFilter, Look {})
AVENGER_TAKE("props/vocal-tablets", "props/vocal", tablets, Look {})
AVENGER_TAKE("props/vocal-wall", "props/vocal", wall, Look {})
} // namespace Avenger
