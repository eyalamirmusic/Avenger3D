#include "Film/Core/Shapes.h"
#include "Film/Core/Stage.h"
#include "Film/Kit/Materials/Materials.h"

#include <cmath>
#include <numbers>

namespace Avenger
{
namespace
{
using namespace Materials;

constexpr auto columns = 6;
constexpr auto rows = 9;
constexpr auto columnWidth = 0.52f;
constexpr auto rowDepth = 0.34f;
constexpr auto rowRise = 0.42f;
constexpr auto panelSide = 0.38f;
constexpr auto ballRadius = 0.09f;

// UVs in metres from each face's middle, u along the tangent and v along the
// bitangent.
EACPModels::Primitive metreBox(const Vec3& size)
{
    auto box = makeBox(size);

    for (auto& vertex: box.vertices)
    {
        auto along = vertex.tangent.xyz();
        vertex.uv1 = vertex.uv0;
        vertex.uv0 = {dot(vertex.position, along),
                      dot(vertex.position, cross(vertex.normal, along))};
    }

    return box;
}

// UVs in metres along the equator and down from the top.
EACPModels::Primitive metreBall(float radius)
{
    auto ball = makeSphere(radius, 96);
    auto halfTurn = std::numbers::pi_v<float> * radius;

    for (auto& vertex: ball.vertices)
        vertex.uv0 = {vertex.uv0.x * 2.f * halfTurn, vertex.uv0.y * halfTurn};

    return ball;
}

// Rings and bars, plain enough to see which way up a picture is.
ImageData testPicture()
{
    auto picture = ColourImage {256, 256};

    auto drawRow = [&](int y)
    {
        for (int x = 0; x < 256; ++x)
        {
            auto uv = Vec2 {static_cast<float>(x), static_cast<float>(y)} / 255.f;
            auto rings = std::sin(length(uv - Vec2 {0.5f, 0.6f}) * 50.f);
            auto colour = lerp(Vec3 {0.03f, 0.12f, 0.35f}, Vec3 {0.9f, 0.45f, 0.1f}, uv.x);
            colour = colour * (rings > 0.f ? 1.f : 0.3f);
            picture.at(x, y) = uv.y < 0.15f ? Vec3 {0.9f, 0.9f, 0.9f} : colour;
        }
    };
    forEachRow(256, drawRow);
    return packColour(picture, "test-picture");
}

// A dim room with two soft boxes and a strip light, for shiny things to show.
EACPModels::HdrImage studioLight()
{
    auto image = EACPModels::HdrImage::filled(128, 64, {});

    for (int y = 0; y < image.height; ++y)
        for (int x = 0; x < image.width; ++x)
        {
            auto up = 1.f - static_cast<float>(y) / 63.f;
            auto light = Vec3 {0.2f, 0.21f, 0.23f} * (0.35f + up);
            auto isHigh = y > 10 && y < 26;

            if (isHigh && x % 64 > 10 && x % 64 < 26)
                light = {5.f, 4.8f, 4.5f};

            if (y > 8 && y < 34 && x % 64 > 44 && x % 64 < 48)
                light = {4.f, 4.3f, 4.8f};

            image.set(x, y, light);
        }

    return image;
}

// Every material of the kit on a ball and on a panel, 6 to a step, from the
// left and from the top step down; docs/claude/kit-materials.md has the order.
class MaterialsGallery final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto grey = builder.material(studioGrey(builder));
        builder.add("Floor", metreBox({12.f, 0.02f, 12.f}), grey, at({0.f, -0.01f, 3.f}));

        for (int row = 0; row < rows - 1; ++row)
        {
            auto height = static_cast<float>(rows - 1 - row) * rowRise;
            builder.add("Step",
                        metreBox({3.6f, height, rowDepth}),
                        grey,
                        at({0.f, height * 0.5f, static_cast<float>(row) * rowDepth}));
        }

        ball = metreBall(ballRadius);
        panel = metreBox({panelSide, panelSide, 0.02f});
        count = 0;

        addRoom(builder);
        addFabrics(builder);
        addBodies(builder);
        addHardThings(builder);

        builder.rect({.name = "Key", .colour = {1.f, 0.95f, 0.88f}, .intensity = 75.f},
                     {-4.f, 5.2f, 4.6f},
                     {0.f, 1.8f, 1.4f},
                     {1.6f, 1.6f});
        builder.rect({.name = "Fill", .colour = {0.85f, 0.92f, 1.f}, .intensity = 14.f},
                     {4.2f, 2.6f, 4.f},
                     {0.f, 1.8f, 1.4f},
                     {1.f, 2.f});
        builder.setEnvironment(studioLight(), 0.55f);
    }

private:
    void addRoom(StageBuilder& builder)
    {
        show(builder, floorboards(builder));
        show(builder, wood(builder, {.tone = WoodTone::Maple}));
        show(builder, wood(builder, {.tone = WoodTone::Birch}));
        show(builder, wood(builder, {.tone = WoodTone::Oak}));
        show(builder, wood(builder, {.tone = WoodTone::Walnut}));
        show(builder, lacqueredWood(builder, {.tone = WoodTone::RedBrown}));
        show(builder, amberLacquer(builder));
        show(builder, pianoBlack(builder));
        show(builder, sunburstLacquer(builder, {.size = {0.4f, 0.4f}}));
    }

    void addFabrics(StageBuilder& builder)
    {
        show(builder, acousticFoam(builder));
        show(builder, acousticFoam(builder, foamGrey));
        show(builder, carpet(builder));
        show(builder, paintedWall(builder));
        show(builder, acousticPanel(builder));
        show(builder, leather(builder));
        show(builder, felt(builder));
        show(builder, wovenFabric(builder, {.colour = {0.32f, 0.05f, 0.04f}}));
        show(builder, denim(builder));
    }

    void addBodies(StageBuilder& builder)
    {
        show(builder, cottonJersey(builder, {0.22f, 0.012f, 0.014f}));
        auto shirt = show(builder, cottonJersey(builder));
        auto print = builder.material(clothPrint(builder, "test", testPicture()));
        builder.add("Print",
                    metreBox({0.2f, 0.2f, 0.001f}),
                    print,
                    at({0.06f, 0.08f, 0.011f}),
                    shirt);
        show(builder, camouflage(builder));
        show(builder, skin(builder, {.tone = skinFair}));
        show(builder, skin(builder, {.tone = skinTan, .shine = 0.7f}));
        show(builder, lips(builder));
        show(builder, hair(builder));
        show(builder, hair(builder, {.colour = hairBrown, .curl = 1.f}));
        show(builder, hair(builder, {.colour = hairGrey, .curl = 0.3f}));
    }

    void addHardThings(StageBuilder& builder)
    {
        show(builder, mattePlastic(builder));
        show(builder, glossyPlastic(builder));
        show(builder, glossyPlastic(builder, keyboardRed));
        show(builder, pianoKeyWhite(builder));
        show(builder, pianoKeyBlack(builder));
        show(builder, rubber(builder));
        show(builder, softTouch(builder));
        show(builder, drumHead(builder));
        show(builder, powderCoat(builder));

        show(builder, chrome(builder));
        show(builder, brushedAluminium(builder));
        show(builder, cymbalBronze(builder));
        show(builder, cymbalBronze(builder, {CymbalUvs::Planar, panelSide}));
        show(builder, nickel(builder));
        show(builder, woundString(builder));
        show(builder, microphoneGrille(builder));
        show(builder, microphoneGrille(builder, grilleSilver));
        show(builder, microphoneGrille(builder, grilleBlack));

        show(builder, popFilterMesh(builder));
        show(builder, clearGlass(builder));
        show(builder, screenGlass(builder));

        auto screen = builder.material(litScreen(builder, "test", testPicture()));
        auto place = nextPlace();
        builder.add("LitScreen",
                    makeBox({panelSide, panelSide, 0.02f}),
                    screen,
                    at(place + Vec3 {-0.03f, 0.f, -0.09f}, turnX(-12.f)));
    }

    Vec3 nextPlace()
    {
        auto column = static_cast<float>(count % columns);
        auto row = static_cast<float>(count / columns);
        ++count;
        return {(column - static_cast<float>(columns - 1) * 0.5f) * columnWidth,
                (static_cast<float>(rows - 1) - row) * rowRise + panelSide * 0.5f,
                row * rowDepth};
    }

    NodeHandle show(StageBuilder& builder, Material material)
    {
        auto name = material.name;
        auto handle = builder.material(std::move(material));
        auto place = nextPlace();
        builder.add(name + "Ball",
                    ball,
                    handle,
                    at(place + Vec3 {0.17f, ballRadius - panelSide * 0.5f, 0.1f}));
        return builder.add(name + "Panel",
                           panel,
                           handle,
                           at(place + Vec3 {-0.03f, 0.f, -0.09f}, turnX(-12.f)));
    }

    EACPModels::Primitive ball;
    EACPModels::Primitive panel;
    int count = 0;
};
} // namespace

AVENGER_STAGE("kit/materials", MaterialsGallery)
} // namespace Avenger
