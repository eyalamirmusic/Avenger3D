#include "Film/Props/Amp.h"

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Props/Cables.h"

#include <cmath>
#include <numbers>
#include <string>

namespace Avenger::Props
{
namespace
{
using namespace Shapes;

constexpr auto pi = std::numbers::pi_v<float>;
constexpr auto width = 0.66f;
constexpr auto board = 0.018f;
constexpr auto inner = width - 2.f * board;

// The side's corners, as (z, y).
constexpr auto bottom = 0.014f;
constexpr auto back = -0.135f;
constexpr auto frontFoot = Vec2 {0.135f, bottom};
constexpr auto brow = Vec2 {0.127f, 0.4f};
constexpr auto topFront = Vec2 {0.088f, 0.5f};

// The control panel, in millimetres, which are also its picture's units.
constexpr auto panelWidth = 624.f;
constexpr auto panelHeight = 66.f;
constexpr auto controlLine = 30.f;
constexpr auto knobPlaces = std::array<float, ampKnobCount> {
    84.f, 118.f, 152.f, 186.f, 268.f, 302.f, 336.f, 370.f, 404.f, 438.f};
constexpr auto jackPlaces = std::array {22.f, 48.f, 214.f, 238.f};
constexpr auto lampPlace = 596.f;

struct Finish
{
    MaterialHandle covering;
    MaterialHandle chrome;
    MaterialHandle steel;
    MaterialHandle black;
    MaterialHandle dark;
    MaterialHandle rubber;
};

Finish makeFinish(StageBuilder& builder)
{
    auto covering = Materials::leather(
        builder, {.colour = {0.022f, 0.022f, 0.024f}, .gloss = 0.35f, .wear = 0.25f});
    return {.covering = builder.material(Materials::scaled(covering, 0.8f)),
            .chrome = builder.material(Materials::chrome(builder)),
            .steel = builder.material(Materials::nickel(builder, 0.32f)),
            .black = builder.material(Materials::mattePlastic(builder)),
            .dark = builder.material("AmpInside", {0.006f, 0.006f, 0.006f}, 0.9f),
            .rubber = builder.material(Materials::rubber(builder))};
}

// Silver threads over black ones, a dark line woven in every 8 mm; repeats after
// 0.128 m.
MaterialHandle grilleCloth(StageBuilder& builder)
{
    constexpr auto side = 128.f;
    auto canvas = Canvas {1024, 1024, 8.f};
    canvas.clear(hex(0x4c4b48));

    for (int row = 0; row < 64; ++row)
        for (int column = 0; column < 64; ++column)
        {
            auto x = 2.f * static_cast<float>(column);
            auto y = 2.f * static_cast<float>(row);
            auto isOver = (row + column) % 2 == 0;
            auto shine = 0.5f + 0.5f * std::sin(static_cast<float>(row * 37 + column * 91));
            auto thread = mix(hex(0xb4b1a8), hex(0xdedbd2), shine);
            auto shape = isOver ? Box2 {x + 0.15f, y - 0.1f, 1.7f, 2.2f}
                                : Box2 {x - 0.1f, y + 0.35f, 2.2f, 1.3f};
            canvas.fillRoundedRect(shape, 0.5f, isOver ? thread : mix(thread, hex(0x6a6862), 0.45f));
        }

    for (auto y = 3.f; y < side; y += 8.f)
    {
        canvas.fillRect({0.f, y, side, 1.1f}, hex(0x2c2b29, 0.8f));

        for (auto x = 0.f; x < side; x += 4.f)
            canvas.fillRect({x + 1.f, y, 0.7f, 1.1f}, hex(0x9a978e, 0.7f));
    }

    auto cloth = dielectric("AmpGrille", {1.f, 1.f, 1.f}, 0.55f);
    cloth.baseColourFactor = {0.66f, 0.69f, 0.72f, 1.f};
    cloth.baseColourTexture = builder.texture(toImage(canvas, "amp-grille"), true);
    return builder.material(cloth);
}

TextOptions centred()
{
    return {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true};
}

Canvas panelPicture()
{
    constexpr auto perUnit = 4.f;
    auto canvas = Canvas {static_cast<int>(panelWidth * perUnit),
                          static_cast<int>(panelHeight * perUnit),
                          perUnit};
    auto ink = hex(0xe6e4dc);
    canvas.clear(hex(0x0d0d0e));
    canvas.strokeRoundedRect({5.f, 5.f, panelWidth - 10.f, panelHeight - 10.f}, 3.f, 0.7f, ink);
    canvas.drawLine({256.f - 4.f, 5.f}, {252.f, panelHeight - 5.f}, 0.5f, ink);
    canvas.drawLine({460.f, 5.f}, {460.f, panelHeight - 5.f}, 0.5f, ink);

    constexpr auto names = std::array {"VOLUME", "TREBLE", "MIDDLE", "BASS", "VOLUME",
                                       "TREBLE", "MIDDLE", "BASS", "ROOM", "SPEED"};

    for (std::size_t i = 0; i < knobPlaces.size(); ++i)
    {
        auto x = knobPlaces[i];
        canvas.drawText(names[i], {x, 53.5f}, 4.8f, ink, centred());

        for (int number = 1; number <= 10; ++number)
        {
            auto angle = (-150.f + 300.f * static_cast<float>(number - 1) / 9.f) * pi / 180.f;
            canvas.drawText(std::to_string(number),
                            {x + 14.6f * std::sin(angle), controlLine - 14.6f * std::cos(angle)},
                            3.7f,
                            ink,
                            centred());
        }
    }

    for (std::size_t i = 0; i < jackPlaces.size(); ++i)
        canvas.drawText(i % 2 == 0 ? "1" : "2", {jackPlaces[i], 15.f}, 5.f, ink, centred());

    canvas.drawText("CLEAN", {35.f, 53.5f}, 4.8f, ink, centred());
    canvas.drawText("ROUND", {226.f, 53.5f}, 4.8f, ink, centred());

    auto script = TextOptions {.align = TextAlign::Centre,
                               .anchor = TextAnchor::Middle,
                               .italic = true,
                               .letterSpacing = -0.02f,
                               .outline = 0.5f,
                               .outlineColour = ink};
    canvas.drawText("Double", {512.f, 23.f}, 19.f, ink, script);
    canvas.drawText("Echo", {530.f, 41.f}, 19.f, ink, script);
    canvas.drawLine({486.f, 49.5f}, {550.f, 49.5f}, 0.8f, ink);
    canvas.addGrain({.speckle = 0.05f, .blotches = 0.08f, .size = 0.4f, .seed = 3});
    return canvas;
}

// About +Y, 17 mm high: a black skirt under a pale metal cap.
Primitive knobSkirt()
{
    return lathe({{0.f, 0.f},
                  {0.0115f, 0.f},
                  {0.0108f, 0.0035f},
                  {0.0082f, 0.0055f},
                  {0.0078f, 0.0155f},
                  {0.f, 0.0155f}},
                 {.segments = 48, .edge = 0.0006f, .edgeSegments = 2});
}

Primitive knobCap()
{
    return lathe({{0.f, 0.015f},
                  {0.0071f, 0.015f},
                  {0.0071f, 0.0167f},
                  {0.0063f, 0.0171f},
                  {0.f, 0.0168f}},
                 {.segments = 48, .edge = 0.0003f, .edgeSegments = 2});
}

NodeHandle addPilotLamp(StageBuilder& builder, const Finish& finish, const TRS& placement, NodeHandle parent)
{
    auto socket = builder.group("PilotSocket", placement, parent);
    builder.add("Bezel",
                lathe({{0.0072f, 0.0002f},
                       {0.0115f, 0.0002f},
                       {0.0115f, 0.003f},
                       {0.0092f, 0.0062f},
                       {0.0076f, 0.0062f},
                       {0.0072f, 0.004f}},
                      {.segments = 40, .closed = true, .edge = 0.0004f}),
                finish.chrome,
                {},
                socket);

    auto jewel = dielectric("PilotJewel", {0.45f, 0.012f, 0.006f}, 0.08f);
    jewel.emissiveFactor = {1.f, 0.012f, 0.004f};
    jewel.emissiveStrength = 0.9f;
    auto cut = lathe({{0.f, 0.001f}, {0.0074f, 0.001f}, {0.0074f, 0.0055f}, {0.0048f, 0.0095f}, {0.f, 0.011f}},
                     {.segments = 9});
    return builder.add("PilotLamp", withFlatNormals(cut), builder.material(jewel), {}, socket);
}

// The panel's group: X runs along it, +Y out of it and Z down it.
Vec3 onPanel(float x, float height = 0.f)
{
    return {(x - 0.5f * panelWidth) * 0.001f, height, (controlLine - 0.5f * panelHeight) * 0.001f};
}

void addControls(StageBuilder& builder, const Finish& finish, AmpParts& parts)
{
    // The panel lies 7 mm behind the sides' leaning edges.
    auto run = topFront - brow;
    auto middle = brow + run * 0.44f;
    auto degrees = 90.f - std::atan2(-run.x, run.y) * 180.f / pi;
    auto lean = turnX(degrees);
    auto position = Vec3 {0.f, middle.y, middle.x} + lean * Vec3 {0.f, -0.007f, 0.f};
    auto panel = builder.group("ControlPanel", at(position, lean), parts.root);

    builder.add("Plate",
                roundedBox({inner, 0.004f, 0.082f}, 0.0005f, 1),
                finish.black,
                at({0.f, -0.0022f, 0.f}),
                panel);
    builder.add("Print",
                makePanel(panelWidth * 0.001f, panelHeight * 0.001f),
                printMaterial(builder, "amp-panel", panelPicture(), 0.36f),
                at({0.f, 0.0001f, 0.f}, turnX(-90.f)),
                panel);

    auto skirt = builder.mesh("KnobSkirt", knobSkirt(), finish.black);
    auto cap = builder.mesh("KnobCap", knobCap(), finish.steel);
    auto line = builder.mesh("KnobLine",
                             roundedBox({0.0009f, 0.0008f, 0.0066f}, 0.0002f, 1),
                             builder.material("AmpKnobLine", {0.8f, 0.8f, 0.76f}, 0.5f));
    constexpr auto settings = std::array {-60.f, 20.f, 45.f, -20.f, 75.f, 10.f, -35.f, 50.f, -90.f, -120.f};

    for (std::size_t i = 0; i < knobPlaces.size(); ++i)
    {
        parts.knobs[i] = builder.group("Knob", at(onPanel(knobPlaces[i], 0.0002f), turnY(-settings[i])), panel);
        builder.add("Skirt", skirt, {}, parts.knobs[i]);
        builder.add("Cap", cap, {}, parts.knobs[i]);
        builder.add("Line", line, at({0.f, 0.0046f, -0.0094f}, turnX(-32.f)), parts.knobs[i]);
    }

    auto nut = builder.mesh("InputNut",
                            withFlatNormals(frustum(0.0085f, 0.0085f, 0.0028f, {.edge = 0.0004f, .segments = 6})),
                            finish.steel);
    auto ring = builder.mesh("InputRing", tube(0.0062f, 0.0016f, 0.0045f, {.edge = 0.0003f}), finish.steel);
    auto hole = builder.mesh("InputHole", disc(0.0047f, 24), finish.dark);

    for (auto x: jackPlaces)
    {
        builder.add("InputNut", nut, at(onPanel(x, 0.0002f)), panel);
        builder.add("InputRing", ring, at(onPanel(x, 0.0002f)), panel);
        builder.add("InputHole", hole, at(onPanel(x, 0.0032f)), panel);
    }

    parts.pilotLamp = addPilotLamp(builder, finish, at(onPanel(lampPlace)), panel);
    parts.input = position + lean * onPanel(jackPlaces[0], 0.0048f);
    parts.inputOutwards = lean * Vec3 {0.f, 1.f, 0.f};
}

void addCabinet(StageBuilder& builder, const Finish& finish, NodeHandle root)
{
    auto covered = [&](const std::string& name, const Primitive& mesh, const TRS& placement)
    { builder.add(name, mapBox(transformed(mesh, placement)), finish.covering, {}, root); };

    auto side = Vector<Vec2> {{back, bottom}, frontFoot, brow, topFront, {back, topFront.y}};
    auto cheek = extrude(side, board, {.edge = 0.005f, .edgeSegments = 4, .creaseDegrees = 12.f});

    for (auto end: {-1.f, 1.f})
        covered("Side", cheek, at({end * 0.5f * (width - board), 0.f, 0.f}, turnY(-90.f)));

    // Overlapping the sides' rounded edges, so that the covering looks to go on
    // over the corner.
    auto depth = topFront.x - back;
    covered("Top",
            roundedBox({width - 0.008f, board, depth}, 0.004f, 3),
            at({0.f, topFront.y - 0.5f * board, 0.5f * (topFront.x + back)}));
    covered("UnderTop", roundedBox({inner + 0.004f, 0.014f, 0.024f}, 0.003f), at({0.f, 0.478f, 0.082f}));
    covered("Bottom", roundedBox({inner + 0.004f, board, 0.262f}, 0.004f), at({0.f, bottom + 0.5f * board, 0.f}));
    covered("BackAbove", roundedBox({inner, 0.13f, 0.012f}, 0.003f), at({0.f, 0.415f, back + 0.012f}));
    covered("BackBelow", roundedBox({inner, 0.15f, 0.012f}, 0.003f), at({0.f, 0.108f, back + 0.012f}));

    // The open back's inside: the baffle's back and the speakers.
    builder.add("BaffleBack", roundedBox({inner, 0.37f, 0.012f}, 0.001f, 1), finish.dark, at({0.f, 0.215f, 0.104f}), root);
    auto speaker = builder.mesh("SpeakerBack",
                                lathe({{0.f, 0.f},
                                       {0.05f, 0.f},
                                       {0.05f, 0.035f},
                                       {0.035f, 0.037f},
                                       {0.045f, 0.06f},
                                       {0.135f, 0.115f},
                                       {0.14f, 0.12f},
                                       {0.f, 0.12f}},
                                      {.segments = 48, .edge = 0.002f}),
                                finish.black);

    for (auto x: {-0.155f, 0.155f})
        builder.add("SpeakerBack", speaker, at({x, 0.215f, -0.022f}, turnX(90.f)), root);

    builder.add("Chassis", roundedBox({inner, 0.05f, 0.17f}, 0.002f, 1), finish.steel, at({0.f, 0.452f, -0.03f}), root);
}

void addGrille(StageBuilder& builder, const Finish& finish, NodeHandle root)
{
    auto run = brow - frontFoot;
    auto lean = turnX(std::atan2(run.x, run.y) * 180.f / pi);
    auto grille = builder.group("Grille", at({0.f, 0.215f, 0.1185f}, lean), root);

    auto cloth = mapPlanar(roundedBox({inner - 0.004f, 0.366f, 0.012f}, 0.005f, 3), {0.f, 0.f, 1.f}, 0.128f);
    builder.add("Cloth", cloth, grilleCloth(builder), {}, grille);

    // The piping around the cloth.
    auto half = Vec2 {0.5f * inner - 0.0035f, 0.1835f};
    auto corners = roundedPath({{-half.x, 0.f, 0.f},
                                {-half.x, half.y, 0.f},
                                {half.x, half.y, 0.f},
                                {half.x, -half.y, 0.f},
                                {-half.x, -half.y, 0.f},
                                {-half.x, -0.002f, 0.f}},
                               0.006f);
    auto piping = sweep(corners, 0.0026f, {.smooth = false, .around = 12});
    builder.add("Piping",
                piping,
                builder.material("AmpPiping", {0.36f, 0.35f, 0.33f}, 0.5f),
                at({0.f, 0.f, 0.0062f}),
                grille);

    // A lip between the grille and the panel.
    auto lip = roundedBox({inner, 0.011f, 0.02f}, 0.003f, 2);
    builder.add("Lip", mapBox(lip), finish.covering, at({0.f, brow.y + 0.002f, 0.11f}), root);
}

void addHardware(StageBuilder& builder, const Finish& finish, AmpParts& parts)
{
    // Pressed corners a millimetre proud of the covering.
    auto corner = builder.mesh("Corner", roundedBox({0.034f, 0.034f, 0.034f}, 0.006f, 3), finish.steel);
    constexpr auto proud = 0.0008f - 0.017f;

    for (auto end: {-1.f, 1.f})
    {
        auto x = end * (0.5f * width + proud);
        builder.add("Corner", corner, at({x, bottom - proud, back - proud}), parts.root);
        builder.add("Corner", corner, at({x, bottom - proud, frontFoot.x + proud}), parts.root);
        builder.add("Corner", corner, at({x, topFront.y + proud, back - proud}), parts.root);
        builder.add("Corner", corner, at({x, topFront.y + proud, topFront.x - 0.002f + proud}), parts.root);
    }

    auto foot = builder.mesh("Foot", frustum(0.015f, 0.018f, bottom + 0.001f, {.edge = 0.002f}), finish.rubber);

    for (auto x: {-0.28f, 0.28f})
        for (auto z: {-0.1f, 0.1f})
            builder.add("Foot", foot, at({x, 0.f, z}), parts.root);

    // The folded legs: flat bars on a big screw.
    auto bar = extrude(roundedOutline({{-0.007f, -0.13f}, {0.007f, -0.13f}, {0.007f, 0.25f}, {-0.007f, 0.25f}}, 0.006f),
                       0.003f,
                       {.edge = 0.0007f, .edgeSegments = 2});
    auto screw = lathe({{0.f, 0.f}, {0.011f, 0.f}, {0.011f, 0.002f}, {0.f, 0.006f, Corner::Smooth}},
                       {.segments = 32, .edge = 0.0008f});

    for (int i = 0; i < 2; ++i)
    {
        auto end = i == 0 ? -1.f : 1.f;
        auto pivot = Vec3 {end * (0.5f * width + 0.0018f), 0.19f, -0.112f};
        auto leg = builder.group("Leg", at(pivot), parts.root);
        builder.add("Bar", bar, finish.chrome, at({}, turnY(90.f)), leg);
        builder.add("Screw", screw, finish.chrome, at({end * 0.0012f, 0.f, 0.f}, turnZ(-90.f * end)), leg);
        parts.legs[static_cast<std::size_t>(i)] = leg;
    }

    parts.handle = builder.group("Handle", at({0.f, topFront.y, -0.02f}), parts.root);
    auto arch = smoothCurve(Vector<Vec3> {{-0.12f, 0.004f, 0.f},
                                          {-0.1f, 0.009f, 0.f},
                                          {-0.05f, 0.022f, 0.f},
                                          {0.05f, 0.022f, 0.f},
                                          {0.1f, 0.009f, 0.f},
                                          {0.12f, 0.004f, 0.f}});
    auto grip = sweepSection(arch,
                             rectangleOutline({0.026f, 0.007f}, 0.003f),
                             {.smooth = false, .startCap = Cap::Flat, .endCap = Cap::Flat, .up = {0.f, 1.f, 0.f}});
    builder.add("Grip", grip, finish.covering, {}, parts.handle);

    for (auto end: {-1.f, 1.f})
    {
        builder.add("Cap", roundedBox({0.034f, 0.011f, 0.032f}, 0.004f, 4), finish.chrome, at({end * 0.12f, 0.005f, 0.f}), parts.handle);
        builder.add("Screw", screw, finish.steel, at({end * 0.12f, 0.0102f, 0.f}, {}, 0.5f), parts.handle);
    }
}
} // namespace

AmpParts addAmp(StageBuilder& builder, const AmpOptions& options)
{
    auto finish = makeFinish(builder);
    auto parts = AmpParts {};
    parts.root = builder.group(options.name, options.placement, options.parent);
    addCabinet(builder, finish, parts.root);
    addGrille(builder, finish, parts.root);
    addControls(builder, finish, parts);
    addHardware(builder, finish, parts);
    parts.microphone = {0.155f, 0.215f, 0.23f};
    parts.top = {0.f, topFront.y, 0.5f * (topFront.x + back)};
    parts.mains = {0.22f, 0.36f, back + 0.004f};
    return parts;
}
} // namespace Avenger::Props
