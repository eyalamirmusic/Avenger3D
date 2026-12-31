#include "Film/Props/Piano.h"

#include "Film/Core/Shapes.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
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

constexpr auto pi = std::numbers::pi_v<float>;

constexpr auto lidHeight = 1.25f;
constexpr auto innerWidth = 1.41f;
constexpr auto keyTop = 0.735f;
constexpr auto keyPitch = 0.0235f;
constexpr auto whiteKeys = 52;

// Where the white keys end at the front and go under the fallboard behind.
constexpr auto keyFront = 0.25f;
constexpr auto keyBack = 0.085f;

constexpr auto fallboardLean = 13.f;

Primitive box(const Vec3& size, const Vec3& centre, float edge = 0.003f)
{
    return transformed(roundedBox(size, edge, 3), at(centre));
}

MaterialHandle brass(StageBuilder& builder)
{
    auto material = Materials::nickel(builder, 0.24f);
    material.name = "PianoBrass";
    material.baseColourFactor = {0.78f, 0.55f, 0.24f, 1.f};
    return builder.material(std::move(material));
}

// A side of the case, seen from the bass end: z to the right.
Primitive sidePanel()
{
    auto outline = roundedOutline({{-0.29f, 0.09f},
                                   {0.04f, 0.09f},
                                   {0.04f, 0.6f},
                                   {0.27f, 0.6f},
                                   {0.292f, 0.63f},
                                   {0.292f, 0.752f},
                                   {0.13f, 0.77f},
                                   {0.052f, 0.86f},
                                   {0.042f, 1.226f},
                                   {-0.29f, 1.226f}},
                                  0.018f,
                                  6);
    return extrude(outline, 0.04f, {.edge = 0.004f});
}

Primitive caseMesh()
{
    auto mesh = Primitive {};
    auto side = transformed(sidePanel(), at({}, turnY(-90.f)));

    for (auto end: {-1.f, 1.f})
    {
        append(mesh, transformed(side, at({end * 0.724f, 0.f, 0.f})));

        // Toe block and front leg.
        append(mesh,
               box({0.056f, 0.055f, 0.59f}, {end * 0.716f, 0.0725f, 0.f}, 0.008f));
        auto leg = transformed(roundedBox({0.05f, 0.51f, 0.05f}, 0.005f, 3),
                               at({end * 0.716f, 0.352f, 0.248f}));
        append(mesh,
               deformed(std::move(leg),
                        [&](Vec3 point)
                        {
                            auto down =
                                std::clamp((0.6f - point.y) / 0.5f, 0.f, 1.f);
                            auto scale = 1.f - 0.25f * down;
                            point.x =
                                end * 0.716f + (point.x - end * 0.716f) * scale;
                            point.z = 0.248f + (point.z - 0.248f) * scale;
                            return point;
                        }));

        // The block between the last key and the side.
        append(mesh,
               box({0.089f, 0.06f, 0.175f}, {end * 0.6575f, 0.727f, 0.17f}, 0.005f));
    }

    // Front above the keys, a rail over it, and the front below them.
    append(mesh, box({innerWidth, 0.41f, 0.018f}, {0.f, 1.005f, 0.018f}));
    append(mesh, box({innerWidth, 0.018f, 0.024f}, {0.f, 1.215f, 0.021f}));
    append(mesh, box({innerWidth, 0.47f, 0.02f}, {0.f, 0.365f, 0.02f}, 0.004f));
    append(mesh, box({innerWidth, 0.075f, 0.035f}, {0.f, 0.09f, 0.022f}, 0.004f));

    // Key bed, and the slip in front of the keys.
    append(mesh, box({innerWidth, 0.05f, 0.27f}, {0.f, 0.635f, 0.145f}, 0.004f));
    append(mesh, box({innerWidth, 0.076f, 0.022f}, {0.f, 0.691f, 0.268f}, 0.005f));

    // The rear part of the top.
    append(mesh,
           box({1.5f, 0.022f, 0.115f}, {0.f, lidHeight - 0.011f, -0.2425f}, 0.005f));
    return mapBox(std::move(mesh));
}

// The unlacquered back: a soundboard behind five posts.
Primitive backMesh()
{
    auto mesh = box({innerWidth, 1.12f, 0.012f}, {0.f, 0.66f, -0.235f}, 0.002f);

    for (int i = -2; i <= 2; ++i)
        append(mesh,
               box({0.075f, 1.1f, 0.05f},
                   {0.32f * static_cast<float>(i), 0.65f, -0.266f}));

    for (auto y: {0.14f, 1.18f})
        append(mesh, box({innerWidth, 0.09f, 0.045f}, {0.f, y, -0.266f}));

    return mapBox(std::move(mesh));
}

// ---- Keys

float whiteKeyX(int index)
{
    return (static_cast<float>(index) - 0.5f * static_cast<float>(whiteKeys - 1))
           * keyPitch;
}

// 0 is A, 1 is B and so on up to G.
int noteOf(int whiteKey)
{
    return whiteKey % 7;
}

// Used keys do not lie dead level.
float settling(int key)
{
    return 0.00035f * std::sin(static_cast<float>(key) * 2.4f + 1.f);
}

Primitive whiteTops()
{
    auto length = keyFront - keyBack;
    auto top = roundedBox({keyPitch - 0.0009f, 0.0032f, length}, 0.0009f, 2);
    auto mesh = Primitive {};

    for (int i = 0; i < whiteKeys; ++i)
        append(mesh,
               transformed(top,
                           at({whiteKeyX(i),
                               keyTop - 0.0016f + settling(i),
                               0.5f * (keyFront + keyBack)})));

    return mesh;
}

// The duller fronts under the tops' lips.
Primitive whiteBodies()
{
    auto length = keyFront - keyBack - 0.0022f;
    auto body = chamferedBox({keyPitch - 0.0014f, 0.02f, length}, 0.0006f);
    auto mesh = Primitive {};

    for (int i = 0; i < whiteKeys; ++i)
        append(mesh,
               transformed(body,
                           at({whiteKeyX(i),
                               keyTop - 0.013f + settling(i),
                               keyBack + 0.5f * length})));

    return mesh;
}

Primitive blackTops()
{
    constexpr auto height = 0.0125f;
    constexpr auto length = 0.097f;
    auto key = deformed(roundedBox({0.0112f, height, length}, 0.0017f, 2),
                        [](Vec3 point)
                        {
                            auto up = point.y / height + 0.5f;
                            auto forwards = point.z / length + 0.5f;
                            point.x *= 1.f - 0.17f * up;
                            point.z -= 0.0065f * up * forwards * forwards;
                            return point;
                        });
    auto mesh = Primitive {};

    // How far each sharp is off the middle between its two white keys.
    auto offsetAfter = [](int note)
    {
        switch (note)
        {
            case 0:
                return 0.0018f;
            case 2:
                return -0.0018f;
            case 3:
                return 0.0018f;
            case 5:
                return -0.0022f;
            default:
                return 0.f;
        }
    };

    for (int i = 0; i < whiteKeys - 1; ++i)
    {
        auto note = noteOf(i);

        if (note == 1 || note == 4)
            continue;

        append(mesh,
               transformed(key,
                           at({whiteKeyX(i) + 0.5f * keyPitch + offsetAfter(note),
                               keyTop + 0.5f * height - 0.0008f + settling(i + 31),
                               keyBack + 0.5f * length + 0.002f})));
    }

    return mesh;
}

NodeHandle addKeys(StageBuilder& builder, NodeHandle root)
{
    builder.add("PianoWhiteKeys",
                whiteTops(),
                builder.material(Materials::pianoKeyWhite(builder)),
                {},
                root);
    builder.add(
        "PianoKeyFronts",
        whiteBodies(),
        builder.material(Materials::mattePlastic(builder, {0.5f, 0.45f, 0.36f})),
        {},
        root);
    builder.add("PianoBlackKeys",
                blackTops(),
                builder.material(Materials::pianoKeyBlack(builder)),
                {},
                root);
    builder.add(
        "PianoKeyFelt",
        mapBox(
            box({1.226f, 0.005f, 0.006f}, {0.f, keyTop + 0.0125f, 0.092f}, 0.0015f)),
        builder.material(Materials::felt(builder, {0.16f, 0.012f, 0.016f})),
        {},
        root);
    return builder.group(
        "PianoMiddleC", at({whiteKeyX(23), keyTop, keyFront}), root);
}

// ---- Fallboard, its own origin on the hinge, the board standing on +Y

// A brass plate facing +Z with a screw at either end.
Primitive plate(const Vec2& size, float screwInset, int screws)
{
    auto mesh = roundedBox({size.x, size.y, 0.003f}, 0.001f, 2);
    auto screw = transformed(lathe({{0.f, 0.f},
                                    {0.0028f, 0.f},
                                    {0.0024f, 0.0009f},
                                    {0.0008f, 0.0012f},
                                    {0.0006f, 0.0004f},
                                    {0.f, 0.0004f}},
                                   {.segments = 12}),
                             at({0.f, 0.f, 0.0014f}, turnX(90.f)));
    auto span = size.x - 2.f * screwInset;

    for (int i = 0; i < screws; ++i)
    {
        auto share = static_cast<float>(i) / static_cast<float>(screws - 1) - 0.5f;
        append(mesh, transformed(screw, at({span * share, 0.f, 0.f})));
    }

    return mesh;
}

MaterialHandle letteringMaterial(StageBuilder& builder)
{
    auto canvas = Canvas {1024, 160};
    canvas.clear(hex(0xb58c45, 0.f));
    canvas.drawText("AVENGER",
                    {512.f, 80.f},
                    128.f,
                    hex(0xcaa055),
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true,
                     .letterSpacing = 0.32f});
    return decalMaterial(builder, "PianoLettering", canvas, 0.3f);
}

NodeHandle addFallboard(StageBuilder& builder,
                        NodeHandle root,
                        MaterialHandle black,
                        MaterialHandle metal)
{
    auto board = builder.group(
        "PianoFallboard", at({0.f, 0.762f, 0.105f}, turnX(-fallboardLean)), root);
    constexpr auto width = innerWidth - 0.006f;

    auto wood = box({width, 0.262f, 0.016f}, {0.f, 0.131f, 0.f}, 0.004f);

    // Its front edge, folded over: the ledge along the top when it is open.
    append(wood, box({width, 0.03f, 0.036f}, {0.f, 0.247f, 0.015f}, 0.007f));

    // The music desk, folded into the board.
    auto desk = rectangleOutline({0.86f, 0.088f}, 0.012f, 6);
    append(wood,
           transformed(extrude(desk, 0.012f, {.edge = 0.0035f}),
                       at({0.f, 0.165f, 0.009f})));
    builder.add("PianoFallboardWood", mapBox(std::move(wood)), black, {}, board);

    auto fittings =
        transformed(plate({1.3f, 0.02f}, 0.03f, 14), at({0.f, 0.012f, 0.009f}));

    for (auto x: {-0.27f, 0.27f})
        append(fittings,
               transformed(plate({0.05f, 0.013f}, 0.009f, 3),
                           at({x, 0.106f, 0.0095f})));

    append(
        fittings,
        transformed(plate({0.05f, 0.014f}, 0.006f, 2), at({0.f, 0.247f, 0.0325f})));
    append(fittings, box({0.05f, 0.002f, 0.004f}, {0.f, 0.2095f, 0.013f}, 0.0008f));
    builder.add("PianoFittings", std::move(fittings), metal, {}, board);

    // The hinge's crease and the lock's slot.
    auto slots = box({1.3f, 0.0014f, 0.0032f}, {0.f, 0.0175f, 0.0092f}, 0.0005f);
    append(slots, box({0.022f, 0.0055f, 0.0032f}, {0.f, 0.247f, 0.0327f}, 0.0005f));
    builder.add("PianoSlots",
                std::move(slots),
                builder.material(Materials::rubber(builder)),
                {},
                board);

    builder.add("PianoLettering",
                makePanel(0.224f, 0.035f),
                letteringMaterial(builder),
                at({0.f, 0.06f, 0.0087f}),
                board);
    return board;
}

// ---- Below

// A brass paddle from its hinge at the origin towards +Z, along the floor.
Primitive pedalMesh()
{
    auto outline = smoothOutline({{-0.009f, 0.02f},
                                  {-0.009f, -0.05f},
                                  {-0.017f, -0.085f},
                                  {-0.023f, -0.125f},
                                  {-0.012f, -0.147f},
                                  {0.012f, -0.147f},
                                  {0.023f, -0.125f},
                                  {0.017f, -0.085f},
                                  {0.009f, -0.05f},
                                  {0.009f, 0.02f}},
                                 8);
    auto pedal = transformed(extrude(outline, 0.011f, {.edge = 0.004f}),
                             at({}, turnX(-90.f)));
    return deformed(std::move(pedal),
                    [](Vec3 point)
                    {
                        auto out = std::clamp(point.z / 0.147f, 0.f, 1.f);
                        point.y += 0.012f * std::sin(pi * out) - 0.008f * out * out;
                        return point;
                    });
}

Primitive casterMetal()
{
    auto mesh = Primitive {};

    for (auto x: {-0.716f, 0.716f})
        for (auto z: {-0.24f, 0.245f})
        {
            append(mesh,
                   transformed(
                       frustum(
                           0.021f, 0.021f, 0.018f, {.edge = 0.003f, .segments = 32}),
                       at({x - 0.009f, 0.021f, z}, turnZ(-90.f))));

            for (auto side: {-0.0125f, 0.0125f})
                append(mesh,
                       box({0.003f, 0.032f, 0.022f}, {x + side, 0.031f, z}, 0.001f));

            append(mesh, box({0.044f, 0.004f, 0.05f}, {x, 0.0445f, z}, 0.001f));
        }

    return mesh;
}

// A keyhole's oval ring under the key slip, and the plate its lock closes on.
Primitive lockMesh()
{
    auto ring = transformed(torus(0.008f, 0.0016f, {.segments = 32, .around = 10}),
                            at({0.f, 0.635f, 0.2805f}, turnX(90.f)));
    ring = deformed(std::move(ring),
                    [](Vec3 point)
                    {
                        point.y = 0.635f + (point.y - 0.635f) * 1.4f;
                        return point;
                    });
    append(ring, box({0.075f, 0.002f, 0.014f}, {0.f, 0.7295f, 0.268f}, 0.0008f));
    return ring;
}

// ---- On the lid

struct DollPlace
{
    TRS placement {};
    NodeHandle parent {};
    bool sits = true;
};

MaterialHandle jerseyMaterial(StageBuilder& builder)
{
    auto canvas = Canvas {64, 512};
    const Rgba stripes[] = {
        hex(0xc22b2f), hex(0xf0ede4), hex(0x2a55b0), hex(0xf2b632)};
    constexpr auto rowHeight = 512.f / 20.f;

    for (int i = 0; i < 20; ++i)
        canvas.fillRect(
            {0.f, rowHeight * static_cast<float>(i), 64.f, rowHeight + 1.f},
            stripes[i % 4]);

    canvas.addGrain();
    return printMaterial(builder, "DollJersey", canvas, 0.85f);
}

// Thick wool in loops all over the crown.
Primitive dollHair()
{
    auto mesh = Primitive {};
    constexpr auto golden = 2.39996f;

    for (int i = 0; i < 46; ++i)
    {
        auto down = static_cast<float>(i) / 46.f;
        auto tilt = 1.45f * std::sqrt(down);
        auto turn = golden * static_cast<float>(i);
        auto out = Vec3 {std::sin(tilt) * std::cos(turn),
                         std::cos(tilt),
                         std::sin(tilt) * std::sin(turn)};

        // Leaves the face free.
        if (out.z > 0.62f)
            continue;

        auto across = normalize(cross(out, Vec3 {0.3f, 0.2f, 1.f}));
        auto root = Vec3 {out.x * 0.053f, 0.055f + out.y * 0.052f, out.z * 0.048f};
        auto tip = root + out * 0.019f;
        append(mesh,
               sweep({root - across * 0.007f,
                      tip - across * 0.007f,
                      tip + across * 0.007f,
                      root + across * 0.007f},
                     0.0034f,
                     {.samplesPerSpan = 3, .capSegments = 2, .around = 6}));
    }

    return mesh;
}

DollParts buildDoll(StageBuilder& builder, const DollPlace& place)
{
    auto parts = DollParts {};
    parts.root = builder.group("StripedDoll", place.placement, place.parent);
    auto root = parts.root;

    auto cloth = [&](const Vec3& colour)
    { return builder.material(Materials::felt(builder, colour)); };

    auto orange = cloth({0.85f, 0.19f, 0.02f});
    auto black = cloth({0.012f, 0.011f, 0.012f});
    auto trousers = cloth({0.035f, 0.13f, 0.045f});
    auto jersey = jerseyMaterial(builder);

    auto striped = [](Primitive mesh)
    { return fitUvs(mapCylinder(std::move(mesh))); };

    builder.add(
        "DollBody",
        striped(blob(
            {0.105f, 0.15f, 0.08f},
            {.boxiness = 0.35f, .top = {0.75f, 0.8f}, .bottom = {1.05f, 1.05f}})),
        jersey,
        at({0.f, 0.1f, 0.f}),
        root);

    // A knotted neckerchief.
    auto scarf = transformed(torus(0.029f, 0.0085f, {.segments = 32, .around = 12}),
                             at({0.f, 0.171f, 0.f}));
    append(scarf,
           transformed(blob({0.02f, 0.018f, 0.014f}, {.detail = 8}),
                       at({0.f, 0.166f, 0.037f})));

    for (auto side: {-1.f, 1.f})
        append(scarf,
               transformed(blob({0.016f, 0.036f, 0.007f},
                                {.boxiness = 0.5f, .top = {0.4f, 1.f}, .detail = 8}),
                           at({side * 0.01f, 0.147f, 0.043f}, turnZ(side * 24.f))));

    builder.add(
        "DollScarf", std::move(scarf), cloth({0.7f, 0.42f, 0.03f}), {}, root);

    parts.head = builder.group("DollHead", at({0.f, 0.165f, 0.f}), root);
    auto head = blend({ball({0.f, 0.055f, 0.f}, {0.057f, 0.054f, 0.05f}),
                       ball({0.f, 0.036f, 0.014f}, {0.05f, 0.032f, 0.042f}),
                       ball({0.057f, 0.05f, 0.f}, {0.01f, 0.016f, 0.012f}),
                       ball({-0.057f, 0.05f, 0.f}, {0.01f, 0.016f, 0.012f})},
                      {.softness = 0.008f, .cell = 0.0036f});
    builder.add("DollFace", std::move(head), orange, {}, parts.head);
    builder.add("DollHair", dollHair(), black, {}, parts.head);
    builder.add("DollNose",
                makeSphere(0.0135f, 28),
                cloth({0.55f, 0.02f, 0.02f}),
                at({0.f, 0.047f, 0.059f}),
                parts.head);

    // Button eyes, and a stitched smile.
    auto features = Primitive {};

    for (auto x: {-0.02f, 0.02f})
        append(features,
               transformed(lathe({{0.f, -0.003f},
                                  {0.0068f, -0.003f},
                                  {0.0068f, 0.0015f, Corner::Auto, 0.001f},
                                  {0.f, 0.0025f}},
                                 {.segments = 20}),
                           at({x, 0.068f, 0.0465f}, turnX(78.f))));

    append(features,
           sweep({{-0.027f, 0.033f, 0.0475f},
                  {-0.013f, 0.0245f, 0.0555f},
                  {0.013f, 0.0245f, 0.0555f},
                  {0.027f, 0.033f, 0.0475f}},
                 0.0014f,
                 {.around = 6}));
    builder.add("DollFeatures",
                std::move(features),
                builder.material(Materials::glossyPlastic(builder)),
                {},
                parts.head);

    // Limbs hang from their joints at the origin, along -Y.
    auto sleeve =
        builder.mesh("DollSleeve",
                     striped(transformed(capsule(0.019f, 0.075f, 0.018f, 20),
                                         at({0.f, -0.075f, 0.f}))),
                     jersey);
    auto hand = builder.mesh(
        "DollHand",
        transformed(
            merged({blob({0.036f, 0.044f, 0.024f}, {.detail = 10}),
                    transformed(blob({0.014f, 0.028f, 0.014f}, {.detail = 6}),
                                at({0.015f, 0.006f, 0.006f}, turnZ(-40.f)))}),
            at({0.f, -0.106f, 0.f})),
        orange);

    auto addArm = [&](float side)
    {
        auto arm = builder.group(
            "DollArm", at({side * 0.044f, 0.15f, 0.f}, turnZ(side * 38.f)), root);
        builder.add("DollSleeve", sleeve, {}, arm);
        builder.add("DollHand", hand, {}, arm);
        return arm;
    };

    parts.rightArm = addArm(-1.f);
    parts.leftArm = addArm(1.f);

    auto leg = builder.mesh(
        "DollLeg",
        transformed(capsule(0.021f, 0.085f, 0.023f, 20), at({0.f, -0.085f, 0.f})),
        trousers);
    auto shoe = builder.mesh(
        "DollShoe",
        transformed(blob({0.04f, 0.032f, 0.062f}, {.boxiness = 0.3f, .detail = 10}),
                    at({0.f, -0.115f, 0.012f})),
        black);

    for (auto side: {-1.f, 1.f})
    {
        auto lift = place.sits ? -84.f : -14.f;
        auto hip = builder.group(
            "DollHip",
            at({side * 0.028f, 0.032f, 0.01f}, turnY(side * 14.f) * turnX(lift)),
            root);
        builder.add("DollLeg", leg, {}, hip);
        builder.add("DollShoe", shoe, {}, hip);
    }

    return parts;
}

// Withies in and out around upright stakes; each row runs the other way.
Primitive basketMesh()
{
    constexpr auto rows = 12;
    constexpr auto stakes = 26;
    constexpr auto height = 0.1f;
    auto mesh = Primitive {};

    // Round the basket once at `turn` 0 to 1, wider towards the top.
    auto wallAt = [](float turn, float y, float outwards)
    {
        auto angle = 2.f * pi * turn;
        auto grow = 0.86f + 0.14f * y / height;
        auto squareness = [](float value)
        { return std::copysign(std::pow(std::abs(value), 0.5f), value); };
        return Vec3 {squareness(std::cos(angle)) * (0.117f * grow + outwards),
                     y,
                     squareness(std::sin(angle)) * (0.077f * grow + outwards)};
    };

    for (int row = 0; row < rows; ++row)
    {
        auto y =
            0.006f + height * static_cast<float>(row) / static_cast<float>(rows);
        auto side = row % 2 == 0 ? 1.f : -1.f;
        auto path = Vector<Vec3> {};
        constexpr auto samples = stakes * 4;

        for (int i = 0; i < samples; ++i)
        {
            auto turn = static_cast<float>(i) / static_cast<float>(samples);
            auto weave = side * std::cos(pi * stakes * turn);
            path.add(wallAt(turn, y, 0.0026f * weave));
        }

        append(mesh,
               sweep(path, 0.0041f, {.smooth = false, .closed = true, .around = 5}));
    }

    for (int i = 0; i < stakes; ++i)
    {
        auto turn = static_cast<float>(i) / static_cast<float>(stakes);
        append(mesh,
               sweep({wallAt(turn, 0.002f, 0.f), wallAt(turn, height, 0.f)},
                     0.0026f,
                     {.around = 6}));
    }

    for (auto phase: {0.f, pi})
    {
        auto rim = Vector<Vec3> {};

        for (int i = 0; i < 160; ++i)
        {
            auto turn = static_cast<float>(i) / 160.f;
            auto twist = 2.f * pi * 40.f * turn + phase;
            auto point = wallAt(turn, height, 0.0034f * std::cos(twist));
            point.y += 0.003f + 0.0034f * std::sin(twist);
            rim.add(point);
        }

        append(mesh,
               sweep(rim, 0.0042f, {.smooth = false, .closed = true, .around = 7}));
    }

    append(mesh, box({0.19f, 0.005f, 0.12f}, {0.f, 0.0035f, 0.f}, 0.002f));
    return mesh;
}

NodeHandle
    buildBasket(StageBuilder& builder, const TRS& placement, NodeHandle parent)
{
    auto root = builder.group("WickerBasket", placement, parent);
    auto green = Materials::glossyPlastic(builder, {0.012f, 0.115f, 0.085f});
    green.name = "BasketGreen";
    builder.add(
        "BasketWeave", basketMesh(), builder.material(std::move(green)), {}, root);
    return root;
}

Primitive paperPile()
{
    auto pile = Primitive {};

    for (int i = 0; i < 6; ++i)
    {
        auto n = static_cast<float>(i);
        auto curl = [n](float x, float z)
        {
            auto corner = std::max(x * 0.8f + z - 0.06f - 0.012f * n, 0.f);
            return 1.6f * corner * corner + 0.0012f * std::sin(18.f * x + n);
        };
        append(pile,
               transformed(sheet(0.21f,
                                 0.297f,
                                 curl,
                                 {.columns = 14, .rows = 18, .thickness = 0.0008f}),
                           at({0.012f * std::sin(3.f * n),
                               0.003f + 0.0022f * n,
                               0.01f * std::cos(5.f * n)},
                              turnY(70.f + 13.f * std::sin(2.3f * n)))));
    }

    return pile;
}

void addClutter(StageBuilder& builder, NodeHandle clutter)
{
    buildBasket(builder, at({0.13f, 0.f, -0.08f}, turnY(4.f)), clutter);

    auto plastic = [&](const Vec3& colour)
    { return builder.material(Materials::mattePlastic(builder, colour)); };

    // Odds and ends in the basket.
    auto white = plastic({0.62f, 0.62f, 0.6f});
    auto black = plastic({0.018f, 0.018f, 0.019f});
    builder.add("BasketBox",
                roundedBox({0.075f, 0.05f, 0.045f}, 0.005f),
                white,
                at({0.09f, 0.085f, -0.09f}, turnY(24.f) * turnX(28.f)),
                clutter);
    builder.add("BasketAdapter",
                roundedBox({0.06f, 0.045f, 0.085f}, 0.006f),
                black,
                at({0.175f, 0.08f, -0.07f}, turnY(-35.f) * turnZ(24.f)),
                clutter);

    auto loose = sweep({{0.1f, 0.05f, -0.06f},
                        {0.13f, 0.12f, -0.1f},
                        {0.19f, 0.125f, -0.12f},
                        {0.2f, 0.1f, -0.05f},
                        {0.14f, 0.115f, -0.04f},
                        {0.09f, 0.095f, -0.11f}},
                       0.0032f,
                       {.around = 8});
    append(loose,
           sweep({{-0.5f, 0.0035f, -0.21f},
                  {-0.36f, 0.0035f, -0.05f},
                  {-0.45f, 0.0035f, 0.03f},
                  {-0.58f, 0.0035f, -0.02f},
                  {-0.52f, 0.0045f, -0.12f},
                  {-0.3f, 0.0035f, -0.12f},
                  {-0.12f, 0.0035f, -0.2f}},
                 0.0032f,
                 {.around = 8}));
    builder.add("LidCables",
                std::move(loose),
                builder.material(Materials::rubber(builder)),
                {},
                clutter);

    // The blue cup on its side, crumpled paper, a white dish with a black bottle.
    auto cup = lathe({{0.f, 0.f},
                      {0.027f, 0.f, Corner::Auto, 0.004f},
                      {0.034f, 0.088f},
                      {0.0325f, 0.088f},
                      {0.0255f, 0.003f},
                      {0.f, 0.003f}},
                     {.segments = 40, .edge = 0.0006f, .edgeSegments = 2});
    builder.add("BlueCup",
                std::move(cup),
                plastic({0.09f, 0.3f, 0.46f}),
                at({-0.075f, 0.034f, 0.005f}, turnY(18.f) * turnZ(86.f)),
                clutter);

    auto crumple = [](const Vec3& point)
    {
        auto folds = std::sin(95.f * point.x + 40.f * point.z)
                         * std::sin(80.f * point.y + 60.f * point.x)
                     + 0.7f * std::sin(130.f * point.z - 50.f * point.y);
        return point * (1.f + 0.09f * folds);
    };
    builder.add(
        "CrumpledPaper",
        withFlatNormals(blob({0.075f, 0.042f, 0.055f},
                             {.boxiness = 0.2f, .detail = 14, .deform = crumple})),
        white,
        at({-0.165f, 0.019f, 0.01f}),
        clutter);
    builder.add("Dish",
                lathe({{0.f, 0.f},
                       {0.05f, 0.f},
                       {0.072f, 0.013f},
                       {0.07f, 0.014f},
                       {0.05f, 0.003f},
                       {0.f, 0.003f}},
                      {.segments = 48}),
                white,
                at({-0.29f, 0.f, -0.02f}),
                clutter);
    builder.add("Bottle",
                lathe({{0.f, 0.f},
                       {0.014f, 0.f},
                       {0.014f, 0.038f},
                       {0.008f, 0.043f},
                       {0.008f, 0.056f},
                       {0.f, 0.056f}},
                      {.segments = 28, .edge = 0.002f}),
                black,
                at({-0.3f, 0.0035f, -0.015f}),
                clutter);

    // The yellow chick, leaning on the basket.
    auto chick = builder.group(
        "YellowChick", at({0.292f, 0.f, -0.1f}, turnY(20.f) * turnZ(-9.f)), clutter);
    auto chickBody =
        blend({ball({0.f, 0.042f, 0.f}, {0.036f, 0.042f, 0.036f}),
               ball({0.f, 0.1f, 0.004f}, {0.03f, 0.029f, 0.029f}),
               ball({0.036f, 0.05f, 0.004f}, {0.012f, 0.026f, 0.018f}),
               ball({-0.036f, 0.05f, 0.004f}, {0.012f, 0.026f, 0.018f}),
               limb({0.f, 0.125f, 0.f}, {0.006f, 0.142f, -0.004f}, 0.006f, 0.004f)},
              {.softness = 0.01f, .cell = 0.0036f});
    builder.add("ChickBody",
                std::move(chickBody),
                builder.material(Materials::felt(builder, {0.85f, 0.55f, 0.03f})),
                {},
                chick);
    builder.add("ChickBeak",
                transformed(cone(0.009f, 0.02f, {.segments = 20}),
                            at({0.f, 0.097f, 0.029f}, turnX(90.f))),
                builder.material(Materials::felt(builder, {0.8f, 0.2f, 0.02f})),
                {},
                chick);
    auto eye = makeSphere(0.004f, 12);
    builder.add("ChickEyes",
                merged({transformed(eye, at({-0.012f, 0.109f, 0.0285f})),
                        transformed(eye, at({0.012f, 0.109f, 0.0285f}))}),
                builder.material(Materials::glossyPlastic(builder)),
                {},
                chick);

    auto paper = builder.material("Paper", {0.72f, 0.72f, 0.7f}, 0.85f);
    builder.add("PaperPile", paperPile(), paper, at({0.555f, 0.f, -0.13f}), clutter);
}
} // namespace

PianoParts addUprightPiano(StageBuilder& builder, const PianoOptions& options)
{
    auto parts = PianoParts {};
    auto root = builder.group("Piano", options.placement, options.parent);
    parts.root = root;

    auto black = builder.material(Materials::pianoBlack(builder));
    auto metal = brass(builder);

    builder.add("PianoCase", caseMesh(), black, {}, root);
    builder.add("PianoBack",
                backMesh(),
                builder.material(Materials::wood(builder,
                                                 {.tone = Materials::WoodTone::Birch,
                                                  .grain = Materials::Grain::AlongV,
                                                  .roughness = 0.6f})),
                {},
                root);
    parts.keys = addKeys(builder, root);
    parts.fallboard = addFallboard(builder, root, black, metal);

    constexpr auto lidHinge = -0.184f;
    constexpr auto lidDepth = 0.25f;
    parts.lid = builder.group("PianoLid", at({0.f, lidHeight, lidHinge}), root);
    builder.add(
        "PianoLidBoard",
        mapBox(
            box({1.5f, 0.022f, lidDepth}, {0.f, -0.011f, 0.5f * lidDepth}, 0.006f)),
        black,
        {},
        parts.lid);

    auto fixedMetal = merged({casterMetal(), lockMesh()});
    append(fixedMetal,
           box({1.42f, 0.0016f, 0.008f}, {0.f, lidHeight, lidHinge}, 0.0006f));
    builder.add("PianoCasters", std::move(fixedMetal), metal, {}, root);

    builder.add("PianoKeyhole",
                transformed(roundedBox({0.012f, 0.02f, 0.002f}, 0.0008f, 1),
                            at({0.f, 0.635f, 0.2805f})),
                builder.material(Materials::rubber(builder)),
                {},
                root);

    auto pedal = builder.mesh("PianoPedal", pedalMesh(), metal);
    auto slots = Primitive {};

    for (int i = 0; i < 3; ++i)
    {
        auto x = 0.085f * static_cast<float>(i - 1);
        parts.pedals[static_cast<std::size_t>(i)] =
            builder.add("PianoPedal", pedal, at({x, 0.085f, 0.03f}), root);
        append(slots, box({0.03f, 0.04f, 0.004f}, {x, 0.085f, 0.0395f}, 0.001f));
    }

    builder.add("PianoPedalSlots",
                mapBox(std::move(slots)),
                builder.material(Materials::felt(builder, {0.012f, 0.012f, 0.012f})),
                {},
                root);

    parts.lidTop = builder.group("PianoLidTop", at({0.f, lidHeight, 0.f}), root);
    parts.clutter = builder.group("PianoClutter", {}, parts.lidTop);

    if (options.hasClutter)
        addClutter(builder, parts.clutter);

    // On its back, head to the treble, a hand over the edge.
    if (options.hasDoll)
        buildDoll(
            builder,
            {.placement = at({0.305f, 0.045f, 0.03f}, turnY(-83.f) * turnX(-84.f)),
             .parent = parts.clutter,
             .sits = false});

    return parts;
}

DollParts addStripedDoll(StageBuilder& builder, const DollOptions& options)
{
    return buildDoll(builder,
                     {.placement = options.placement, .parent = options.parent});
}

NodeHandle addWickerBasket(StageBuilder& builder, const BasketOptions& options)
{
    return buildBasket(builder, options.placement, options.parent);
}
} // namespace Avenger::Props
