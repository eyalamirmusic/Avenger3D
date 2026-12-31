#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Props/Guitars.h"

namespace Avenger
{
namespace
{
// Standing on their ends, the strings to the front.
const auto sunburstPlace = at({-0.34f, 0.62f, 0.f}, turnZ(90.f));
const auto redBrownPlace = at({0.34f, 0.62f, 0.f}, turnZ(90.f));

EACPModels::HdrImage softRoom()
{
    auto image = EACPModels::HdrImage::filled(128, 64, {});

    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
        {
            auto up = 1.f - static_cast<float>(y) / 63.f;
            auto light = Vec3 {0.1f, 0.105f, 0.115f} * (0.3f + up);

            if (y > 8 && y < 22 && x % 64 > 12 && x % 64 < 30)
                light = {3.6f, 3.5f, 3.3f};

            image.set(x, y, light);
        }

    return image;
}

class GuitarsStage final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Floor", makeFloor(8.f, 8.f), grey);
        builder.add("Wall", makeBox({8.f, 4.f, 0.1f}), grey, at({0.f, 2.f, -1.2f}));

        auto sunburst = Props::addSunburstGuitar(builder, {.placement = sunburstPlace});
        Props::addRedBrownGuitar(builder, {.placement = redBrownPlace});
        Props::addGuitarStrap(builder, sunburst, {0.08f, 0.42f, -0.02f});
        Props::addGuitarPick(builder, {.placement = at({0.f, 0.9f, 0.f})});

        builder.rect({.name = "Key", .colour = {1.f, 0.97f, 0.92f}, .intensity = 32.f},
                     {-1.5f, 2.3f, 2.3f},
                     {0.f, 0.8f, 0.f},
                     {1.f, 1.f});
        builder.rect({.name = "Fill", .colour = {0.88f, 0.94f, 1.f}, .intensity = 9.f},
                     {2.2f, 1.2f, 1.8f},
                     {0.f, 0.8f, 0.f},
                     {0.8f, 1.6f});
        builder.setEnvironment(softRoom(), 1.1f);
    }
};

// A camera placed in a guitar's own space.
CameraPose
    beside(const TRS& guitar, const Vec3& eye, const Vec3& target, float roll, float view)
{
    return {.eye = guitar.rotation * eye + guitar.translation,
            .target = guitar.rotation * target + guitar.translation,
            .roll = roll,
            .fieldOfView = view};
}

CameraPose wide(double)
{
    return {.eye = {0.f, 0.95f, 2.5f}, .target = {0.f, 0.86f, 0.f}, .fieldOfView = 25.f};
}

CameraPose sunburstBody(double)
{
    return beside(
        sunburstPlace, {0.02f, 0.04f, 0.56f}, {0.045f, 0.105f, 0.02f}, -72.f, 21.f);
}

CameraPose sunburstHeadstock(double)
{
    return beside(sunburstPlace, {0.93f, 0.07f, 0.3f}, {0.53f, 0.115f, 0.f}, -88.f, 40.f);
}

CameraPose redBody(double)
{
    return beside(
        redBrownPlace, {0.05f, 0.04f, 0.7f}, {0.01f, 0.115f, 0.02f}, -58.f, 28.f);
}

CameraPose redHeadstock(double)
{
    return beside(redBrownPlace, {0.8f, 0.07f, 0.5f}, {0.52f, 0.112f, 0.f}, -86.f, 38.f);
}

CameraPose redFretboard(double)
{
    return beside(
        redBrownPlace, {0.32f, 0.f, 0.36f}, {0.235f, 0.112f, 0.03f}, -86.f, 27.f);
}

Look closeLook()
{
    auto look = Look {};
    look.focus.aperture = 5.6f;
    look.tracedShadows = true;
    return look;
}

Look wideLook()
{
    auto look = Look {};
    look.tracedShadows = true;
    return look;
}
} // namespace

AVENGER_STAGE("props/guitars", GuitarsStage)
AVENGER_TAKE("props/guitars-wide", "props/guitars", wide, wideLook())
AVENGER_TAKE("props/guitars-sunburst-body", "props/guitars", sunburstBody, closeLook())
AVENGER_TAKE("props/guitars-sunburst-headstock",
             "props/guitars",
             sunburstHeadstock,
             closeLook())
AVENGER_TAKE("props/guitars-red-body", "props/guitars", redBody, closeLook())
AVENGER_TAKE("props/guitars-red-headstock", "props/guitars", redHeadstock, closeLook())
AVENGER_TAKE("props/guitars-red-fretboard", "props/guitars", redFretboard, closeLook())
} // namespace Avenger
