#include "Film/Props/Sofa.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto sofaWidth = 2.f;
constexpr auto seatHeight = 0.42f;

// Where the sitters are, from the middle.
constexpr auto sitterSpacing = 0.62f;

// The backrest leans back by this, from the line where its face meets the seat.
constexpr auto lean = 14.f;
constexpr auto backFootHeight = 0.315f;
constexpr auto backFootZ = -0.215f;

// A flat stuffed pad: a box with a sewn and buttoned face on it, and piping
// where the two meet. It lies on y = 0, its face up.
struct PadShape
{
    float depth = 0.6f;
    float thickness = 0.08f;
    int columns = 12;
    int rows = 4;

    // How high the squares swell above the piping.
    float swell = 0.036f;

    // Added to the face: how sitters have pressed it down.
    HeightFunction sag;
};

constexpr auto padCorner = 0.035f;

float bump(float distance, float width)
{
    auto share = distance / width;
    return std::exp(-share * share);
}

// 1 over most of a square, falling steeply into the seams at -1 and 1.
float swelling(float place)
{
    auto edge = std::pow(std::abs(place), 2.6f);
    return std::pow(std::max(1.f - edge, 0.f), 0.62f);
}

float unevenness(float x, float z)
{
    return std::sin(23.f * x + 11.f * z + 1.3f) * std::sin(9.f * x - 27.f * z)
           + 0.6f * std::sin(51.f * x + 1.9f * std::sin(17.f * z));
}

class PadFace
{
public:
    explicit PadFace(const PadShape& shapeToUse)
        : shape(shapeToUse)
        , cell {sofaWidth / static_cast<float>(shape.columns),
                shape.depth / static_cast<float>(shape.rows)}
    {
    }

    Vec2 seamAt(int column, int row) const
    {
        return {cell.x * static_cast<float>(column) - 0.5f * sofaWidth,
                cell.y * static_cast<float>(row) - 0.5f * shape.depth};
    }

    float height(float x, float z) const
    {
        auto border = std::min(0.5f * sofaWidth - std::abs(x),
                               0.5f * shape.depth - std::abs(z));
        auto inwards = std::clamp(border / 0.05f, 0.f, 1.f);
        auto roll = std::sqrt(1.f - (1.f - inwards) * (1.f - inwards));

        auto column = (x + 0.5f * sofaWidth) / cell.x;
        auto row = (z + 0.5f * shape.depth) / cell.y;
        auto pillow = swelling(2.f * (column - std::floor(column)) - 1.f)
                      * swelling(2.f * (row - std::floor(row)) - 1.f);

        auto toButton = Vec2 {(column - std::round(column)) * cell.x,
                              (row - std::round(row)) * cell.y};
        auto distance = length(toButton);
        auto angle = std::atan2(toButton.y, toButton.x);

        // The leather puckers around a button, differently at each.
        auto phase = 2.1f * std::round(column) + 3.7f * std::round(row);
        auto pucker = std::cos(9.f * angle + phase) * bump(distance - 0.03f, 0.018f);

        auto pressed = shape.sag ? shape.sag(x, z) : 0.f;
        auto padding = 0.42f + 0.58f * pillow - 0.3f * bump(distance, 0.02f);
        return roll
               * (shape.swell * padding + 0.0011f * pucker
                  + 0.0011f * unevenness(x, z) * pillow - pressed);
    }

private:
    const PadShape& shape;
    Vec2 cell;
};

// Moves what is in the corners of a rectangle onto quarter circles.
Vec3 roundCorner(Vec3 point, float depth)
{
    auto inner = Vec2 {0.5f * sofaWidth - padCorner, 0.5f * depth - padCorner};
    auto across = (std::abs(point.x) - inner.x) / padCorner;
    auto along = (std::abs(point.z) - inner.y) / padCorner;

    if (across <= 0.f || along <= 0.f)
        return point;

    auto x = across * std::sqrt(1.f - 0.5f * along * along);
    auto z = along * std::sqrt(1.f - 0.5f * across * across);
    point.x = std::copysign(inner.x + padCorner * x, point.x);
    point.z = std::copysign(inner.y + padCorner * z, point.z);
    return point;
}

Primitive buttonMesh()
{
    constexpr auto r = 0.0115f;
    return lathe(smoothProfile({{r, -0.5f * r},
                                {1.02f * r, 0.f},
                                {0.75f * r, 0.42f * r},
                                {0.f, 0.6f * r}},
                               3),
                 {.segments = 16});
}

Primitive padMesh(const PadShape& shape)
{
    auto face = PadFace {shape};
    auto cellsAcross = 16;

    auto top = sheet(
        sofaWidth,
        shape.depth,
        [&](float x, float z) { return face.height(x, z); },
        {.columns = shape.columns * cellsAcross, .rows = shape.rows * cellsAcross});
    top =
        deformed(std::move(top),
                 [&](const Vec3& point) { return roundCorner(point, shape.depth); });
    auto pad = transformed(std::move(top), at({0.f, shape.thickness, 0.f}));

    auto button = buttonMesh();

    for (int column = 1; column < shape.columns; ++column)
        for (int row = 1; row < shape.rows; ++row)
        {
            auto place = face.seamAt(column, row);
            auto height = shape.thickness + face.height(place.x, place.y) - 0.0005f;
            append(pad, transformed(button, at({place.x, height, place.y})));
        }

    // The box below, its rim hidden by the piping.
    auto outline = rectangleOutline({sofaWidth, shape.depth}, padCorner, 6);
    append(pad,
           transformed(extrude(outline, shape.thickness, {.edge = 0.006f}),
                       at({0.f, 0.5f * shape.thickness, 0.f}, turnX(-90.f))));

    auto addPiping = [&](float height)
    {
        auto path = Vector<Vec3> {};

        for (const auto& point: outline)
            path.add(Vec3 {point.x, height, point.y});

        append(pad,
               sweep(path, 0.0048f, {.smooth = false, .closed = true, .around = 8}));
    };

    addPiping(shape.thickness);
    addPiping(0.006f);
    return pad;
}

// One tube from the front foot over the seat's rail to the rear foot, and one
// that carries the backrest.
Primitive frameMesh()
{
    auto mesh = Primitive {};
    constexpr auto tubeRadius = 0.0115f;

    auto addTube = [&](const Vector<Vec3>& corners)
    {
        append(mesh,
               sweep(roundedPath(corners, 0.045f),
                     tubeRadius,
                     {.smooth = false,
                      .startCap = Cap::Flat,
                      .endCap = Cap::Flat,
                      .capEdge = 0.003f,
                      .around = 20}));
    };

    for (auto side: {-1.f, 1.f})
    {
        auto x = side * 0.8f;
        addTube({{x, 0.008f, 0.37f},
                 {x, 0.272f, 0.34f},
                 {x, 0.272f, -0.3f},
                 {x, 0.008f, -0.36f}});
        addTube({{x, 0.262f, -0.12f}, {x, 0.262f, -0.317f}, {x, 0.72f, -0.422f}});
    }

    for (auto z: {0.3f, -0.27f})
        addTube({{-0.8f, 0.264f, z}, {0.8f, 0.264f, z}});

    return mesh;
}

Primitive feetMesh()
{
    auto mesh = Primitive {};

    for (auto x: {-0.8f, 0.8f})
        for (auto z: {0.3707f, -0.3618f})
            append(mesh,
                   transformed(frustum(0.016f, 0.014f, 0.02f, {.edge = 0.003f}),
                               at({x, 0.f, z})));

    return mesh;
}

float sagOf(float x, float z, float wear)
{
    auto pressed = 0.f;

    for (int i = -1; i <= 1; ++i)
    {
        auto along = (x - static_cast<float>(i) * sitterSpacing) / 0.24f;
        auto across = (z + 0.03f) / 0.2f;
        pressed += std::exp(-along * along - across * across);
    }

    return 0.011f * wear * pressed;
}
} // namespace

SofaParts addSofa(StageBuilder& builder, const SofaOptions& options)
{
    auto parts = SofaParts {};
    auto root = builder.group("Sofa", options.placement, options.parent);
    parts.root = root;

    // Finer than the kit's grain, which looks coarse at half a metre.
    auto hide = Materials::leather(
        builder,
        {.colour = {0.0105f, 0.0112f, 0.0128f}, .gloss = 0.75f, .wear = 0.1f});
    auto leather = builder.material(Materials::scaled(std::move(hide), 0.65f));
    auto chrome = builder.material(Materials::chrome(builder));
    auto rubber = builder.material(Materials::rubber(builder));

    auto seat = PadShape {.depth = 0.64f,
                          .rows = 3,
                          .swell = 0.034f,
                          .sag = [&](float x, float z)
                          { return sagOf(x, z, options.wear); }};
    auto seatFace = seat.thickness + seat.swell;
    parts.seatPad = builder.add("SofaSeat",
                                padMesh(seat),
                                leather,
                                at({0.f, seatHeight - seatFace, 0.09f}, turnX(-1.f)),
                                root);

    auto back = PadShape {.depth = 0.56f, .thickness = 0.07f, .rows = 4};
    auto upright = turnX(90.f - lean);
    auto alongBack = upright * Vec3 {0.f, 0.f, -1.f};
    auto outOfBack = upright * Vec3 {0.f, 1.f, 0.f};
    auto backFoot = Vec3 {0.f, backFootHeight, backFootZ};
    auto backCentre =
        backFoot + alongBack * (0.5f * back.depth) - outOfBack * back.thickness;
    parts.backPad = builder.add(
        "SofaBack", padMesh(back), leather, at(backCentre, upright), root);

    builder.add("SofaFrame", frameMesh(), chrome, {}, root);
    builder.add("SofaFeet", feetMesh(), rubber, {}, root);

    // The board under the seat's springs.
    builder.add("SofaBase",
                mapBox(roundedBox({1.9f, 0.022f, 0.56f}, 0.004f, 2)),
                builder.material(Materials::felt(builder, {0.012f, 0.012f, 0.012f})),
                at({0.f, 0.29f, 0.1f}),
                root);

    auto onBack = [&](float along)
    { return backFoot + alongBack * along + outOfBack * (0.7f * back.swell); };

    for (int i = 0; i < 3; ++i)
    {
        auto x = sitterSpacing * static_cast<float>(1 - i);
        auto across = Vec3 {x, 0.f, 0.f};
        auto& sitter = parts.seats[static_cast<std::size_t>(i)];
        sitter.hips =
            builder.group("SofaHips", at({x, seatHeight - 0.02f, -0.02f}), root);
        sitter.back = builder.group(
            "SofaBackrest", at(onBack(0.42f) + across, turnX(-lean)), root);
    }

    // The body's +Y points to the head, at -X, and its front up and outwards.
    auto lyingAt = [&](const std::string& name, const Vec3& place, float raised)
    {
        auto alongSofa = turnX(-65.f) * turnZ(90.f - raised);
        return builder.group(name, at(place, alongSofa), root);
    };

    parts.lying.hips = lyingAt("SofaLyingHips", {0.2f, 0.405f, 0.05f}, 0.f);
    parts.lying.shoulders =
        lyingAt("SofaLyingShoulders", {-0.32f, 0.52f, -0.17f}, 30.f);
    parts.lying.head = lyingAt("SofaLyingHead", {-0.56f, 0.7f, -0.24f}, 50.f);
    return parts;
}
} // namespace Avenger::Props
