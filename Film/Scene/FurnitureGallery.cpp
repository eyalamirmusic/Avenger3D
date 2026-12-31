#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Core/Take.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Piano.h"
#include "Film/Props/Sofa.h"

namespace Avenger
{
namespace
{
using namespace Props;

constexpr auto sofaX = -1.75f;
constexpr auto pianoX = 0.35f;

// A dim room with a bright window on either side, for the lacquer to show.
EACPModels::HdrImage roomLight()
{
    auto image = EACPModels::HdrImage::filled(128, 64, {});

    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
        {
            auto up = 1.f - static_cast<float>(y) / 63.f;
            auto light = Vec3 {0.3f, 0.29f, 0.27f} * (0.3f + up);

            if (y > 12 && y < 28 && x % 64 > 14 && x % 64 < 26)
                light = {3.6f, 3.7f, 4.f};

            image.set(x, y, light);
        }

    return image;
}

// The control room's large furniture on a plain floor: the sofa, the upright
// piano, and the seats in a row beside it.
class FurnitureGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(Materials::studioGrey(builder));
        builder.add("Floor",
                    Shapes::mapBox(makeBox({12.f, 0.02f, 9.f})),
                    grey,
                    at({0.f, -0.01f, 1.5f}));
        builder.add("Wall",
                    Shapes::mapBox(makeBox({12.f, 3.2f, 0.02f})),
                    grey,
                    at({0.f, 1.6f, -0.6f}));

        addSofa(builder, {.placement = at({sofaX, 0.f, 0.f})});
        addUprightPiano(builder, {.placement = at({pianoX, 0.f, -0.15f})});
        addPianoBench(builder, {.placement = at({1.65f, 0.f, 0.1f})});
        addStool(builder, {.placement = at({2.25f, 0.f, 0.1f}, turnY(20.f))});
        addOfficeChair(builder, {.placement = at({2.95f, 0.f, 0.f}, turnY(-25.f))});
        addStripedDoll(builder,
                       {.placement = at({-1.05f, 0.415f, 0.05f}, turnY(-15.f))});

        builder.rect(
            {.name = "Key", .colour = {1.f, 0.96f, 0.9f}, .intensity = 70.f},
            {-2.6f, 2.9f, 3.f},
            {0.f, 0.5f, 0.f},
            {1.8f, 1.2f});
        builder.rect(
            {.name = "Fill", .colour = {0.88f, 0.94f, 1.f}, .intensity = 30.f},
            {3.2f, 2.4f, 2.8f},
            {0.6f, 0.5f, 0.f},
            {1.4f, 1.4f});
        builder.setEnvironment(roomLight(), 1.1f);
    }
};

CameraPose wide(double)
{
    return {.eye = {0.27f, 1.7f, 5.6f},
            .target = {0.27f, 0.6f, 0.f},
            .fieldOfView = 38.f};
}

CameraPose sofa(double)
{
    return {.eye = {-0.35f, 1.45f, 2.5f},
            .target = {-1.72f, 0.42f, 0.f},
            .fieldOfView = 36.f};
}

CameraPose sofaClose(double)
{
    return {.eye = {-1.75f, 0.92f, 0.27f},
            .target = {-1.97f, 0.62f, -0.27f},
            .fieldOfView = 48.f};
}

CameraPose piano(double)
{
    return {.eye = {-0.25f, 1.52f, 2.f},
            .target = {0.42f, 0.86f, 0.f},
            .fieldOfView = 42.f};
}

CameraPose seats(double)
{
    return {.eye = {1.75f, 1.35f, 2.3f},
            .target = {2.28f, 0.4f, 0.05f},
            .fieldOfView = 40.f};
}

// The furniture stands still, so the softest shadows cost nothing.
Look makeLook(float aperture = 0.f)
{
    auto look = Look {};
    look.tracedShadows = true;
    look.focus.aperture = aperture;
    return look;
}
} // namespace

AVENGER_STAGE("props/furniture", FurnitureGallery)
AVENGER_TAKE("props/furniture-wide", "props/furniture", wide, makeLook())
AVENGER_TAKE("props/furniture-sofa", "props/furniture", sofa, makeLook())
AVENGER_TAKE("props/furniture-sofa-close",
             "props/furniture",
             sofaClose,
             makeLook(5.6f))
AVENGER_TAKE("props/furniture-piano", "props/furniture", piano, makeLook())
AVENGER_TAKE("props/furniture-seats", "props/furniture", seats, makeLook())
} // namespace Avenger
