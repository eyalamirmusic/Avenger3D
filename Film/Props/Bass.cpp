#include "Film/Props/Bass.h"

#include "Film/Core/Shapes.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Cables.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;
using namespace BassGeometry;

constexpr auto pi = std::numbers::pi_v<float>;

// The fretboard's face along its middle, and the radius it is rounded with.
constexpr auto boardFace = 0.0525f;
constexpr auto boardRound = 0.4f;
constexpr auto boardThickness = 0.006f;
constexpr auto boardEndX = saddleX + 0.208f;
constexpr auto halfWidthAtNut = 0.023f;
constexpr auto halfWidthAtEnd = 0.0345f;
constexpr auto fretHeight = 0.0011f;

// From the middle to the outer strings.
constexpr auto spreadAtSaddle = 0.035f;
constexpr auto spreadAtNut = 0.0185f;

// From the board's rounded face to the string's underside.
constexpr auto actionAtSaddle = 0.0054f;
constexpr auto actionAtNut = 0.0017f;

constexpr auto pickupX = std::array {saddleX + 0.062f, saddleX + 0.122f};
constexpr auto pickupFace = 0.0535f;
constexpr auto pickupSize = Vec2 {0.037f, 0.112f};

constexpr auto plateTop = 0.047f;
constexpr auto meetingX = saddleX + 0.122f;
constexpr auto headLean = 9.f;

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

float alongNeck(float x)
{
    return (nutX - x) / bassScale;
}

float halfWidthAt(float x)
{
    return mix(halfWidthAtNut, halfWidthAtEnd, (nutX - x) / (nutX - boardEndX));
}

// How far the rounded board has fallen away at `y`.
float crown(float y)
{
    return std::sqrt(boardRound * boardRound - y * y) - boardRound;
}

float stringY(int string, float x)
{
    auto place = 1.f - 0.5f * static_cast<float>(string);
    return place * mix(spreadAtNut, spreadAtSaddle, alongNeck(x));
}

float backDepthAt(float x)
{
    return mix(0.0145f, 0.0185f, std::clamp(alongNeck(x) / 0.72f, 0.f, 1.f));
}

struct Finish
{
    MaterialHandle walnut;
    MaterialHandle maple;
    MaterialHandle board;
    MaterialHandle blackMetal;
    MaterialHandle plastic;
    MaterialHandle dark;
    MaterialHandle steel;
    MaterialHandle brass;
    MaterialHandle bone;
    MaterialHandle red;
    MaterialHandle thickString;
    MaterialHandle thinString;
};

Finish makeFinish(StageBuilder& builder)
{
    using Materials::Grain;
    using Materials::WoodTone;

    auto walnut = Materials::lacqueredWood(builder,
                                           {.tone = WoodTone::Walnut,
                                            .grain = Grain::AlongU,
                                            .roughness = 0.42f,
                                            .stain = {0.72f, 0.82f, 0.86f}});

    // Satin: a thin coat that only shows at a low angle.
    if (walnut.clearcoat)
    {
        walnut.clearcoat->factor = 0.3f;
        walnut.clearcoat->roughnessFactor =0.22f;
    }

    // The kit's grain is for cases seen from further away.
    auto fine = [](const Material& material) { return Materials::scaled(material, 0.28f); };
    auto wound = [&](float times)
    {
        auto material = Materials::scaled(Materials::woundString(builder), times);
        material.baseColourFactor = {1.45f, 1.5f, 1.6f, 1.f};
        return builder.material(material);
    };

    auto maple = Materials::wood(builder,
                                 {.tone = WoodTone::Maple,
                                  .grain = Grain::AlongV,
                                  .roughness = 0.36f,
                                  .stain = {1.f, 0.9f, 0.7f}});
    auto board = Materials::wood(builder,
                                 {.tone = WoodTone::Walnut,
                                  .grain = Grain::AlongV,
                                  .roughness = 0.5f,
                                  .stain = {0.2f, 0.3f, 0.5f}});
    auto brass = metal("BassBrass", {0.78f, 0.56f, 0.24f}, 0.26f);
    auto red = metal("BassRedMetal", {0.5f, 0.015f, 0.06f}, 0.25f);

    return {.walnut = builder.material(Materials::scaled(walnut, 1.6f)),
            .maple = builder.material(maple),
            .board = builder.material(board),
            .blackMetal = builder.material(
                fine(Materials::powderCoat(builder, {0.017f, 0.017f, 0.018f}))),
            .plastic = builder.material(fine(Materials::mattePlastic(builder))),
            .dark = builder.material("BassDark", {0.004f, 0.004f, 0.004f}, 0.8f),
            .steel = builder.material(Materials::nickel(builder, 0.2f)),
            .brass = builder.material(brass),
            .bone = builder.material("BassNut", {0.78f, 0.74f, 0.64f}, 0.4f),
            .red = builder.material(red),
            .thickString = wound(1.15f),
            .thinString = wound(0.8f)};
}

MaterialHandle stringMaterial(const Finish& finish, int string)
{
    return string < 3 ? finish.thickString : finish.thinString;
}

// Seen from the front, the neck to the right.
Vector<Vec2> bodyOutline()
{
    return smoothOutline({{-0.242f, 0.f},
                          {-0.234f, -0.075f},
                          {-0.198f, -0.142f},
                          {-0.13f, -0.176f},
                          {-0.055f, -0.158f},
                          {0.f, -0.13f},
                          {0.05f, -0.125f},
                          {0.1f, -0.141f},
                          {0.136f, -0.143f},
                          {0.143f, -0.124f},
                          {0.118f, -0.092f},
                          {0.09f, -0.058f},
                          {0.08f, -0.03f},
                          {0.084f, 0.f},
                          {0.09f, 0.032f},
                          {0.108f, 0.066f},
                          {0.15f, 0.1f},
                          {0.212f, 0.12f},
                          {0.268f, 0.121f},
                          {0.288f, 0.135f},
                          {0.274f, 0.153f},
                          {0.215f, 0.163f},
                          {0.135f, 0.154f},
                          {0.055f, 0.133f},
                          {-0.02f, 0.131f},
                          {-0.1f, 0.15f},
                          {-0.172f, 0.143f},
                          {-0.226f, 0.086f}},
                         10);
}

// Where a ray from the body's middle leaves it, for what sits on its edge.
struct EdgePoint
{
    Vec3 position;
    Vec3 outwards;
};

EdgePoint edgeNearest(const Vec2& place)
{
    auto outline = bodyOutline();
    auto best = 0;

    for (int i = 1; i < outline.size(); ++i)
        if (length(outline[i] - place) < length(outline[best] - place))
            best = i;

    auto before = outline[(best + outline.size() - 1) % outline.size()];
    auto after = outline[(best + 1) % outline.size()];
    auto along = normalize(after - before);

    // The outline runs counter-clockwise: outside is on its right.
    return {{outline[best].x, outline[best].y, 0.5f * bodyFront}, {along.y, -along.x, 0.f}};
}

Vector<Vec3> straightAlongX(float from, float to, int pieces)
{
    auto points = Vector<Vec3> {};

    for (int i = 0; i <= pieces; ++i)
        points.add({mix(from, to, static_cast<float>(i) / static_cast<float>(pieces)), 0.f, 0.f});

    return points;
}

// A section swept along the neck. It is drawn as wide as at the nut.
Primitive neckSweep(const Vector<Vec2>& section,
                    float from,
                    float to,
                    const std::function<Vec3(const Vec3&)>& shape)
{
    auto mesh = sweepSection(straightAlongX(from, to, 48),
                             section,
                             {.smooth = false, .startCap = Cap::Flat, .endCap = Cap::Flat, .up = {0.f, 0.f, 1.f}});
    return deformed(std::move(mesh), shape);
}

float widened(float y, float x)
{
    return y * halfWidthAt(x) / halfWidthAtNut;
}

Primitive neckBackMesh()
{
    // Half a flattened round, hanging from the board's underside.
    auto section = Vector<Vec2> {};
    constexpr auto steps = 28;

    for (int i = 0; i <= steps; ++i)
    {
        auto angle = pi * static_cast<float>(i) / steps;
        auto side = std::cos(angle);
        auto depth = std::pow(std::max(0.f, std::sin(angle)), 0.8f);
        section.add({side * halfWidthAtNut, -depth * 0.0145f});
    }

    auto top = boardFace - boardThickness;
    return neckSweep(section,
                     0.045f,
                     nutX + 0.006f,
                     [top](const Vec3& point)
                     {
                         auto deeper = backDepthAt(point.x) / 0.0145f;
                         return Vec3 {point.x, widened(point.y, point.x), top + point.z * deeper};
                     });
}

Primitive fretboardMesh()
{
    constexpr auto half = halfWidthAtNut;
    constexpr auto low = -boardThickness;
    auto section = Vector<Vec2> {{-half, low}, {half, low}, {half, -0.0006f}, {half - 0.0006f, 0.f}};

    for (int i = 1; i < 12; ++i)
        section.add({(half - 0.0006f) * (1.f - static_cast<float>(i) / 6.f), 0.f});

    section.add({-half + 0.0006f, 0.f});
    section.add({-half, -0.0006f});

    return neckSweep(section,
                     boardEndX,
                     nutX - 0.001f,
                     [](const Vec3& point)
                     {
                         auto y = widened(point.y, point.x);
                         auto share = (point.z - low) / boardThickness;
                         return Vec3 {point.x, y, boardFace + point.z + crown(y) * share};
                     });
}

Primitive fretsMesh()
{
    auto frets = Primitive {};

    for (int fret = 1; fret <= bassFrets; ++fret)
    {
        auto x = fretX(static_cast<float>(fret));
        auto half = halfWidthAt(x) - 0.0009f;
        auto path = Vector<Vec3> {};

        for (int i = 0; i <= 8; ++i)
        {
            auto y = half * (0.25f * static_cast<float>(i) - 1.f);
            path.add({x, y, boardFace + crown(y) - 0.0002f});
        }

        append(frets, sweep(path, fretHeight + 0.0002f, {.smooth = false, .around = 14}));
    }

    return frets;
}

void addNeck(StageBuilder& builder, const Finish& finish, NodeHandle root)
{
    builder.add("NeckBack", neckBackMesh(), finish.maple, {}, root);
    builder.add("Fretboard", fretboardMesh(), finish.board, {}, root);
    builder.add("Frets", fretsMesh(), finish.steel, {}, root);
    builder.add("Nut",
                roundedBox({0.0045f, 2.f * halfWidthAtNut, 0.0095f}, 0.0007f),
                finish.bone,
                at({nutX + 0.0016f, 0.f, boardFace - 0.0024f}),
                root);

    // On the edge that the player sees; two at the octaves.
    auto dot = builder.mesh("SideDot", frustum(0.0016f, 0.0016f, 0.0004f, {.segments = 20}), finish.bone);
    auto addDot = [&](float x)
    {
        auto spot = Vec3 {x, halfWidthAt(x) - 0.0001f, boardFace - 0.0032f};
        builder.add("SideDot", dot, at(spot), root);
    };

    for (auto fret: {3, 5, 7, 9, 12, 15, 17, 19, 21, 24})
    {
        auto x = 0.5f * (fretX(static_cast<float>(fret)) + fretX(static_cast<float>(fret - 1)));
        auto isOctave = fret % 12 == 0;
        addDot(isOctave ? x - 0.0032f : x);

        if (isOctave)
            addDot(x + 0.0032f);
    }
}

void addBody(StageBuilder& builder, const Finish& finish, NodeHandle root)
{
    auto body = extrude(bodyOutline(), bodyFront, {.edge = 0.0135f, .edgeSegments = 7});
    builder.add("Body", body, finish.walnut, at({0.f, 0.f, 0.5f * bodyFront}), root);

    // The lid over the electronics, on the back.
    auto lid = extrude(smoothOutline({{-0.2f, -0.1f}, {-0.15f, -0.145f}, {-0.07f, -0.13f}, {-0.05f, -0.08f}, {-0.12f, -0.06f}}),
                       0.002f,
                       {.edge = 0.0005f});
    builder.add("BackLid", lid, finish.plastic, {}, root);
}

// The bridge's plate between two strings' lines, with half of the round cut-outs
// under each string bitten out of it. x is measured from the saddles.
Vector<Vec2> plateStrip(float low, float high, bool bitesLow, bool bitesHigh)
{
    struct Bite
    {
        float x = 0.f;
        float radius = 0.f;
    };

    constexpr auto bites = std::array {Bite {0.0125f, 0.0071f}, Bite {0.0278f, 0.005f}};
    constexpr auto steps = 16;
    auto outline = Vector<Vec2> {{-0.028f, low}};

    auto addBite = [&](const Bite& bite, float y, float inwards)
    {
        for (int i = 0; i <= steps; ++i)
        {
            auto angle = pi * static_cast<float>(i) / steps;
            outline.add({bite.x - inwards * bite.radius * std::cos(angle),
                         y + inwards * bite.radius * std::sin(angle)});
        }
    };

    if (bitesLow)
        for (const auto& bite: bites)
            addBite(bite, low, 1.f);

    outline.add({0.037f, low});
    outline.add({0.037f, high});

    if (bitesHigh)
        for (int i = 1; i >= 0; --i)
            addBite(bites[static_cast<std::size_t>(i)], high, -1.f);

    outline.add({-0.028f, high});
    return outline;
}

Primitive bridgePlate()
{
    auto plate = Primitive {};
    constexpr auto edge = 0.052f;
    constexpr auto thickness = plateTop - bodyFront;

    for (int i = 0; i <= bassStrings; ++i)
    {
        auto high = i == 0 ? edge : stringY(i - 1, saddleX);
        auto low = i == bassStrings ? -edge : stringY(i, saddleX);
        auto strip = extrude(plateStrip(low, high, i < bassStrings, i > 0),
                             thickness,
                             {.edge = 0.0006f, .edgeSegments = 2, .backEdge = false});
        append(plate, strip);
    }

    return transformed(plate, at({saddleX, 0.f, bodyFront + 0.5f * thickness}));
}

// A round bar across the strings, around the origin.
Primitive barAcross(float radius, float width, float edge)
{
    auto bar = frustum(radius, radius, width, {.edge = edge, .segments = 32});
    return transformed(bar, at({0.f, -0.5f * width, 0.f}));
}

void addSaddle(StageBuilder& builder, const Finish& finish, int string, NodeHandle root)
{
    auto start = saddle(string);
    auto thickness = stringRadius(string);
    constexpr auto roller = 0.0036f;
    auto group = builder.group("Saddle", at({start.x, start.y, 0.f}), root);

    auto rollerZ = start.z - thickness - roller + 0.0002f;
    auto blockHeight = rollerZ + 0.001f - plateTop;
    builder.add("Block",
                roundedBox({0.0175f, 0.0152f, blockHeight}, 0.0009f),
                finish.blackMetal,
                at({-0.0075f, 0.f, plateTop + 0.5f * blockHeight}),
                group);
    builder.add("Roller", barAcross(roller, 0.0092f, 0.0006f), finish.brass, at({0.f, 0.f, rollerZ}), group);

    for (auto side: {-1.f, 1.f})
    {
        auto screw = Vec3 {-0.0085f, side * 0.0054f, plateTop + blockHeight - 0.0006f};
        auto upright = turnX(90.f);
        builder.add("HeightScrew", frustum(0.0015f, 0.0015f, 0.0016f, {.edge = 0.0003f, .segments = 20}), finish.steel, at(screw, upright), group);
        builder.add("ScrewSocket", disc(0.0008f, 6), finish.dark, at(screw + Vec3 {0.f, 0.f, 0.00165f}, upright), group);
    }

    // Behind the saddle the string goes down into the tail block, its winding
    // doubled there, and the ball end sits behind the block.
    auto over = Vec3 {-0.001f, 0.f, start.z};
    auto into = Vec3 {-0.032f, 0.f, 0.0505f};
    builder.add("StringEnd",
                sweep({{0.0006f, 0.f, start.z}, over, {-0.007f, 0.f, start.z - 0.0009f}, into}, thickness, {.around = 20}),
                stringMaterial(finish, string),
                {},
                group);
    auto slope = pointYAlong(into - Vec3 {-0.007f, 0.f, start.z - 0.0009f});
    builder.add("StringWrap",
                frustum(thickness + 0.0004f, thickness + 0.0006f, 0.0075f, {.edge = 0.0004f, .segments = 24}),
                finish.brass,
                at(into + Vec3 {0.0125f, 0.f, 0.5f * (start.z - 0.0009f - into.z)}, slope),
                group);
    builder.add("BallEnd", barAcross(0.0031f, 0.0054f, 0.0007f), finish.brass, at({-0.0385f, 0.f, 0.0502f}), group);
    builder.add("BallHole", barAcross(0.0012f, 0.0056f, 0.f), finish.dark, at({-0.0385f, 0.f, 0.0502f}), group);
}

void addBridge(StageBuilder& builder, const Finish& finish, NodeHandle root)
{
    builder.add("BridgePlate", bridgePlate(), finish.blackMetal, {}, root);
    builder.add("BridgeWell", makeBox({0.062f, 0.1f, 0.0008f}), finish.dark, at({saddleX + 0.004f, 0.f, bodyFront + 0.0003f}), root);
    builder.add("TailBlock",
                roundedBox({0.0095f, 0.104f, 0.0165f}, 0.0014f),
                finish.blackMetal,
                at({saddleX - 0.0315f, 0.f, bodyFront + 0.0082f}),
                root);

    auto rim = builder.mesh("CutOutRim", torus(0.0072f, 0.00035f, {.segments = 40, .around = 8}), finish.steel);

    for (int string = 0; string < bassStrings; ++string)
    {
        addSaddle(builder, finish, string, root);
        auto spot = Vec3 {saddleX + 0.0125f, stringY(string, saddleX), bodyFront + 0.0012f};
        builder.add("CutOutRim", rim, at(spot, turnX(90.f)), root);
    }

    auto screw = builder.mesh("BridgeScrew",
                              lathe({{0.f, 0.f}, {0.0032f, 0.f}, {0.003f, 0.0008f}, {0.f, 0.0016f, Corner::Smooth}}, {.segments = 28}),
                              finish.steel);

    for (auto y: {-0.0445f, 0.0445f})
        for (auto x: {-0.014f, 0.029f})
            builder.add("BridgeScrew", screw, at({saddleX + x, y, plateTop}, turnX(90.f)), root);
}

void addPickups(StageBuilder& builder, const Finish& finish, NodeHandle root)
{
    constexpr auto height = pickupFace - bodyFront + 0.002f;
    auto cover = builder.mesh("PickupCover",
                              extrude(rectangleOutline(pickupSize, 0.0055f, 8), height, {.edge = 0.0026f, .edgeSegments = 5}),
                              finish.plastic);
    auto gap = builder.mesh("PickupGap",
                            extrude(rectangleOutline({pickupSize.x + 0.0022f, pickupSize.y + 0.0022f}, 0.0066f), 0.0004f),
                            finish.dark);
    auto pole = builder.mesh("PolePiece",
                             frustum(0.0024f, 0.0024f, 0.0006f, {.edge = 0.0003f, .segments = 28}),
                             builder.material(metal("BassPole", {0.035f, 0.035f, 0.037f}, 0.4f)));
    auto screw = builder.mesh("PickupScrew",
                              lathe({{0.f, 0.f}, {0.0021f, 0.f}, {0.0018f, 0.0006f}, {0.f, 0.001f, Corner::Smooth}}, {.segments = 24}),
                              finish.steel);
    auto outOfBody = turnX(90.f);

    for (int i = 0; i < pickupCount; ++i)
    {
        auto x = pickupX[static_cast<std::size_t>(i)];
        builder.add("PickupGap", gap, at({x, 0.f, bodyFront + 0.0002f}), root);
        builder.add("PickupCover", cover, at({x, 0.f, pickupFace - 0.5f * height}), root);

        // Two to a string, a little apart.
        for (int string = 0; string < bassStrings; ++string)
            for (auto side: {-1.f, 1.f})
                builder.add("PolePiece", pole, at({x, stringY(string, x) + side * 0.0037f, pickupFace - 0.0002f}, outOfBody), root);

        for (auto end: {-1.f, 1.f})
            builder.add("PickupScrew", screw, at({x, end * (0.5f * pickupSize.y - 0.0055f),pickupFace - 0.0001f}, outOfBody), root);
    }

    // A black block between the board and the neck pickup, for the fingers.
    constexpr auto rampFace = boardFace - 0.002f;
    builder.add("Ramp",
                extrude(rectangleOutline({0.027f, 0.066f}, 0.003f), rampFace - bodyFront, {.edge = 0.0014f}),
                finish.plastic,
                at({boardEndX - 0.0148f, 0.f, 0.5f * (rampFace + bodyFront)}),
                root);
}

Primitive controlKnob()
{
    auto turned = lathe({{0.f, 0.f},
                         {0.0092f, 0.f},
                         {0.0092f, 0.0012f},
                         {0.0086f, 0.0018f},
                         {0.0084f, 0.0145f},
                         {0.0072f, 0.0158f},
                         {0.f, 0.0154f, Corner::Smooth}},
                        {.segments = 96, .edge = 0.0005f, .edgeSegments = 2});

    return deformed(std::move(turned),
                    [](const Vec3& point)
                    {
                        auto rise = std::clamp((point.y - 0.0018f) / 0.002f, 0.f, 1.f)
                                    * std::clamp((0.0145f - point.y) / 0.002f, 0.f, 1.f);
                        auto angle = std::atan2(point.x, point.z);
                        auto groove = 1.f - 0.03f * rise * (0.5f + 0.5f * std::cos(24.f * angle));
                        return Vec3 {point.x * groove, point.y, point.z * groove};
                    });
}

void addControls(StageBuilder& builder, const Finish& finish, BassParts& parts)
{
    constexpr auto spots = std::array {Vec2 {-0.198f, -0.092f},
                                       Vec2 {-0.172f, -0.12f},
                                       Vec2 {-0.136f, -0.136f},
                                       Vec2 {-0.098f, -0.133f},
                                       Vec2 {-0.061f, -0.12f}};
    auto knob = builder.mesh("Knob", controlKnob(), finish.plastic);
    auto line = builder.mesh("KnobLine", makeBox({0.0008f, 0.0004f, 0.005f}), finish.bone);

    for (std::size_t i = 0; i < spots.size(); ++i)
    {
        auto spin = turnY(-60.f + 47.f * static_cast<float>(i));
        auto placement = at({spots[i].x, spots[i].y, bodyFront}, turnX(90.f) * spin);
        parts.knobs[i] = builder.group("Knob", placement, parts.root);
        builder.add("KnobBody", knob, {}, parts.knobs[i]);
        builder.add("KnobLine", line, at({0.f, 0.0156f, -0.0045f}), parts.knobs[i]);
    }

    auto socket = edgeNearest({-0.225f, -0.1f});
    auto jack = builder.group("Jack", at(socket.position, pointYAlong(socket.outwards)), parts.root);
    builder.add("JackPlate", frustum(0.0125f, 0.0118f, 0.0018f, {.edge = 0.0005f}), finish.blackMetal, {}, jack);
    builder.add("JackNut",
                withFlatNormals(frustum(0.0076f, 0.0076f, 0.004f, {.edge = 0.0004f, .segments = 6})),
                finish.steel,
                {},
                jack);
    builder.add("JackHole", disc(0.004f, 24), finish.dark, at({0.f, 0.0041f, 0.f}), jack);
    parts.jack = socket.position + socket.outwards * 0.0041f;
    parts.jackOutwards = socket.outwards;
}

void addStrapButtons(StageBuilder& builder, const Finish& finish, BassParts& parts)
{
    auto button = builder.mesh("StrapButton",
                               lathe({{0.f, -0.002f},
                                      {0.0072f, -0.002f},
                                      {0.0072f, 0.0012f},
                                      {0.0042f, 0.0032f, Corner::Smooth},
                                      {0.0042f, 0.0082f, Corner::Smooth},
                                      {0.0078f, 0.0108f},
                                      {0.0078f, 0.0122f},
                                      {0.f, 0.0136f, Corner::Smooth}},
                                     {.segments = 36, .edge = 0.0004f}),
                               finish.blackMetal);
    auto horn = edgeNearest({0.288f, 0.135f});
    auto tail = edgeNearest({-0.242f, 0.f});
    builder.add("HornButton", button, at(horn.position, pointYAlong(horn.outwards)), parts.root);
    builder.add("TailButton", button, at(tail.position, pointYAlong(tail.outwards)), parts.root);

    // The neck between flange and cap, where the strap's hole sits.
    parts.hornButton = horn.position + horn.outwards * 0.0065f;
    parts.hornButtonOutwards = horn.outwards;
    parts.tailButton = tail.position + tail.outwards * 0.0065f;
    parts.tailButtonOutwards = tail.outwards;
}

// Two parts of each string, straight along X from their pivots.
void addStrings(StageBuilder& builder, const Finish& finish, BassParts& parts)
{
    for (int string = 0; string < bassStrings; ++string)
    {
        auto start = saddle(string);
        auto end = nut(string);
        auto meeting = stringAt(string, meetingX);
        auto along = normalize(end - start);
        auto rotation = Quat::fromAxisAngle(normalize(cross(Vec3 {1.f, 0.f, 0.f}, along)), std::acos(along.x));
        auto thickness = stringRadius(string);
        auto material = stringMaterial(finish, string);
        auto index = static_cast<std::size_t>(string);
        auto settings = SweepSettings {.smooth = false, .around = 24, .up = {0.f, 1.f, 0.f}};

        parts.stringsAtSaddle[index] =
            builder.add("StringAtSaddle",
                        sweep({{}, {length(meeting - start), 0.f, 0.f}}, thickness, settings),
                        material,
                        at(start, rotation),
                        parts.root);
        parts.stringsAtNut[index] =
            builder.add("StringAtNut",
                        sweep({{-length(end - meeting), 0.f, 0.f}, {}}, thickness, settings),
                        material,
                        at(end, rotation),
                        parts.root);
    }
}

struct Post
{
    float x = 0.f;
    float y = 0.f;
};

// On the headstock's own plane: x from the nut, its front at z = 0.
constexpr auto posts = std::array<Post, bassStrings> {
    {{0.04f, 0.0245f}, {0.077f, 0.0235f}, {0.114f, 0.0205f}, {0.093f, -0.0205f}, {0.053f, -0.0245f}}};

Vector<Vec2> headOutline()
{
    auto low = smoothCurve(Vector<Vec2> {{-0.004f, -0.0232f},
                                         {0.012f, -0.0255f},
                                         {0.03f, -0.0345f},
                                         {0.053f, -0.0378f},
                                         {0.093f, -0.0345f},
                                         {0.125f, -0.0275f},
                                         {0.146f, -0.0125f}});
    auto tip = smoothCurve(Vector<Vec2> {{0.146f, -0.0125f}, {0.157f, 0.0035f}, {0.181f, 0.0145f}});
    auto high = smoothCurve(Vector<Vec2> {{0.181f, 0.0145f},
                                          {0.181f, 0.0205f},
                                          {0.168f, 0.0275f},
                                          {0.13f, 0.0335f},
                                          {0.085f, 0.0365f},
                                          {0.04f, 0.0375f},
                                          {0.016f, 0.029f},
                                          {-0.004f, 0.0232f}});
    auto outline = low;

    for (int i = 1; i < tip.size(); ++i)
        outline.add(tip[i]);

    for (int i = 1; i < high.size(); ++i)
        outline.add(high[i]);

    return outline;
}

constexpr auto headThickness = 0.0145f;

void addTuner(StageBuilder& builder, const Finish& finish, int string, BassParts& parts, NodeHandle head)
{
    auto index = static_cast<std::size_t>(string);
    auto [x, y] = posts[index];
    auto side = y > 0.f ? 1.f : -1.f;
    auto outOfHead = turnX(90.f);

    builder.add("TunerCollar", frustum(0.0085f, 0.0078f, 0.0022f, {.edge = 0.0005f}), finish.blackMetal, at({x, y, 0.f}, outOfHead), head);
    builder.add("TunerPost",
                lathe({{0.f, 0.f},
                       {0.0052f, 0.f},
                       {0.0052f, 0.0055f},
                       {0.0044f, 0.0075f, Corner::Smooth},
                       {0.0044f, 0.0105f, Corner::Smooth},
                       {0.0052f, 0.0125f},
                       {0.0052f, 0.017f},
                       {0.f, 0.017f}},
                      {.segments = 32, .edge = 0.0005f}),
                finish.blackMetal,
                at({x, y, 0.f}, outOfHead),
                head);

    // Three turns of the string around the post.
    auto thickness = 0.72f * stringRadius(string);

    for (int turn = 0; turn < 3; ++turn)
        builder.add("StringTurn",
                    torus(0.0046f + thickness, thickness, {.segments = 28, .around = 12}),
                    finish.steel,
                    at({x, y, 0.0062f + 2.f * thickness * static_cast<float>(turn)}, outOfHead),
                    head);

    builder.add("TunerPlate", roundedBox({0.027f, 0.021f, 0.0022f}, 0.0009f), finish.blackMetal, at({x, y, -headThickness - 0.001f}), head);
    builder.add("TunerGear",
                frustum(0.0068f, 0.0068f, 0.0035f, {.edge = 0.0006f, .segments = 32}),
                finish.red,
                at({x, y, -headThickness - 0.002f}, turnX(-90.f)),
                head);

    auto pivot = Vec3 {x + 0.0085f, y + side * 0.004f, -headThickness - 0.0055f};
    auto key = builder.group("Tuner", at(pivot, turnZ(side > 0.f ? 0.f : 180.f)), head);
    parts.tuners[index] = key;
    builder.add("Shaft", frustum(0.0029f, 0.0029f, 0.026f, {.edge = 0.0004f, .segments = 24}), finish.red, {}, key);
    builder.add("ShaftCollar", frustum(0.0045f, 0.0036f, 0.0052f, {.edge = 0.0005f, .segments = 28}), finish.red, at({0.f, 0.0205f, 0.f}), key);

    // Two ears and the notch between them.
    auto ears = extrude(smoothOutline({{0.f, 0.f},
                                       {0.0058f, 0.0028f},
                                       {0.0138f, 0.0068f},
                                       {0.0152f, 0.0148f},
                                       {0.0095f, 0.0184f},
                                       {0.f, 0.0155f},
                                       {-0.0095f, 0.0184f},
                                       {-0.0152f, 0.0148f},
                                       {-0.0138f, 0.0068f},
                                       {-0.0058f, 0.0028f}},
                                      6),
                        0.0052f,
                        {.edge = 0.0019f, .edgeSegments = 3});
    builder.add("Ears", ears, finish.blackMetal, at({0.f, 0.0245f, 0.f}, turnY(24.f * side)), key);
}

void addHeadstock(StageBuilder& builder, const Finish& finish, BassParts& parts)
{
    auto position = Vec3 {nutX + 0.0035f, 0.f, boardFace - boardThickness + 0.0008f};
    auto lean = turnY(headLean);
    auto head = builder.group("Headstock", at(position, lean), parts.root);

    // The maple's grain runs along v.
    auto plank = mapPlanar(extrude(headOutline(), headThickness, {.edge = 0.0022f}), {0.f, 0.f, 1.f});

    for (auto& vertex: plank.vertices)
        vertex.uv0 = {-vertex.uv0.y, vertex.uv0.x};

    builder.add("HeadstockWood", withTangents(std::move(plank)), finish.maple, at({0.f, 0.f, -0.5f * headThickness}), head);
    builder.add("TrussRodCover",
                extrude(smoothOutline({{0.004f, -0.009f}, {0.004f, 0.009f}, {0.022f, 0.0062f}, {0.036f, 0.f}, {0.022f, -0.0062f}}), 0.0018f, {.edge = 0.0004f}),
                finish.plastic,
                at({0.f, 0.f, 0.0008f}),
                head);

    auto intoHead = [&](const Vec3& point) { return lean.inverse() * (point - position); };

    for (int string = 0; string < bassStrings; ++string)
    {
        addTuner(builder, finish, string, parts, head);

        // From the nut to the post's near side.
        auto [x, y] = posts[static_cast<std::size_t>(string)];
        auto thickness = stringRadius(string);
        auto inner = y > 0.f ? -1.f : 1.f;
        auto touch = Vec3 {x, y + inner * (0.0046f + thickness), 0.0075f};
        auto from = intoHead(nut(string));
        builder.add("StringAtHead",
                    sweep({from, from + (touch - from) * 0.05f, touch}, thickness, {.smooth = false, .around = 20}),
                    stringMaterial(finish, string),
                    {},
                    head);
    }
}

// --- The strap -----------------------------------------------------------------

// The strap's middle line with the way out of its outer side at each point.
struct StrapLine
{
    Vector<Vec3> points;
    Vector<Vec3> normals;
    Vector<float> distances;

    float length() const { return distances[distances.size() - 1]; }

    // Bends what lies straight along X, its width along Y and its outside
    // towards +Z.
    Vec3 bend(const Vec3& flat) const
    {
        auto along = std::clamp(flat.x, 0.f, length());
        auto found = std::lower_bound(distances.begin(), distances.end(), along);
        auto next = std::clamp(static_cast<int>(found - distances.begin()), 1, distances.size() - 1);
        auto span = std::max(1e-6f, distances[next] - distances[next - 1]);
        auto part = (along - distances[next - 1]) / span;
        auto tangent = tangentAt(next - 1) * (1.f - part) + tangentAt(next) * part;
        tangent = normalize(tangent);
        auto normal = normals[next - 1] * (1.f - part) + normals[next] * part;
        normal = normalize(normal - tangent * dot(normal, tangent));
        auto across = cross(normal, tangent);
        auto middle = points[next - 1] + (points[next] - points[next - 1]) * part;
        return middle + tangent * (flat.x - along) + across * flat.y + normal * flat.z;
    }

    Vec3 tangentAt(int index) const
    {
        auto before = std::max(0, index - 1);
        auto after = std::min(points.size() - 1, index + 1);
        return normalize(points[after] - points[before]);
    }
};

// Where the way out comes close to the strap's own direction, the strap would flip
// over from one point to the next and turn inside out. Spreads such a twist over
// the points around it, and leaves the rest alone.
void calmTwist(StrapLine& line)
{
    // In radians a metre: about one over half the strap's width.
    constexpr auto fastest = 40.f;
    auto last = line.points.size() - 1;

    auto square = [&](int index, const Vec3& normal)
    {
        auto tangent = line.tangentAt(index);
        return normalize(normal - tangent * dot(normal, tangent));
    };

    for (int i = 0; i <= last; ++i)
        line.normals[i] = square(i, line.normals[i]);

    for (int attempt = 0; attempt < 1000; ++attempt)
    {
        auto isDone = true;

        for (int i = 0; i < last; ++i)
        {
            auto& here = line.normals[i];
            auto& next = line.normals[i + 1];
            auto allowed = fastest * (line.distances[i + 1] - line.distances[i]);

            if (length(next - here) <= allowed)
                continue;

            isDone = false;
            auto middle = here + next;
            here = square(i, here + middle * 0.25f);
            next = square(i + 1, next + middle * 0.25f);
        }

        if (isDone)
            break;
    }
}

StrapLine strapLine(const BassParts& bass, const BassStrapOptions& options)
{
    struct Station
    {
        Vec3 point;
        Vec3 normal;
    };

    auto horn = bass.hornButton;
    auto tail = bass.tailButton;
    auto shoulder = options.shoulder;
    auto toShoulder = shoulder - horn;
    auto stations = Vector<Station> {
        {horn, bass.hornButtonOutwards},
        {horn + toShoulder * 0.12f + Vec3 {0.012f, 0.f, 0.006f}, {0.8f, 0.f, 0.6f}},
        {horn + toShoulder * 0.45f + Vec3 {0.f, 0.f, 0.035f}, {0.2f, 0.1f, 1.f}},
        {horn + toShoulder * 0.8f + Vec3 {0.f, 0.f, 0.05f}, {0.f, 0.45f, 0.9f}},
        {shoulder, {0.f, 1.f, 0.1f}},
        {shoulder + Vec3 {-0.03f, -0.045f, -0.085f}, {0.f, 0.6f, -0.8f}},
        {options.middleOfBack, {0.f, 0.f, -1.f}},
        {tail + (options.middleOfBack - tail) * 0.35f + Vec3 {-0.07f, 0.f, -0.02f}, {-0.75f, 0.1f, -0.65f}},
        {tail + Vec3 {-0.004f, 0.02f, -0.045f}, {-1.f, 0.f, -0.1f}},
        {tail, bass.tailButtonOutwards}};

    if (options.chest)
    {
        const auto& turn = options.chest->turn;
        const auto& front = options.chest->front;
        const auto& back = options.middleOfBack;
        stations = Vector<Station> {
            {horn, bass.hornButtonOutwards},
            {horn + (front[0].position - horn) * 0.4f, front[0].outwards}};

        for (const auto& point: front)
            stations.add({point.position, point.outwards});

        stations.add({shoulder, turn * Vec3 {0.f, 1.f, 0.1f}});

        // Straight on down the shoulder blade, and only then towards the middle.
        stations.add({shoulder + turn * Vec3 {0.f, -0.035f, -0.075f}, turn * Vec3 {0.f, 0.6f, -0.8f}});
        stations.add({back, turn * Vec3 {0.f, 0.f, -1.f}});
        stations.add({tail + (back - tail) * 0.35f + turn * Vec3 {-0.07f, 0.f, -0.02f},
                      turn * Vec3 {-0.75f, 0.1f, -0.65f}});
        stations.add({tail + Vec3 {-0.004f, 0.02f, -0.045f}, {-1.f, 0.f, -0.1f}});
        stations.add({tail, bass.tailButtonOutwards});
    }

    constexpr auto samples = 14;
    auto controls = Vector<Vec3> {};

    for (const auto& station: stations)
        controls.add(station.point);

    auto line = StrapLine {};
    line.points = smoothCurve(controls, samples);
    auto distance = 0.f;

    for (int i = 0; i < line.points.size(); ++i)
    {
        if (i > 0)
            distance += length(line.points[i] - line.points[i - 1]);

        auto place = static_cast<float>(i) / static_cast<float>(line.points.size() - 1)
                     * static_cast<float>(stations.size() - 1);
        auto index = std::min(static_cast<int>(place), stations.size() - 2);
        auto part = place - static_cast<float>(index);
        line.normals.add(normalize(stations[index].normal * (1.f - part) + stations[index + 1].normal * part));
        line.distances.add(distance);
    }

    calmTwist(line);
    return line;
}

// How wide the strap is at a distance from its nearer end, of 1: a round tongue
// at each button, then the full width.
float strapShare(float fromEnd)
{
    auto amount = std::clamp((fromEnd - 0.004f) / 0.075f, 0.f, 1.f);
    return 0.42f + 0.58f * amount * amount * (3.f - 2.f * amount);
}

// How far each edge of a strap reaches from its middle, at even steps from `from`
// to `to` along it.
struct StrapEdges
{
    float from = 0.f;
    float to = 0.f;
    Vector<float> right;
    Vector<float> left;

    float reachAt(float x, bool isLeft) const
    {
        const auto& reaches = isLeft ? left : right;
        auto last = reaches.size() - 1;
        auto place = std::clamp((x - from) / (to - from), 0.f, 1.f) * static_cast<float>(last);
        auto index = std::min(static_cast<int>(place), last - 1);
        auto part = place - static_cast<float>(index);
        return reaches[index] * (1.f - part) + reaches[index + 1] * part;
    }
};

// The full width, but drawn in on the inside of a bend that is tighter than half of
// it, where the edge would run backwards and turn the strap inside out.
StrapEdges strapEdges(const StrapLine& line, float width, float from, float to, int steps)
{
    auto total = line.length();
    auto step = (to - from) / static_cast<float>(steps);
    auto edges = StrapEdges {.from = from, .to = to};

    for (auto isLeft: {false, true})
    {
        auto& reaches = isLeft ? edges.left : edges.right;
        auto side = isLeft ? 1.f : -1.f;
        auto xAt = [&](int i) { return from + step * static_cast<float>(i); };

        for (int i = 0; i <= steps; ++i)
            reaches.add(0.5f * width * strapShare(std::min(xAt(i), total - xAt(i)) - from));

        for (int attempt = 0; attempt < 100; ++attempt)
        {
            auto isDone = true;

            for (int i = 0; i < steps; ++i)
            {
                auto middle = line.bend({xAt(i + 1), 0.f, 0.f}) - line.bend({xAt(i), 0.f, 0.f});
                auto edge = line.bend({xAt(i + 1), side * reaches[i + 1], 0.f})
                            - line.bend({xAt(i), side * reaches[i], 0.f});

                if (dot(edge, middle) >= 0.5f * dot(middle, middle))
                    continue;

                isDone = false;
                reaches[i] *= 0.97f;
                reaches[i + 1] *= 0.97f;
            }

            if (isDone)
                break;
        }
    }

    return edges;
}

Primitive strapBand(const StrapLine& line, float width, float thickness, float lift)
{
    constexpr auto beyond = 0.011f;
    constexpr auto steps = 150;
    auto total = line.length();
    auto edges = strapEdges(line, width, -beyond, total + beyond, steps);
    auto path = straightAlongX(-beyond, total + beyond, steps);
    auto band = sweepSection(path,
                             rectangleOutline({width, thickness}, 0.4f * thickness, 3),
                             {.smooth = false, .startCap = Cap::Flat, .endCap = Cap::Flat, .up = {0.f, 0.f, 1.f}});
    return deformed(std::move(band),
                    [&](const Vec3& flat)
                    {
                        auto share = edges.reachAt(flat.x, flat.y > 0.f) / (0.5f * width);
                        return line.bend({flat.x, flat.y * share, flat.z + lift});
                    });
}

void addStitches(StageBuilder& builder, const StrapLine& line, float width, NodeHandle root)
{
    constexpr auto spacing = 0.0155f;
    auto stitches = Primitive {};
    auto stitch = chamferedBox({0.0095f, 0.0019f, 0.0012f}, 0.0004f);
    auto total = line.length();

    for (auto x = 0.02f; x < total - 0.02f; x += spacing)
        for (auto side: {-1.f, 1.f})
        {
            auto y = side * (0.5f * width * strapShare(std::min(x, total - x)) - 0.0075f);
            append(stitches, transformed(stitch, at({x, y, 0.0036f})));
        }

    auto bent = deformed(std::move(stitches), [&line](const Vec3& flat) { return line.bend(flat); });
    builder.add("StrapStitches", bent, builder.material("StrapThread", {0.55f, 0.02f, 0.03f}, 0.7f), {}, root);
}

void addPunchedHoles(StageBuilder& builder, const StrapLine& line, NodeHandle root)
{
    auto holes = Primitive {};
    auto hole = transformed(disc(0.0026f, 14), at({}, turnX(90.f)));
    auto total = line.length();
    auto isShifted = false;

    for (auto x = 0.09f; x < total - 0.09f; x += 0.011f)
    {
        for (int row = -2; row <= 2; ++row)
        {
            auto y = 0.011f * static_cast<float>(row) + (isShifted ? 0.0055f : 0.f);
            append(holes, transformed(hole, at({x, y - 0.00275f, 0.0031f})));
        }

        isShifted = !isShifted;
    }

    auto bent = deformed(std::move(holes), [&line](const Vec3& flat) { return line.bend(flat); });
    builder.add("StrapHoles", bent, builder.material("StrapHole", {0.02f, 0.02f, 0.022f}, 0.9f), {}, root);
}

MaterialHandle strapMaterial(StageBuilder& builder, const BassStrapOptions& options)
{
    if (options.style == BassStrapStyle::RedStitched)
        return builder.material(Materials::leather(builder, {.gloss = 0.4f}));

    auto usual = options.style == BassStrapStyle::LightPunched ? Vec3 {0.45f, 0.45f, 0.44f}
                                                               : Vec3 {0.05f, 0.045f, 0.04f};
    auto colour = options.colour.value_or(usual);
    return builder.material(Materials::wovenFabric(builder, {.colour = colour, .threadPitch = 0.0005f}));
}
} // namespace

namespace BassGeometry
{
float fretDistance(float fret)
{
    return bassScale * (1.f - std::pow(2.f, -fret / 12.f));
}

float fretX(float fret)
{
    return nutX - fretDistance(fret);
}

float stringRadius(int string)
{
    constexpr auto radii =
        std::array<float, bassStrings> {0.00165f, 0.00133f, 0.00108f, 0.00083f, 0.00057f};
    return radii[static_cast<std::size_t>(string)];
}

Vec3 saddle(int string)
{
    auto y = stringY(string, saddleX);
    return {saddleX, y, boardFace + crown(y) + actionAtSaddle + stringRadius(string)};
}

Vec3 nut(int string)
{
    auto y = stringY(string, nutX);
    return {nutX, y, boardFace + crown(y) + actionAtNut + stringRadius(string)};
}

Vec3 stringAt(int string, float x)
{
    return nut(string) + (saddle(string) - nut(string)) * alongNeck(x);
}

FretPosition fretPosition(int string, float fret)
{
    auto position = stringAt(string, fretX(fret));
    auto y = position.y;
    auto normal = normalize(Vec3 {0.f, y, std::sqrt(boardRound * boardRound - y * y)});
    return {position, {position.x, y, boardFace + crown(y)}, normal};
}

NeckBack neckBack(float fret)
{
    auto x = fretX(fret);
    auto thickness = boardThickness + backDepthAt(x);
    return {{x, 0.f, boardFace - thickness}, {0.f, 0.f, -1.f}, halfWidthAt(x), thickness};
}

Vec3 pickupTop(int pickup)
{
    return {pickupX[static_cast<std::size_t>(pickup)], 0.f, pickupFace};
}

Vec3 pluckPoint(int string, int pickup)
{
    auto point = stringAt(string, pickupX[static_cast<std::size_t>(pickup)]);
    point.z += stringRadius(string);
    return point;
}

Vec3 thumbRest(int pickup)
{
    return pickupTop(pickup) + Vec3 {0.f, 0.5f * pickupSize.y - 0.005f, 0.f};
}
} // namespace BassGeometry

BassParts addBass(StageBuilder& builder, const BassOptions& options)
{
    auto finish = makeFinish(builder);
    auto parts = BassParts {};
    parts.root = builder.group(options.name, options.placement, options.parent);
    addBody(builder, finish, parts.root);
    addNeck(builder, finish, parts.root);
    addBridge(builder, finish, parts.root);
    addPickups(builder, finish, parts.root);
    addStrings(builder, finish, parts);
    addControls(builder, finish, parts);
    addStrapButtons(builder, finish, parts);
    addHeadstock(builder, finish, parts);
    return parts;
}

void pluckString(StagePose& pose, const BassParts& bass, int string, const Vec3& offset)
{
    auto index = static_cast<std::size_t>(string);

    // Turns an arm that points along `arm` so that its end moves by the offset.
    auto turnArm = [&](NodeHandle node, const Vec3& arm)
    {
        auto reach = length(arm);
        auto along = arm / reach;
        auto local = pose.rest(node).rotation.inverse() * offset;
        auto axis = cross(along, local);

        if (length(axis) < 1e-7f)
            return;

        pose.turn(node, Quat::fromAxisAngle(normalize(axis), length(axis) / reach));
    };

    auto meeting = stringAt(string, meetingX);
    turnArm(bass.stringsAtSaddle[index], {length(meeting - saddle(string)), 0.f, 0.f});
    turnArm(bass.stringsAtNut[index], {-length(nut(string) - meeting), 0.f, 0.f});
}

NodeHandle addBassStrap(StageBuilder& builder, const BassParts& bass, const BassStrapOptions& options)
{
    auto line = strapLine(bass, options);
    auto root = builder.group("BassStrap", {}, bass.root);
    auto isStitched = options.style == BassStrapStyle::RedStitched;

    // The backing's wider edges show beside the leather.
    if (isStitched)
        builder.add("StrapBacking",
                    strapBand(line, options.width + 0.007f, 0.0016f, -0.0006f),
                    builder.material(Materials::felt(builder, {0.72f, 0.7f, 0.66f})),
                    {},
                    root);

    builder.add("StrapBand", strapBand(line, options.width, 0.0028f, 0.0016f), strapMaterial(builder, options), {}, root);

    if (isStitched)
        addStitches(builder, line, options.width, root);

    if (options.style == BassStrapStyle::LightPunched)
        addPunchedHoles(builder, line, root);

    return root;
}
} // namespace Avenger::Props
