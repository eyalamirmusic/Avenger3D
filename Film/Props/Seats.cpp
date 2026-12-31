#include "Film/Props/Seats.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto burgundy = Vec3 {0.05f, 0.0045f, 0.0095f};

MaterialHandle seatLeather(StageBuilder& builder, const Vec3& colour)
{
    return builder.material(Materials::leather(
        builder, {.colour = colour, .gloss = 0.55f, .wear = 0.4f}));
}

// Stands on y = 0: `size` across the top, narrower by `taper` at the foot.
Primitive taperedLeg(float size, float height, float taper)
{
    auto leg = transformed(roundedBox({size, height, size}, 0.004f, 2),
                           at({0.f, 0.5f * height, 0.f}));
    return deformed(std::move(leg),
                    [&](Vec3 point)
                    {
                        auto scale = 1.f + (taper - 1.f) * (1.f - point.y / height);
                        point.x *= scale;
                        point.z *= scale;
                        return point;
                    });
}

// A stuffed top on y = 0, its corners round from above and its middle pressed
// in a little, `height` at the middle.
Primitive padTop(const Vec2& size, float corner, float height, float pressed)
{
    auto pad = blob({size.x, 2.f * height, size.y},
                    {.boxiness = 0.86f, .boxinessAbove = 0.9f, .detail = 32});
    auto inner = Vec2 {0.5f * size.x - corner, 0.5f * size.y - corner};

    return deformed(std::move(pad),
                    [&](Vec3 point)
                    {
                        auto across = point.x / inner.x;
                        auto along = point.z / inner.y;
                        auto middle =
                            std::exp(-1.6f * (across * across + along * along));
                        point.y *=
                            point.y > 0.f ? 1.f - pressed / height * middle : 0.3f;
                        return point;
                    });
}

// ---- The piano bench

constexpr auto benchSize = Vec2 {0.55f, 0.33f};

Primitive benchKnob()
{
    auto knob = lathe({{0.f, 0.f},
                       {0.009f, 0.f},
                       {0.009f, 0.012f},
                       {0.024f, 0.015f, Corner::Auto, 0.003f},
                       {0.027f, 0.026f, Corner::Auto, 0.004f},
                       {0.022f, 0.034f, Corner::Auto, 0.003f},
                       {0.f, 0.036f}},
                      {.segments = 64});
    return deformed(std::move(knob),
                    [](Vec3 point)
                    {
                        auto radius =
                            std::sqrt(point.x * point.x + point.z * point.z);

                        if (radius < 0.015f)
                            return point;

                        auto angle = std::atan2(point.z, point.x);
                        auto scale = 1.f - 0.035f * (1.f + std::cos(8.f * angle));
                        return Vec3 {point.x * scale, point.y, point.z * scale};
                    });
}

Primitive benchFrame()
{
    auto frame = Primitive {};
    constexpr auto legHeight = 0.434f;
    auto halfX = 0.5f * benchSize.x - 0.03f;
    auto halfZ = 0.5f * benchSize.y - 0.03f;

    for (auto x: {-halfX, halfX})
        for (auto z: {-halfZ, halfZ})
            append(
                frame,
                transformed(taperedLeg(0.046f, legHeight, 0.76f), at({x, 0.f, z})));

    // The apron, one plank to a side, a hair behind the legs' faces.
    constexpr auto apron = 0.082f;
    auto y = legHeight - 0.5f * apron;

    for (auto side: {-1.f, 1.f})
    {
        append(frame,
               transformed(roundedBox({2.f * halfX, apron, 0.018f}, 0.002f, 2),
                           at({0.f, y, side * (halfZ + 0.011f)})));
        append(frame,
               transformed(roundedBox({0.018f, apron, 2.f * halfZ}, 0.002f, 2),
                           at({side * (halfX + 0.011f), y, 0.f})));
    }

    return mapBox(std::move(frame));
}

// ---- The stool

Primitive stoolLegs()
{
    auto legs = lathe({{0.f, 0.17f},
                       {0.024f, 0.175f, Corner::Auto, 0.006f},
                       {0.034f, 0.2f, Corner::Auto, 0.01f},
                       {0.034f, 0.3f, Corner::Auto, 0.008f},
                       {0.026f, 0.32f, Corner::Auto, 0.006f},
                       {0.03f, 0.345f, Corner::Auto, 0.004f},
                       {0.f, 0.35f}},
                      {.segments = 48});
    auto leg = sweep({{0.f, 0.27f, 0.02f},
                      {0.f, 0.265f, 0.08f},
                      {0.f, 0.19f, 0.145f},
                      {0.f, 0.08f, 0.17f},
                      {0.f, 0.02f, 0.2f}},
                     0.02f,
                     {.scales = {1.05f, 1.1f, 1.f, 0.8f, 0.9f}, .around = 20});

    for (auto turn: {60.f, 180.f, 300.f})
        append(legs, transformed(leg, at({}, turnY(turn))));

    return legs;
}

Primitive stoolFeet()
{
    auto feet = Primitive {};
    auto foot = frustum(0.017f, 0.014f, 0.016f, {.edge = 0.003f, .segments = 24});

    for (auto turn: {60.f, 180.f, 300.f})
    {
        auto turned = turnY(turn);
        append(feet, transformed(foot, at(turned * Vec3 {0.f, 0.f, 0.2f}, turned)));
    }

    return feet;
}

// Threads as rings, near enough at this size.
Primitive stoolScrew(float height)
{
    auto profile = Vector<ProfilePoint> {{0.f, 0.f}};

    for (auto y = 0.f; y < height; y += 0.005f)
    {
        profile.add({0.0105f, y});
        profile.add({0.0125f, y + 0.0025f});
    }

    profile.add({0.f, height});
    return lathe(profile, {.segments = 24});
}

Primitive stoolCushion()
{
    constexpr auto radius = 0.168f;
    auto cushion = lathe(smoothProfile({{radius - 0.004f, 0.f},
                                        {radius + 0.004f, 0.014f},
                                        {radius - 0.006f, 0.033f},
                                        {0.13f, 0.047f},
                                        {0.06f, 0.049f},
                                        {0.018f, 0.043f},
                                        {0.f, 0.036f}},
                                       6),
                         {.segments = 96});

    // Pleats that run to the button.
    cushion = deformed(std::move(cushion),
                       [](Vec3 point)
                       {
                           auto distance =
                               std::sqrt(point.x * point.x + point.z * point.z);
                           auto angle = std::atan2(point.z, point.x);
                           auto fold =
                               std::pow(std::abs(std::cos(6.f * angle)), 14.f);
                           auto reach = std::clamp(1.f - distance / 0.16f, 0.f, 1.f);
                           auto start = std::clamp(distance / 0.02f, 0.f, 1.f);
                           point.y -= 0.006f * fold * reach * start;
                           return point;
                       });
    append(cushion,
           transformed(lathe(smoothProfile({{0.014f, -0.004f},
                                            {0.0145f, 0.002f},
                                            {0.01f, 0.007f},
                                            {0.f, 0.009f}},
                                           4),
                             {.segments = 24}),
                       at({0.f, 0.037f, 0.f})));
    append(
        cushion,
        transformed(torus(radius, 0.004f, {.around = 10}), at({0.f, 0.001f, 0.f})));
    return mapPlanar(std::move(cushion), {0.f, 1.f, 0.f});
}

// ---- The office chair

// A long roll of the seat or the back, lying along Z and `thickness` high.
Primitive chairRoll(float width, float length, float thickness)
{
    return blob({width, thickness, length},
                {.boxiness = 0.62f, .boxinessAbove = 0.72f, .detail = 26});
}

Primitive chairFoot()
{
    auto foot = lathe({{0.f, 0.075f},
                       {0.045f, 0.08f, Corner::Auto, 0.006f},
                       {0.04f, 0.115f, Corner::Auto, 0.008f},
                       {0.027f, 0.13f, Corner::Auto, 0.004f},
                       {0.026f, 0.27f, Corner::Auto, 0.003f},
                       {0.f, 0.272f}},
                      {.segments = 32});
    auto spoke =
        sweep({{0.f, 0.1f, 0.02f}, {0.f, 0.096f, 0.12f}, {0.f, 0.075f, 0.275f}},
              0.021f,
              {.scales = {1.1f, 1.f, 0.72f}, .around = 16});

    for (int i = 0; i < 5; ++i)
        append(
            foot,
            transformed(spoke, at({}, turnY(36.f + 72.f * static_cast<float>(i)))));

    return foot;
}

Primitive chairCasters()
{
    auto casters = Primitive {};
    auto wheel = transformed(
        frustum(0.025f, 0.025f, 0.016f, {.edge = 0.004f, .segments = 28}),
        at({0.004f, 0.025f, 0.f}, turnZ(-90.f)));
    auto caster = merged({wheel, mirrored(wheel, Axis::X)});
    append(caster,
           transformed(roundedBox({0.03f, 0.022f, 0.044f}, 0.006f, 2),
                       at({0.f, 0.05f, 0.004f})));
    append(caster,
           transformed(frustum(0.006f, 0.006f, 0.03f, {.segments = 12}),
                       at({0.f, 0.05f, 0.f})));

    for (int i = 0; i < 5; ++i)
    {
        auto turned = turnY(36.f + 72.f * static_cast<float>(i));
        auto askew = turnY(31.f * static_cast<float>(i * i));
        append(casters,
               transformed(caster, at(turned * Vec3 {0.f, 0.f, 0.27f}, askew)));
    }

    return casters;
}

// The bent loop that carries one pad, from under the seat; +X is outwards.
Primitive chairArm()
{
    return sweepSection(roundedPath({{0.15f, 0.375f, 0.02f},
                                     {0.275f, 0.375f, 0.02f},
                                     {0.285f, 0.64f, -0.03f}},
                                    0.05f),
                        rectangleOutline({0.05f, 0.016f}, 0.006f, 4),
                        {.smooth = false, .up = {0.f, 1.f, 0.f}});
}
} // namespace

PianoBenchParts addPianoBench(StageBuilder& builder,
                              const PianoBenchOptions& options)
{
    auto parts = PianoBenchParts {};
    auto root = builder.group("PianoBench", options.placement, options.parent);
    parts.root = root;

    auto black = builder.material(Materials::pianoBlack(builder));

    // Satin: lacquer mirrors the white walls in the flat legs, which then look
    // pale grey from above.
    auto satin = builder.material(Materials::softTouch(builder, {0.006f, 0.006f, 0.007f}));
    builder.add("PianoBenchFrame", benchFrame(), satin, {}, root);

    // The top's own origin is where the pad lies on its board.
    constexpr auto padHeight = 0.034f;
    parts.top = builder.group(
        "PianoBenchTop", at({0.f, options.seatHeight - padHeight, 0.f}), root);
    auto board = extrude(rectangleOutline(benchSize, 0.022f, 6),
                         0.024f,
                         {.edge = 0.007f, .edgeSegments = 4});
    builder.add("PianoBenchBoard",
                mapBox(transformed(std::move(board), at({}, turnX(-90.f)))),
                black,
                at({0.f, -0.01f, 0.f}),
                parts.top);
    builder.add(
        "PianoBenchPad",
        padTop(
            {benchSize.x - 0.026f, benchSize.y - 0.026f}, 0.02f, padHeight, 0.004f),
        seatLeather(builder, burgundy),
        {},
        parts.top);

    // What the knobs turn: two steel bars that show when the top is raised.
    auto lift = Primitive {};

    for (auto x: {-0.19f, 0.19f})
        append(lift,
               transformed(roundedBox({0.02f, 0.12f, 0.2f}, 0.002f, 2),
                           at({x, -0.08f, 0.f})));

    builder.add("PianoBenchLift",
                lift,
                builder.material(Materials::powderCoat(builder)),
                {},
                parts.top);

    auto knob = builder.mesh("PianoBenchKnob",
                             benchKnob(),
                             builder.material(Materials::glossyPlastic(builder)));
    auto knobX = 0.5f * benchSize.x - 0.01f;
    parts.rightKnob = builder.add(
        "PianoBenchKnobRight", knob, at({-knobX, 0.394f, 0.f}, turnZ(90.f)), root);
    parts.leftKnob = builder.add(
        "PianoBenchKnobLeft", knob, at({knobX, 0.394f, 0.f}, turnZ(-90.f)), root);

    parts.seat.hips = builder.group(
        "PianoBenchHips", at({0.f, padHeight - 0.006f, 0.f}), parts.top);
    return parts;
}

StoolParts addStool(StageBuilder& builder, const StoolOptions& options)
{
    auto parts = StoolParts {};
    auto root = builder.group("Stool", options.placement, options.parent);
    parts.root = root;

    auto black = builder.material(Materials::pianoBlack(builder));
    builder.add("StoolLegs", stoolLegs(), black, {}, root);
    builder.add("StoolFeet",
                stoolFeet(),
                builder.material(Materials::rubber(builder)),
                {},
                root);

    constexpr auto cushionHeight = 0.0505f;
    parts.top = builder.group(
        "StoolTop", at({0.f, options.seatHeight - cushionHeight, 0.f}), root);
    builder.add(
        "StoolBoard",
        transformed(
            frustum(0.155f, 0.172f, 0.026f, {.edge = 0.006f, .segments = 96}),
            at({0.f, -0.026f, 0.f})),
        black,
        {},
        parts.top);
    builder.add("StoolCushion",
                stoolCushion(),
                seatLeather(builder, burgundy),
                {},
                parts.top);

    constexpr auto screwLength = 0.25f;
    builder.add(
        "StoolScrew",
        transformed(stoolScrew(screwLength), at({0.f, -0.02f - screwLength, 0.f})),
        builder.material(Materials::nickel(builder)),
        {},
        parts.top);

    parts.seat.hips = builder.group(
        "StoolHips", at({0.f, cushionHeight - 0.008f, 0.f}), parts.top);
    return parts;
}

OfficeChairParts addOfficeChair(StageBuilder& builder,
                                const OfficeChairOptions& options)
{
    auto parts = OfficeChairParts {};
    auto root = builder.group("OfficeChair", options.placement, options.parent);
    parts.root = root;

    auto leather = seatLeather(builder, {0.014f, 0.013f, 0.013f});
    auto plastic = builder.material(Materials::mattePlastic(builder));
    builder.add("OfficeChairFoot", chairFoot(), plastic, {}, root);
    builder.add("OfficeChairCasters",
                chairCasters(),
                builder.material(Materials::rubber(builder)),
                {},
                root);

    parts.swivel =
        builder.group("OfficeChairSwivel", at({}, turnY(options.turn)), root);
    builder.add("OfficeChairSpring",
                transformed(frustum(0.014f, 0.014f, 0.12f, {.segments = 32}),
                            at({0.f, 0.26f, 0.f})),
                builder.material(Materials::chrome(builder)),
                {},
                parts.swivel);

    auto roll = chairRoll(0.25f, 0.49f, 0.115f);
    auto seat = merged({transformed(roll, at({-0.121f, 0.42f, 0.02f})),
                        transformed(roll, at({0.121f, 0.42f, 0.02f}))});
    builder.add("OfficeChairSeat", std::move(seat), leather, {}, parts.swivel);

    auto under = merged({transformed(roundedBox({0.42f, 0.018f, 0.42f}, 0.006f, 2),
                                     at({0.f, 0.37f, 0.02f})),
                         transformed(roundedBox({0.16f, 0.04f, 0.2f}, 0.012f, 3),
                                     at({0.f, 0.352f, 0.f}))});
    append(under,
           sweepSection({{0.f, 0.36f, -0.05f},
                         {0.f, 0.365f, -0.25f},
                         {0.f, 0.44f, -0.305f},
                         {0.f, 0.68f, -0.33f}},
                        rectangleOutline({0.075f, 0.014f}, 0.005f, 3),
                        {.up = {0.f, 1.f, 0.f}}));
    builder.add("OfficeChairUnderside", std::move(under), plastic, {}, parts.swivel);

    // Its rolls stand on the hinge, leaning back.
    parts.back = builder.group(
        "OfficeChairBack", at({0.f, 0.44f, -0.225f}, turnX(-8.f)), parts.swivel);
    auto backRoll = transformed(chairRoll(0.24f, 0.57f, 0.1f), at({}, turnX(90.f)));
    auto bent = [](Vec3 point)
    {
        // Fuller at the small of the back, curling away at the top.
        auto share = (point.y - 0.27f) / 0.285f;
        point.z += 0.022f * std::cos(2.6f * (share + 0.35f)) - 0.02f;
        return point;
    };
    auto backMesh = merged({transformed(backRoll, at({-0.116f, 0.27f, 0.f})),
                            transformed(backRoll, at({0.116f, 0.27f, 0.f}))});
    builder.add("OfficeChairBackrest",
                deformed(std::move(backMesh), bent),
                leather,
                {},
                parts.back);

    auto arm = chairArm();
    builder.add("OfficeChairArms",
                merged({arm, mirrored(arm, Axis::X)}),
                plastic,
                {},
                parts.swivel);
    auto pad =
        builder.mesh("OfficeChairArmPad",
                     blob({0.066f, 0.042f, 0.27f},
                          {.boxiness = 0.6f, .boxinessAbove = 0.6f, .detail = 14}),
                     leather);

    for (auto x: {-0.285f, 0.285f})
    {
        auto isLeft = x > 0.f;
        builder.add("OfficeChairArmPad", pad, at({x, 0.655f, -0.01f}), parts.swivel);
        auto rest = builder.group(
            "OfficeChairArmRest", at({x, 0.674f, 0.05f}), parts.swivel);
        (isLeft ? parts.leftArm : parts.rightArm) = rest;
    }

    parts.seat.hips =
        builder.group("OfficeChairHips", at({0.f, 0.465f, -0.03f}), parts.swivel);
    parts.seat.back =
        builder.group("OfficeChairShoulders", at({0.f, 0.38f, 0.045f}), parts.back);
    return parts;
}
} // namespace Avenger::Props
