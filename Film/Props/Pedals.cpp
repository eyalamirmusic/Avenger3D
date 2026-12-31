#include "Film/Props/Pedals.h"

#include "Film/Core/Shapes.h"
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
constexpr auto width = 0.2f;

// The side's corners, as (z, y): the letters' slope at the back runs from the
// back edge to the ridge, the controls' face from there to the front edge.
constexpr auto backEdge = Vec2 {-0.06f, 0.046f};
constexpr auto ridge = Vec2 {-0.042f, 0.058f};
constexpr auto frontEdge = Vec2 {0.06f, 0.036f};
constexpr auto footHeight = 0.004f;

// The printed face, in millimetres, which are also its picture's units.
constexpr auto faceWidth = 197.f;
constexpr auto faceDepth = 101.f;

struct Print
{
    std::string id;
    std::string edgeLetters;
    std::string logo;
    std::string title;
    Rgba bandBright;
    Rgba bandDark;
    Rgba line;
};

struct Spot
{
    float x = 0.f;
    float y = 0.f;
};

constexpr auto knobSpots = std::array<Spot, pedalKnobCount> {{{20.f, 17.f},
                                                              {44.f, 17.f},
                                                              {87.f, 19.f},
                                                              {110.f, 19.f},
                                                              {133.f, 19.f},
                                                              {156.f, 19.f},
                                                              {180.f, 19.f}}};
constexpr auto knobAngles =
    std::array<float, pedalKnobCount> {-125.f, -40.f, 35.f, 70.f, -50.f, 110.f, 48.f};
constexpr auto switchSpots =
    std::array<Spot, pedalSwitchCount> {{{46.f, 80.f}, {161.f, 80.f}}};
constexpr auto lampSpots =
    std::array<Spot, pedalSwitchCount> {{{54.f, 59.5f}, {161.f, 62.f}}};
constexpr auto toggleSpots =
    std::array<Spot, 4> {{{98.f, 39.f}, {122.f, 39.f}, {146.f, 39.f}, {169.f, 39.f}}};

Print printOf(PedalKind kind)
{
    if (kind == PedalKind::Red)
        return {.id = "pedal-red",
                .edgeLetters = "FURNACE",
                .logo = "Cinder",
                .title = "HOTPLATE",
                .bandBright = hex(0x7e2417),
                .bandDark = hex(0x360e0a),
                .line = hex(0xc4482e)};

    return {.id = "pedal-blue",
            .edgeLetters = "MONSOON",
            .logo = "Harbor",
            .title = "TIDEMARK",
            .bandBright = hex(0x263c86),
            .bandDark = hex(0x10183f),
            .line = hex(0x4a66c8)};
}

const auto ink = hex(0xe9e8e2);

TextOptions centred(bool isBold = true)
{
    return {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = isBold};
}

// A glass valve in outline.
void drawValve(Canvas& canvas, Vec2 middle, const Rgba& colour)
{
    auto [x, y] = middle;
    canvas.drawCurve({{x - 2.2f, y + 4.f},
                      {x - 2.6f, y - 1.f},
                      {x - 1.6f, y - 4.2f},
                      {x, y - 5.6f},
                      {x + 1.6f, y - 4.2f},
                      {x + 2.6f, y - 1.f},
                      {x + 2.2f, y + 4.f}},
                     0.35f,
                     colour);
    canvas.drawLine({x - 2.4f, y + 4.f}, {x + 2.4f, y + 4.f}, 0.35f, colour);
    canvas.strokeRect({x - 1.1f, y - 2.4f, 2.2f, 4.8f}, 0.3f, colour);

    for (auto pin: {-1.5f, -0.5f, 0.5f, 1.5f})
        canvas.drawLine({x + pin, y + 4.f}, {x + pin, y + 5.6f}, 0.3f, colour);
}

// A ship's wheel drawn with single lines.
void drawEmblem(Canvas& canvas, Vec2 middle)
{
    canvas.strokeCircle(middle, 11.f, 0.4f, ink);
    canvas.strokeCircle(middle, 2.4f, 0.4f, ink);

    for (int i = 0; i < 6; ++i)
    {
        auto angle = pi / 3.f * static_cast<float>(i) + 0.26f;
        auto way = Vec2 {std::cos(angle), std::sin(angle)};
        canvas.strokeCircle(middle + way * 6.7f, 3.1f, 0.35f, ink);

        if (i % 3 == 0)
            continue;

        canvas.drawLine(middle + way * 9.8f, middle + way * 14.5f, 0.35f, ink);
    }

    canvas.drawLine({middle.x - 16.f, middle.y}, {middle.x + 16.f, middle.y}, 0.3f, ink);
}

void drawKnobScale(Canvas& canvas, const Spot& spot)
{
    for (int i = 0; i <= 10; ++i)
    {
        auto angle = (-150.f + 30.f * static_cast<float>(i)) * pi / 180.f;
        auto way = Vec2 {std::sin(angle), -std::cos(angle)};
        auto middle = Vec2 {spot.x, spot.y};
        canvas.drawLine(middle + way * 9.2f, middle + way * 10.9f, 0.4f, ink);
    }
}

void drawBand(Canvas& canvas, const Print& print)
{
    canvas.clear(hex(0x0c0c0e));

    // The coloured part steps up to the right of the name.
    auto fade = Paint::linear({0.f, 0.f},
                              {0.f, 58.f},
                              {{0.f, print.bandDark},
                               {0.35f, print.bandBright},
                               {1.f, print.bandDark}});
    canvas.fillPolygon({{0.f, 0.f},
                        {faceWidth, 0.f},
                        {faceWidth, 47.f},
                        {68.f, 47.f},
                        {62.f, 53.f},
                        {0.f, 53.f}},
                       fade);

    canvas.drawPolyline({{0.f, 55.5f}, {63.f, 55.5f}, {69.f, 49.5f}, {faceWidth, 49.5f}},
                        0.5f,
                        ink.withAlpha(0.8f));
    canvas.drawPolyline({{0.f, 70.5f}, {faceWidth, 70.5f}}, 0.35f, print.line);
    canvas.drawPolyline({{0.f, 68.8f}, {faceWidth, 68.8f}},
                        0.9f,
                        print.bandBright.withAlpha(0.8f));
}

void drawControls(Canvas& canvas, const Print& print)
{
    for (const auto& spot: knobSpots)
        drawKnobScale(canvas, spot);

    constexpr auto knobNames = std::array {"LEVEL 2", "LEVEL 1", "TOP", "MID", "LOW",
                                           "SHAPE", "GAIN"};

    for (int i = 0; i < pedalKnobCount; ++i)
    {
        auto [x, y] = knobSpots[static_cast<std::size_t>(i)];
        auto label = Vec2 {x, y - 13.6f};

        if (i < 2)
        {
            canvas.fillRoundedRect({x - 9.5f, label.y - 1.9f, 19.f, 3.8f}, 0.6f, ink);
            canvas.drawText(
                knobNames[static_cast<std::size_t>(i)], label, 3.8f, hex(0x141418), centred());
            continue;
        }

        canvas.drawText(knobNames[static_cast<std::size_t>(i)], label, 3.7f, ink, centred());
    }

    constexpr auto toggleNames = std::array {"BRIGHT", "FOCUS", "DEPTH", "BOOST"};

    for (int i = 0; i < 4; ++i)
    {
        auto [x, y] = toggleSpots[static_cast<std::size_t>(i)];
        canvas.drawText(
            toggleNames[static_cast<std::size_t>(i)], {x, y + 6.8f}, 2.7f, ink, centred());

        for (int k = 0; k < 3; ++k)
        {
            auto line = y - 3.3f + 3.3f * static_cast<float>(k);
            constexpr auto marks = std::array {"HI", "FLAT", "LO"};
            canvas.drawLine({x + 2.8f, line}, {x + 4.6f, line}, 0.25f, ink);
            canvas.drawText(marks[static_cast<std::size_t>(k)],
                            {x + 5.4f, line},
                            2.1f,
                            ink,
                            {.anchor = TextAnchor::Middle, .bold = true});
        }
    }

    canvas.fillRoundedRect({61.f, 8.f, 13.f, 25.f}, 1.f, print.bandDark);
    canvas.strokeRoundedRect({61.f, 8.f, 13.f, 25.f}, 1.f, 0.35f, ink);
    canvas.drawText("VALVE", {67.5f, 11.4f}, 2.7f, ink, centred());
    drawValve(canvas, {67.5f, 20.5f}, ink);
    canvas.drawText("DRIVE", {67.5f, 30.2f}, 2.7f, ink, centred());
}

void drawNames(Canvas& canvas, const Print& print)
{
    canvas.drawText(print.logo,
                    {33.f, 38.5f},
                    15.5f,
                    ink,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .letterSpacing = -0.01f,
                     .outline = 0.5f,
                     .outlineColour = ink});
    canvas.drawText("CLASSIC VALVE DISTORTION", {33.f, 49.5f}, 3.1f, ink, centred());

    canvas.drawText(print.title,
                    {112.f, 60.5f},
                    9.6f,
                    ink,
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true,
                     .letterSpacing = 0.1f});

    canvas.fillRoundedRect({59.f, 56.4f, 6.f, 6.8f}, 0.6f, ink);
    canvas.drawText("1", {62.f, 59.9f}, 6.2f, hex(0x141418), centred());
    canvas.drawText("2", {38.f, 59.9f}, 6.2f, ink, centred());
    canvas.fillCircle({45.5f, 59.5f}, 1.9f, hex(0x2a0704));

    canvas.drawText("SELECT", {46.f, 94.f}, 4.8f, ink, centred());
    canvas.drawText("BYPASS", {161.f, 94.f}, 4.8f, ink, centred());
    drawEmblem(canvas, {103.f, 85.f});

    canvas.drawText("OUTPUT", {4.f, 81.f}, 3.1f, ink, {.bold = true});
    canvas.drawText("INSERT", {4.f, 61.f}, 3.1f, ink, {.bold = true});
    canvas.drawText("15V", {2.f, 25.f}, 2.5f, ink, {.bold = true});
    canvas.drawText(
        "INPUT", {193.f, 61.f}, 3.1f, ink, {.align = TextAlign::Right, .bold = true});
}

Canvas facePicture(const Print& print)
{
    constexpr auto perUnit = 13.f;
    auto canvas = Canvas {static_cast<int>(faceWidth * perUnit),
                          static_cast<int>(faceDepth * perUnit),
                          perUnit};
    drawBand(canvas, print);
    drawControls(canvas, print);
    drawNames(canvas, print);
    canvas.addGrain({.speckle = 0.05f, .blotches = 0.1f, .size = 0.12f, .seed = 4});
    return canvas;
}

// The big letters, set to fill the slope from end to end.
Canvas edgePicture(const Print& print)
{
    constexpr auto perUnit = 13.f;
    constexpr auto depth = 20.f;
    auto canvas = Canvas {static_cast<int>(faceWidth * perUnit),
                          static_cast<int>(depth * perUnit),
                          perUnit};
    canvas.clear(hex(0x0c0c0e));

    auto options = centred();
    options.letterSpacing = 0.08f;
    options.outline = 1.7f;
    options.outlineColour = hex(0xf2f1ec);
    auto size = 21.f;
    auto natural = measureText(print.edgeLetters, size, options).width;
    auto layer = Canvas {static_cast<int>((natural + 6.f) * perUnit),
                         static_cast<int>(depth * perUnit),
                         perUnit};
    layer.clear(hex(0xf2f1ec, 0.f));
    layer.drawText(print.edgeLetters,
                   {0.5f * layer.getWidth(), 0.5f * depth},
                   size,
                   hex(0xf2f1ec),
                   options);
    canvas.drawCanvas(layer, {4.f, 0.f, faceWidth - 8.f, depth});

    // A stencil's bridges.
    canvas.fillRect({0.f, 10.6f, faceWidth, 0.7f}, hex(0x0c0c0e));
    canvas.addGrain({.speckle = 0.05f, .blotches = 0.12f, .size = 0.12f, .seed = 9});
    return canvas;
}

// About +Y, its pointer towards the back at rest.
Primitive knobBody()
{
    auto turned = lathe({{0.f, 0.f},
                         {0.0083f, 0.f},
                         {0.0083f, 0.0018f},
                         {0.0072f, 0.003f},
                         {0.0066f, 0.0125f},
                         {0.0056f, 0.0136f},
                         {0.f, 0.013f, Corner::Smooth}},
                        {.segments = 90, .edge = 0.0004f, .edgeSegments = 2});

    return deformed(std::move(turned),
                    [](const Vec3& point)
                    {
                        if (point.y < 0.003f)
                            return point;

                        auto angle = std::atan2(point.x, point.z);
                        auto rise = std::min(1.f, (point.y - 0.003f) / 0.002f);
                        auto flute = 1.f + 0.028f * rise * std::cos(15.f * angle);
                        return Vec3 {point.x * flute, point.y, point.z * flute};
                    });
}

Primitive knobPointer()
{
    auto top = transformed(roundedBox({0.0011f, 0.0006f, 0.0056f}, 0.0002f, 1),
                           at({0.f, 0.0135f, -0.0032f}));
    auto side = transformed(roundedBox({0.0011f, 0.0096f, 0.0006f}, 0.0002f, 1),
                            at({0.f, 0.0084f, -0.00705f}, turnX(3.5f)));
    return merged({top, side});
}

// Washer, hexagon nut and threaded neck, up to `height`.
Primitive nutAndNeck(float across, float height)
{
    auto washer = frustum(across * 1.16f, across * 1.16f, 0.0008f, {.edge = 0.0002f});
    auto nut = withFlatNormals(transformed(
        frustum(across, across, 0.0024f, {.edge = 0.0003f, .segments = 6}),
        at({0.f, 0.0008f, 0.f}, turnY(14.f))));
    auto neck = Vector<ProfilePoint> {{0.f, 0.0008f}};

    for (auto y = 0.0032f; y < height - 0.0006f; y += 0.0006f)
    {
        neck.add({across * 0.72f, y});
        neck.add({across * 0.68f, y + 0.0003f});
    }

    neck.add({across * 0.7f, height});
    neck.add({0.f, height});
    return merged({washer, nut, lathe(neck, {.segments = 40})});
}

Primitive footswitchCap()
{
    return lathe({{0.f, -0.004f},
                  {0.0052f, -0.004f},
                  {0.0052f, 0.0052f},
                  {0.0046f, 0.0066f, Corner::Smooth},
                  {0.003f, 0.0073f, Corner::Smooth},
                  {0.f, 0.0076f, Corner::Smooth}},
                 {.segments = 48, .edge = 0.0005f});
}

Primitive lampLens()
{
    return lathe({{0.f, 0.f},
                  {0.0021f, 0.f, Corner::Smooth},
                  {0.0021f, 0.001f, Corner::Smooth},
                  {0.0015f, 0.0022f, Corner::Smooth},
                  {0.f, 0.0027f, Corner::Smooth}},
                 {.segments = 28});
}

// A cross-head screw, on its surface and about +Y.
void addScrew(StageBuilder& builder,
              MaterialHandle steel,
              MaterialHandle dark,
              const TRS& placement,
              NodeHandle parent)
{
    auto screw = builder.group("Screw", placement, parent);
    builder.add("Head",
                lathe({{0.f, 0.f},
                       {0.0023f, 0.f},
                       {0.0023f, 0.0004f},
                       {0.0013f, 0.001f, Corner::Smooth},
                       {0.f, 0.0011f, Corner::Smooth}},
                      {.segments = 24}),
                steel,
                {},
                screw);
    auto slot = makeBox({0.0026f, 0.0001f, 0.0005f});
    auto cross = merged({slot, transformed(slot, at({}, turnY(90.f)))});
    builder.add("Cross", cross, dark, at({0.f, 0.0011f, 0.f}), screw);
}

struct Finish
{
    MaterialHandle steel;
    MaterialHandle chrome;
    MaterialHandle black;
    MaterialHandle dark;
    MaterialHandle knob;
    MaterialHandle pointer;
};

// The side panel's socket, its face 4 mm out from the wall.
PedalJack addJack(StageBuilder& builder,
                  const Finish& finish,
                  float side,
                  float z,
                  bool isPower,
                  NodeHandle parent)
{
    auto outwards = Vec3 {side, 0.f, 0.f};
    auto wall = Vec3 {side * 0.5f * width, 0.021f, z};

    // The small one sits behind the label of the first knobs.
    if (isPower)
        wall.y += 0.008f;

    auto jack = builder.group("Jack", at(wall, pointYAlong(outwards)), parent);
    auto across = isPower ? 0.0058f : 0.0076f;
    builder.add("Nut", nutAndNeck(across, 0.004f), isPower ? finish.black : finish.steel, {}, jack);
    builder.add("Hole", disc(across * 0.45f, 24), finish.dark, at({0.f, 0.0042f, 0.f}), jack);
    return {wall + outwards * 0.0042f, outwards};
}

// On the printed face: x and y in millimetres from its top left, y down it.
Vec3 onFace(const Spot& spot, float height = 0.f)
{
    return {(spot.x - 0.5f * faceWidth) * 0.001f,
            height,
            (spot.y - 0.5f * faceDepth) * 0.001f};
}

// A flat picture's rotation from facing +Z to facing the way that leans `degrees`
// from straight up towards the front.
Quat lyingAndLeaning(float degrees)
{
    return turnX(degrees - 90.f);
}

struct Slope
{
    Vec3 middle;
    float degrees = 0.f;
};

Slope slopeBetween(const Vec2& back, const Vec2& front)
{
    auto run = front - back;
    auto middle = (front + back) * 0.5f;
    return {{0.f, middle.y, middle.x}, std::atan2(-run.y, run.x) * 180.f / pi};
}

void addEnclosure(StageBuilder& builder, const Print& print, const Finish& finish, NodeHandle root)
{
    auto side = Vector<Vec2> {{backEdge.x, footHeight},
                              {frontEdge.x, footHeight},
                              frontEdge,
                              ridge,
                              backEdge};
    auto shell = extrude(side, width, {.edge = 0.0013f, .edgeSegments = 2, .creaseDegrees = 8.f});
    builder.add("Case", shell, finish.black, at({}, turnY(-90.f)), root);

    auto letters = slopeBetween(backEdge, ridge);
    auto lifted = letters.middle + turnX(letters.degrees) * Vec3 {0.f, 0.0002f, 0.f};
    builder.add("Letters",
                makePanel(faceWidth * 0.001f, 0.02f),
                printMaterial(builder, print.id + "-letters", edgePicture(print), 0.38f),
                at(lifted, lyingAndLeaning(letters.degrees)),
                root);

    auto foot = builder.mesh("Foot",
                             frustum(0.0075f, 0.0085f, footHeight + 0.0003f, {.edge = 0.0008f}),
                             finish.dark);

    for (auto x: {-0.084f, 0.084f})
        for (auto z: {-0.046f, 0.046f})
            builder.add("Foot", foot, at({x, 0.f, z}), root);

    // Two screws in each side hold the lid.
    for (auto end: {-1.f, 1.f})
        for (auto z: {-0.048f, 0.05f})
            addScrew(builder,
                     finish.steel,
                     finish.dark,
                     at({end * 0.5f * width, 0.03f, z}, turnZ(-90.f * end)),
                     root);
}

MaterialHandle lampMaterial(StageBuilder& builder,
                            const std::string& name,
                            const Vec3& colour,
                            float brightness)
{
    auto lamp = dielectric(name, colour * (brightness > 0.f ? 0.3f : 0.12f), 0.15f);
    lamp.emissiveFactor = colour;
    lamp.emissiveStrength = brightness;
    return builder.material(lamp);
}

Finish makeFinish(StageBuilder& builder)
{
    return {.steel = builder.material(Materials::nickel(builder, 0.22f)),
            .chrome = builder.material(Materials::chrome(builder)),
            .black = builder.material(
                Materials::scaled(Materials::powderCoat(builder), 0.35f)),
            .dark = builder.material("PedalDark", {0.004f, 0.004f, 0.004f}, 0.7f),
            .knob = builder.material(Materials::glossyPlastic(builder)),
            .pointer = builder.material("PedalPointer", {0.8f, 0.8f, 0.77f}, 0.4f)};
}

void addToggles(StageBuilder& builder, const Finish& finish, NodeHandle face)
{
    auto well = builder.mesh("ToggleWell", chamferedBox({0.0042f, 0.0006f, 0.0092f}, 0.0002f), finish.dark);
    auto nub = builder.mesh("ToggleNub", roundedBox({0.0032f, 0.003f, 0.0036f}, 0.0004f, 2), finish.knob);
    constexpr auto positions = std::array {-0.0024f, 0.f, 0.0024f, 0.f};

    for (int i = 0; i < 4; ++i)
    {
        auto spot = onFace(toggleSpots[static_cast<std::size_t>(i)], 0.0004f);
        builder.add("ToggleWell", well, at(spot), face);
        spot.z += positions[static_cast<std::size_t>(i)];
        builder.add("ToggleNub", nub, at(spot + Vec3 {0.f, 0.0012f, 0.f}), face);
    }
}
} // namespace

PedalParts addPedal(StageBuilder& builder, const PedalOptions& options)
{
    auto print = printOf(options.kind);
    auto finish = makeFinish(builder);
    auto parts = PedalParts {};
    parts.root = builder.group(print.id, options.placement, options.parent);
    addEnclosure(builder, print, finish, parts.root);

    auto slope = slopeBetween(ridge, frontEdge);
    auto lean = turnX(slope.degrees);
    auto face = builder.group("Face", at(slope.middle, lean), parts.root);
    builder.add("Print",
                makePanel(faceWidth * 0.001f, faceDepth * 0.001f),
                printMaterial(builder, print.id + "-face", facePicture(print), 0.34f),
                at({0.f, 0.0002f, 0.f}, lyingAndLeaning(0.f)),
                face);

    auto knob = builder.mesh("Knob", knobBody(), finish.knob);
    auto pointer = builder.mesh("KnobPointer", knobPointer(), finish.pointer);

    for (std::size_t i = 0; i < knobSpots.size(); ++i)
    {
        auto placement = at(onFace(knobSpots[i], 0.0006f), turnY(-knobAngles[i]));
        parts.knobs[i] = builder.group("Knob", placement, face);
        builder.add("Body", knob, {}, parts.knobs[i]);
        builder.add("Pointer", pointer, {}, parts.knobs[i]);
    }

    addToggles(builder, finish, face);

    constexpr auto neckHeight = 0.0062f;
    auto neck = builder.mesh("SwitchNeck", nutAndNeck(0.0088f, neckHeight), finish.steel);
    auto cap = builder.mesh("SwitchCap", footswitchCap(), finish.chrome);
    auto lens = lampLens();
    auto collar = builder.mesh("LampCollar", torus(0.0025f, 0.0005f, {.segments = 32, .around = 10}), finish.dark);

    // Amber by the channel switch, yellow-green by the bypass.
    auto colours = std::array {Vec3 {1.f, 0.14f, 0.004f}, Vec3 {0.85f, 0.6f, 0.03f}};

    for (std::size_t i = 0; i < switchSpots.size(); ++i)
    {
        builder.add("SwitchNeck", neck, at(onFace(switchSpots[i])), face);
        auto rest = onFace(switchSpots[i], neckHeight);
        parts.footswitches[i] = builder.add("Footswitch", cap, at(rest), face);
        parts.ballOfFoot[i] = slope.middle + lean * (rest + Vec3 {0.f, 0.0076f, 0.f});

        auto spot = at(onFace(lampSpots[i], 0.0004f));
        builder.add("LampCollar", collar, spot, face);
        parts.litLamps[i] = builder.add(
            "LampLit", lens, lampMaterial(builder, "LampLit", colours[i], 2.2f), spot, face);

        // Hidden inside the lit one until that is taken away.
        auto smaller = spot;
        smaller.scale = {0.96f, 0.96f, 0.96f};
        parts.darkLamps[i] = builder.add(
            "LampDark", lens, lampMaterial(builder, "LampDark", colours[i], 0.f), smaller, face);
    }

    parts.topNormal = lean * Vec3 {0.f, 1.f, 0.f};
    parts.output = addJack(builder, finish, -1.f, 0.031f, false, parts.root);
    parts.insert = addJack(builder, finish, -1.f, 0.009f, false, parts.root);
    parts.power = addJack(builder, finish, -1.f, -0.014f, true, parts.root);
    parts.input = addJack(builder, finish, 1.f, 0.009f, false, parts.root);
    return parts;
}

void pressFootswitch(StagePose& pose, const PedalParts& pedal, int index, float amount)
{
    pose.shift(pedal.footswitches[static_cast<std::size_t>(index)],
               {0.f, -footswitchTravel * amount, 0.f});
}

void setPedalLamp(StagePose& pose, const PedalParts& pedal, int index, bool isLit)
{
    auto lamp = pedal.litLamps[static_cast<std::size_t>(index)];
    auto placement = pose.rest(lamp);

    if (!isLit)
        placement.scale = {};

    pose.place(lamp, placement);
}
} // namespace Avenger::Props
