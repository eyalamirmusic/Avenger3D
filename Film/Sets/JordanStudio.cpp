#include "Film/Sets/JordanStudio.h"

#include "Film/Kit/Canvas/Canvas.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace Avenger::Sets
{
namespace
{
using EACPModels::Primitive;
using EACPModels::Vector;
using namespace Shapes;

constexpr auto halfWidth = jordanStudioSize.x * 0.5f;
constexpr auto halfDepth = jordanStudioSize.z * 0.5f;
constexpr auto roomHeight = jordanStudioSize.y;

// The cupboard doors' faces, and the black shelf unit to their right.
constexpr auto cupboardFront = -1.98f;
constexpr auto cupboardRight = 0.3f;
constexpr auto unitWidth = 0.74f;
constexpr auto unitHeight = 1.56f;

// The same number between 0 and 1 for the same seed.
float scatter(int seed)
{
    auto value = std::sin(static_cast<float>(seed) * 12.9898f + 4.1414f) * 43758.547f;
    return value - std::floor(value);
}

float scatter(int seed, float low, float high)
{
    return low + (high - low) * scatter(seed);
}

Primitive moved(Primitive mesh, const Vec3& position, const Quat& rotation = {})
{
    return transformed(std::move(mesh), at(position, rotation));
}

Primitive tinted(Primitive mesh, const Vec3& colour)
{
    return coloured(std::move(mesh),
                    [colour](const Vec3&, const Vec3&) { return colour; });
}

Primitive pipe(const Vec3& from, const Vec3& to, float radius)
{
    return sweep({from, to},
                 radius,
                 {.smooth = false, .startCap = Cap::Flat, .endCap = Cap::Flat,
                  .capEdge = radius * 0.2f, .capSegments = 2, .around = 14});
}

// One wall's rectangle, its lower left corner at the origin, facing +Z.
Primitive wallPiece(float left, float bottom, float right, float top)
{
    return flatShape({{left, bottom}, {right, bottom}, {right, top}, {left, top}});
}

// ---------------------------------------------------------------- pictures

Canvas panelPicture(bool light, int seed)
{
    auto canvas = Canvas {1536, 256};
    auto ink = light ? hex(0x3c4048) : hex(0xb9bec6);
    canvas.clear(light ? hex(0xc9ccd0) : hex(0x131417));

    // A display, groups of buttons and rows of marks.
    canvas.fillRoundedRect({600, 50, 250, 120}, 6, hex(0x080a0c));
    canvas.fillRoundedRect({612, 60, 226, 100}, 3, hex(0x27424d));

    for (int line = 0; line < 4; ++line)
        canvas.fillRect({622, 72.f + 21.f * line, scatter(seed + line, 90, 200), 6},
                        hex(0x7fb0bd));

    for (int group = 0; group < 4; ++group)
    {
        auto left = group < 2 ? 60.f + 260.f * group : 900.f + 290.f * (group - 2);

        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 7; ++column)
            {
                auto box = Box2 {left + 32.f * column, 60.f + 46.f * row, 22, 13};
                auto isLit = scatter(seed + group * 40 + row * 9 + column) > 0.86f;
                canvas.fillRoundedRect(box,
                                       3,
                                       isLit   ? hex(0xe05030)
                                       : light ? hex(0x7d828a)
                                               : hex(0x4a4e55));
                canvas.fillRect({box.x + 2, box.y - 8, 16, 3}, ink.withAlpha(0.7f));
            }

        canvas.drawLine({left, 34}, {left + 214, 34}, 2, ink.withAlpha(0.5f));
    }

    canvas.drawText(light ? "Meridian 61" : "NORTHLIGHT", {60, 236}, 24, ink, {.bold = true});
    canvas.addGrain({.speckle = 0.04f, .seed = static_cast<unsigned>(seed)});
    return canvas;
}

Canvas labelPicture(const std::string& text)
{
    auto canvas = Canvas {256, 128};
    canvas.clear(hex(0xdcdad2));
    canvas.strokeRect({5, 5, 246, 118}, 3, hex(0x9a978c));
    canvas.drawText(text,
                    {128, 66},
                    54,
                    hex(0x1c1d22),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle});
    canvas.addGrain();
    return canvas;
}

// Small figures and blocks in warm colours, as on a printed storage box.
Canvas patternPicture()
{
    auto canvas = Canvas {768, 512};
    canvas.clear(hex(0xb08a52));
    const Rgba colours[] = {hex(0x8c2f1e), hex(0xd9b36a), hex(0x2f4a4a), hex(0x54331c),
                            hex(0xc9682e), hex(0xe6d3a0)};

    for (int row = 0; row < 8; ++row)
        for (int column = 0; column < 12; ++column)
        {
            auto seed = row * 31 + column * 7;
            auto x = 64.f * column + 32.f;
            auto y = 64.f * row + 32.f;
            auto colour = colours[static_cast<int>(scatter(seed) * 5.99f)];
            auto other = colours[static_cast<int>(scatter(seed + 500) * 5.99f)];
            canvas.fillRect({x - 30, y - 30, 60, 60}, colour);

            if (scatter(seed + 90) > 0.5f)
                canvas.fillPolygon({{x, y - 24}, {x + 22, y + 22}, {x - 22, y + 22}},
                                   other);
            else
                canvas.fillCircle({x, y}, 20, other);

            canvas.fillCircle({x, y - 6}, 7, hex(0x2a1a10));
        }

    canvas.addGrain({.speckle = 0.12f, .blotches = 0.14f});
    return canvas;
}

// Brown grey stone with pale veins.
Canvas marblePicture()
{
    auto canvas = Canvas {1024, 1024};
    canvas.clear(hex(0x4a433d));

    for (int i = 0; i < 90; ++i)
    {
        auto x = scatter(i, -80, 1024);
        auto y = scatter(i + 200, -80, 1024);
        auto size = scatter(i + 400, 60, 260);
        canvas.fillEllipse({x, y, size, size * 0.6f},
                           mix(hex(0x332d29), hex(0x776c60), scatter(i + 600))
                               .withAlpha(0.35f));
    }

    canvas.blur(26);

    for (int i = 0; i < 26; ++i)
    {
        auto points = Points {};
        auto x = scatter(i + 800, -100, 1000);
        auto y = scatter(i + 900, 0, 1024);

        for (int step = 0; step < 7; ++step)
        {
            points.push_back({x, y});
            x += scatter(i * 9 + step, 30, 130);
            y += scatter(i * 11 + step + 70, -80, 80);
        }

        canvas.drawCurve(points,
                         scatter(i + 40, 2, 11),
                         hex(0x9a8f82, scatter(i + 60, 0.08f, 0.3f)));
    }

    canvas.blur(4.f);
    canvas.addGrain({.speckle = 0.09f, .blotches = 0.12f});
    return canvas;
}

// Staves with loose notes, or lines of writing.
Canvas paperPicture(bool music, int seed)
{
    auto canvas = Canvas {512, 724};
    canvas.clear(hex(0xdfddd5));
    auto ink = hex(0x35363c);

    if (music)
        for (int stave = 0; stave < 8; ++stave)
        {
            auto top = 60.f + 80.f * stave;

            for (int line = 0; line < 5; ++line)
                canvas.drawLine({40, top + 8.f * line}, {472, top + 8.f * line}, 1.2f, ink);

            for (int note = 0; note < 13; ++note)
            {
                auto x = 70.f + 30.f * note;
                auto y = top + scatter(seed + stave * 17 + note, 0, 32);
                canvas.fillEllipse({x, y - 4, 11, 8}, ink);
                canvas.drawLine({x + 10, y}, {x + 10, y - 26}, 1.5f, ink);
            }
        }
    else
        for (int line = 0; line < 20; ++line)
            canvas.fillRect({50, 70.f + 30.f * line, scatter(seed + line, 160, 410), 5},
                            ink.withAlpha(0.6f));

    canvas.addGrain();
    return canvas;
}

Canvas greeneryPicture()
{
    auto canvas = Canvas {512, 384};
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0, 0}, {0, 384}, hex(0xd8f2ff), hex(0x6fb0c8)));

    for (int i = 0; i < 520; ++i)
    {
        auto x = scatter(i, -20, 530);
        auto y = 400.f * std::sqrt(scatter(i + 2300, 0.04f, 1.f));
        auto size = scatter(i + 4600, 16, 84);
        canvas.fillEllipse({x - size * 0.5f, y - size * 0.4f, size, size * 0.6f},
                           mix(hex(0x2a5c48), hex(0x8dbb86), scatter(i + 6900))
                               .withAlpha(0.3f));
    }

    canvas.drawCurve({{90, 384}, {120, 250}, {105, 120}, {150, -10}}, 13, hex(0x31473a));
    canvas.drawCurve({{112, 200}, {200, 140}, {290, 90}}, 6, hex(0x31473a));
    canvas.blur(9.f);
    return canvas;
}

// The dim, grey-green editor on the upright monitor.
Canvas monitorPicture()
{
    auto canvas = Canvas {800, 600};
    canvas.clear(hex(0x46605f));
    canvas.fillRect({0, 0, 800, 34}, hex(0x2c4142));
    canvas.drawText("Layers", {16, 24}, 20, hex(0xb5cfca));

    for (int row = 0; row < 9; ++row)
    {
        auto top = 52.f + 58.f * row;
        canvas.fillRect({14, top, 130, 46}, hex(0x35494a));
        canvas.fillRect({26, top + 18, scatter(row, 40, 100), 7}, hex(0x9dbab5));

        for (auto x = 156.f; x < 760.f;)
        {
            auto width = scatter(row * 41 + static_cast<int>(x), 30, 150);
            auto shade = scatter(row * 13 + static_cast<int>(x));
            canvas.fillRoundedRect({x, top, std::min(width, 786.f - x), 46},
                                   4,
                                   mix(hex(0x3a5454), hex(0x89a8a0), shade));
            x += width + 8.f;
        }
    }

    canvas.drawLine({430, 34}, {430, 600}, 2, hex(0xdfeeea));
    canvas.fillRect(canvas.getBounds(), hex(0x6e7674, 0.45f));
    return canvas;
}

Canvas badgePicture()
{
    auto canvas = Canvas {256, 384};
    canvas.clear(hex(0x17181b));
    canvas.fillRect({24, 40, 208, 60}, hex(0xa9adb3));
    canvas.drawText("CREW", {128, 71}, 44, hex(0x17181b),
                    {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});

    for (int i = 0; i < 6; ++i)
        canvas.fillRect({40, 140.f + 32.f * i, scatter(i + 5, 80, 176), 12}, hex(0x7b8088));

    return canvas;
}

Canvas landscapePicture()
{
    auto canvas = Canvas {640, 420};
    canvas.clear(hex(0xb8b5ab));
    canvas.fillRect({50, 45, 540, 330},
                    Paint::linear({0, 45}, {0, 375}, hex(0x4e5a6a), hex(0x9a9484)));
    canvas.fillCurve({{40, 300}, {170, 220}, {300, 280}, {450, 190}, {600, 270}, {600, 380}, {40, 380}},
                     hex(0x2d3236));
    canvas.addGrain();
    return canvas;
}

// ---------------------------------------------------------------- the set

struct KeyboardStyle
{
    int octaves = 5;
    float depth = 0.3f;
    float height = 0.09f;
    MaterialHandle shell;
    MaterialHandle panel;
    bool knobs = true;
};

float keyboardWidth(int octaves)
{
    return static_cast<float>(octaves * 7 + 1) * 0.0235f + 0.14f;
}

class Studio
{
public:
    Studio(StageBuilder& builderToUse, const JordanStudioOptions& optionsToUse)
        : builder(builderToUse)
        , options(optionsToUse)
    {
    }

    JordanStudioParts build()
    {
        parts.root = builder.group("JordanStudio");
        makeMaterials();
        addShell();
        addCupboards();
        addShelfUnit();
        addRecords();
        addBackRack();
        addMonitor();
        addWorkstationClutter();
        addDesk();
        addFrontWall();
        addEquipmentRack();
        addSynthCorner();
        addLights();
        addAnchors();
        return parts;
    }

private:
    MaterialHandle use(EACPModels::Material material)
    {
        return builder.material(std::move(material));
    }

    NodeHandle put(const std::string& name,
                   Primitive mesh,
                   MaterialHandle material,
                   const TRS& placement = {},
                   NodeHandle parent = {})
    {
        return builder.add(name,
                           std::move(mesh),
                           material,
                           placement,
                           parent.isValid() ? parent : parts.root);
    }

    NodeHandle group(const std::string& name,
                     const TRS& placement,
                     NodeHandle parent = {})
    {
        return builder.group(name, placement, parent.isValid() ? parent : parts.root);
    }

    MaterialHandle glow(const std::string& name, const Vec3& colour, float strength)
    {
        auto material = EACPModels::Material {};
        material.name = name;
        material.baseColourFactor = {0.f, 0.f, 0.f, 1.f};
        material.metallicFactor = 0.f;
        material.roughnessFactor = 0.5f;
        material.emissiveFactor = colour;
        material.emissiveStrength = strength;
        return builder.material(std::move(material));
    }

    void makeMaterials()
    {
        wall = use(Materials::paintedWall(builder, {0.1f, 0.107f, 0.125f}, 0.4f, 0.7f));
        paleWall = use(Materials::paintedWall(builder, {0.26f, 0.285f, 0.32f}, 0.4f, 0.7f));
        door = use(Materials::paintedWall(builder, {0.09f, 0.094f, 0.105f}, 0.15f, 0.4f));
        ceiling = use(Materials::paintedWall(builder, {0.05f, 0.05f, 0.055f}, 0.4f, 0.8f));
        carpet = use(Materials::carpet(builder, {0.05f, 0.047f, 0.045f}));
        archive = use(Materials::paintedWall(builder, {0.27f, 0.285f, 0.32f}, 0.15f, 0.5f));
        archiveLid = use(Materials::paintedWall(builder, {0.2f, 0.21f, 0.24f}, 0.15f, 0.5f));
        steel = use(Materials::powderCoat(builder, {0.022f, 0.022f, 0.024f}));
        black = use(Materials::mattePlastic(builder));
        glossBlack = use(Materials::glossyPlastic(builder));
        white = use(Materials::glossyPlastic(builder, {0.6f, 0.6f, 0.58f}));
        silver = use(Materials::glossyPlastic(builder, {0.36f, 0.37f, 0.39f}));
        red = use(Materials::glossyPlastic(builder, Materials::keyboardRed));
        keyWhite = use(Materials::pianoKeyWhite(builder));
        keyBlack = use(Materials::pianoKeyBlack(builder));
        rubber = use(Materials::rubber(builder));
        chrome = use(Materials::chrome(builder));
        nickel = use(Materials::nickel(builder));
        aluminium = use(Materials::brushedAluminium(builder));
        painted = use(Materials::mattePlastic(builder, {0.9f, 0.9f, 0.9f}));
        bag = use(Materials::wovenFabric(builder, {.colour = {0.016f, 0.016f, 0.018f}}));
        curtain = use(Materials::felt(builder, {0.012f, 0.012f, 0.014f}));
        redCloth = use(Materials::felt(builder, {0.085f, 0.008f, 0.01f}));
        blueCloth = use(Materials::cottonJersey(builder, {0.08f, 0.13f, 0.27f}));
        pads = use(Materials::softTouch(builder));
        darkPanel = printMaterial(builder, "StudioPanelDark", panelPicture(false, 3), 0.42f);
        palePanel = printMaterial(builder, "StudioPanelPale", panelPicture(true, 9), 0.45f);
        music = printMaterial(builder, "StudioSheetMusic", paperPicture(true, 5));
        notes = printMaterial(builder, "StudioNotes", paperPicture(false, 21));
        bulb = glow("StudioBulb", {1.f, 0.96f, 0.9f}, 9.f);
        ledGreen = glow("StudioLedGreen", {0.1f, 1.f, 0.3f}, 3.f);
        ledRed = glow("StudioLedRed", {1.f, 0.08f, 0.04f}, 3.f);
        ledBlue = glow("StudioLedBlue", {0.15f, 0.4f, 1.f}, 4.f);
    }

    void addShell()
    {
        put("Floor", makeFloorPiece(), carpet);
        put("Ceiling",
            wallPiece(-halfWidth, -halfDepth, halfWidth, halfDepth),
            ceiling,
            at({0.f, roomHeight, 0.f}, turnX(90.f)));

        // The back wall leaves out the small high window.
        auto back = merged({wallPiece(-halfWidth, 0.f, windowLeft, roomHeight),
                            wallPiece(windowRight, 0.f, halfWidth, roomHeight),
                            wallPiece(windowLeft, 0.f, windowRight, windowBottom),
                            wallPiece(windowLeft, windowTop, windowRight, roomHeight)});
        put("BackWall", back, wall, at({0.f, 0.f, -halfDepth}));
        put("LeftWall",
            wallPiece(-halfDepth, 0.f, halfDepth, roomHeight),
            paleWall,
            at({-halfWidth, 0.f, 0.f}, turnY(90.f)));
        put("RightWall",
            wallPiece(-halfDepth, 0.f, halfDepth, roomHeight),
            wall,
            at({halfWidth, 0.f, 0.f}, turnY(-90.f)));
        put("FrontWall",
            wallPiece(-halfWidth, 0.f, halfWidth, roomHeight),
            paleWall,
            at({0.f, 0.f, halfDepth}, turnY(180.f)));

        auto skirting = Vector<Primitive> {};
        skirting.add(moved(roundedBox({0.02f, 0.09f, 2.f * halfDepth}, 0.005f, 2),
                           {-halfWidth + 0.01f, 0.045f, 0.f}));
        skirting.add(moved(roundedBox({0.02f, 0.09f, 2.f * halfDepth}, 0.005f, 2),
                           {halfWidth - 0.01f, 0.045f, 0.f}));
        skirting.add(moved(roundedBox({halfWidth - 1.04f, 0.09f, 0.02f}, 0.005f, 2),
                           {(halfWidth + 1.04f) * 0.5f, 0.045f, -halfDepth + 0.01f}));
        put("Skirting", merged(skirting), wall);

        addSmallWindow();
    }

    static Primitive makeFloorPiece()
    {
        return moved(wallPiece(-halfWidth, -halfDepth, halfWidth, halfDepth),
                     {},
                     turnX(-90.f));
    }

    void addSmallWindow()
    {
        auto width = windowRight - windowLeft;
        auto height = windowTop - windowBottom;
        auto centre = Vec3 {(windowLeft + windowRight) * 0.5f,
                            (windowBottom + windowTop) * 0.5f,
                            -halfDepth};
        auto window = group("SmallWindow", at(centre));
        put("Greenery",
            makePanel(width + 0.1f, height + 0.1f),
            screenMaterial(builder, toScreenImage(greeneryPicture(), "Greenery", 1.7f)),
            at({0.f, 0.f, -0.12f}),
            window);
        put("WindowFrame",
            merged({frame({width + 0.08f, height + 0.08f}, 0.05f, 0.06f),
                    moved(roundedBox({0.025f, height, 0.03f}, 0.004f, 2),
                          {0.06f, 0.f, 0.f}),
                    moved(roundedBox({width + 0.14f, 0.025f, 0.09f}, 0.005f, 2),
                          {0.f, -height * 0.5f - 0.05f, 0.03f})}),
            archiveLid,
            at({0.f, 0.f, 0.01f}),
            window);
    }

    // Full-height doors, one of them open on shelves of odds and ends.
    void addCupboards()
    {
        constexpr auto top = 2.42f;
        constexpr auto thickness = 0.022f;
        constexpr auto gap = 0.005f;
        const float seams[] = {-2.6f, -2.35f, -1.77f, -1.2f, -0.62f, -0.16f, cupboardRight};
        auto cupboard = group("Cupboards", at({0.f, 0.f, cupboardFront}));

        auto handles = Vector<Primitive> {};
        auto fixed = Vector<Primitive> {};

        for (int i = 0; i < 6; ++i)
        {
            auto left = seams[i] + gap * 0.5f;
            auto right = seams[i + 1] - gap * 0.5f;
            auto width = right - left;
            auto panel = roundedBox({width, top - 0.1f, thickness}, 0.004f, 2);
            auto height = 0.09f + (top - 0.1f) * 0.5f;
            auto handle = moved(roundedBox({0.012f, 0.13f, 0.02f}, 0.005f, 2),
                                {right - 0.035f, 1.02f, thickness * 0.5f + 0.012f});

            if (i == openDoor)
            {
                parts.cupboardDoor = group("CupboardDoor",
                                           at({left, 0.f, 0.f},
                                              turnY(-options.cupboardDoorAngle)),
                                           cupboard);
                put("OpenDoor",
                    moved(panel, {width * 0.5f, height, 0.f}),
                    door,
                    {},
                    parts.cupboardDoor);
                put("OpenDoorHandle",
                    moved(handle, {-left, 0.f, 0.f}),
                    steel,
                    {},
                    parts.cupboardDoor);
                continue;
            }

            fixed.add(moved(panel, {(left + right) * 0.5f, height, 0.f}));

            if (i > 0)
                handles.add(handle);
        }

        // Plinth, the panel above the doors, and the end at the shelf unit.
        auto width = cupboardRight + halfWidth;
        auto middle = (cupboardRight - halfWidth) * 0.5f;
        fixed.add(moved(roundedBox({width, 0.08f, 0.02f}, 0.003f, 2),
                        {middle, 0.04f, -0.03f}));
        fixed.add(moved(roundedBox({width, roomHeight - top, 0.03f}, 0.003f, 2),
                        {middle, (roomHeight + top) * 0.5f, 0.f}));
        fixed.add(moved(roundedBox({0.02f, roomHeight, 0.42f}, 0.003f, 2),
                        {cupboardRight - 0.01f, roomHeight * 0.5f, -0.21f}));
        put("Doors", merged(fixed), door, {}, cupboard);
        put("DoorHandles", merged(handles), steel, {}, cupboard);

        addOpenShelves(cupboard, seams[openDoor], seams[openDoor + 1], top);
        addLanyard({-1.14f, 1.2f, cupboardFront + 0.022f}, 0.56f, 0);
        addLanyard({-0.33f, 0.92f, cupboardFront + 0.022f}, 0.3f, 1);
    }

    void addOpenShelves(NodeHandle cupboard, float left, float right, float top)
    {
        auto width = right - left;
        auto bay = group("OpenShelves",
                         at({(left + right) * 0.5f, 0.f, -0.2f}),
                         cupboard);
        auto carcass = Vector<Primitive> {};
        const float levels[] = {0.1f, 0.44f, 0.8f, 1.13f, 1.5f, 1.86f, top};

        for (auto level: levels)
            carcass.add(moved(roundedBox({width, 0.022f, 0.36f}, 0.003f, 2),
                              {0.f, level, 0.f}));

        for (auto side: {-1.f, 1.f})
            carcass.add(moved(roundedBox({0.018f, top, 0.38f}, 0.003f, 2),
                              {side * width * 0.5f, top * 0.5f, 0.f}));

        carcass.add(moved(roundedBox({width, top, 0.01f}, 0.002f, 1),
                          {0.f, top * 0.5f, -0.185f}));
        put("BayCarcass", merged(carcass), archiveLid, {}, bay);

        // Folders leaning on the two upper shelves.
        auto folders = Vector<Primitive> {};
        auto seed = 700;

        for (auto level: {1.86f, 1.5f})
            for (auto x = -width * 0.5f + 0.04f; x < width * 0.5f - 0.06f; ++seed)
            {
                auto thickness = scatter(seed, 0.012f, 0.045f);
                auto height = scatter(seed + 50, 0.23f, 0.31f);
                auto lean = scatter(seed + 90, -2.f, 13.f);
                folders.add(tinted(moved(chamferedBox({thickness, height, 0.24f}, 0.002f),
                                         {x + thickness * 0.5f + 0.02f,
                                          level + 0.02f + height * 0.5f,
                                          0.03f},
                                         turnZ(lean)),
                                   folderColour(seed)));
                x += thickness + 0.014f;
            }

        put("Folders", merged(folders), painted, {}, bay);

        put("PatternedBox",
            fitUvs(mapPlanar(roundedBox({0.25f, 0.19f, 0.22f}, 0.004f, 2), {0.f, 0.f, 1.f})),
            printMaterial(builder, "StudioPatternedBox", patternPicture()),
            at({-0.12f, 1.238f, 0.05f}, turnY(6.f)),
            bay);
        put("BlueCloth",
            blob({0.24f, 0.17f, 0.24f},
                 {.boxiness = 0.4f,
                  .top = {0.55f, 0.6f},
                  .detail = 26,
                  .deform = [](const Vec3& p)
                  {
                      auto fold = 0.012f * std::sin(p.x * 75.f + p.y * 30.f)
                                  + 0.009f * std::sin(p.z * 90.f - p.x * 40.f);
                      return Vec3 {p.x + fold * 0.6f, p.y + fold, p.z + fold};
                  }}),
            blueCloth,
            at({0.14f, 1.225f, 0.06f}),
            bay);

        // Small gear: a pedal, a coil of cable, a bottle, a roll of tape.
        put("Pedal",
            merged({roundedBox({0.13f, 0.055f, 0.11f}, 0.008f, 3),
                    moved(frustum(0.013f, 0.011f, 0.022f, {.edge = 0.002f, .segments = 20}),
                          {-0.035f, 0.026f, -0.02f}),
                    moved(frustum(0.013f, 0.011f, 0.022f, {.edge = 0.002f, .segments = 20}),
                          {0.035f, 0.026f, -0.02f})}),
            nickel,
            at({0.06f, 0.845f, 0.09f}, turnY(-14.f)),
            bay);
        put("CableCoil",
            merged({torus(0.07f, 0.009f, {.segments = 40, .around = 10}),
                    moved(torus(0.075f, 0.009f, {.segments = 40, .around = 10}),
                          {0.006f, 0.017f, 0.004f}),
                    moved(torus(0.068f, 0.009f, {.segments = 40, .around = 10}),
                          {-0.006f, 0.034f, 0.f})}),
            rubber,
            at({-0.16f, 0.825f, 0.07f}),
            bay);
        put("TapeRoll",
            tube(0.055f, 0.017f, 0.048f, {.edge = 0.002f}),
            white,
            at({0.2f, 0.815f, 0.1f}),
            bay);

        auto crates = Vector<Primitive> {};
        crates.add(moved(roundedBox({0.48f, 0.24f, 0.3f}, 0.01f, 3), {0.f, 0.575f, 0.f}));
        crates.add(moved(roundedBox({0.44f, 0.22f, 0.3f}, 0.01f, 3), {0.f, 0.225f, 0.f}));
        put("Crates", merged(crates), black, {}, bay);
    }

    static Vec3 folderColour(int seed)
    {
        const Vec3 colours[] = {{0.3f, 0.26f, 0.19f},
                                {0.05f, 0.055f, 0.07f},
                                {0.36f, 0.36f, 0.35f},
                                {0.14f, 0.06f, 0.05f},
                                {0.2f, 0.15f, 0.09f},
                                {0.09f, 0.115f, 0.135f}};
        return colours[static_cast<int>(scatter(seed + 33) * 5.99f)];
    }

    // Two straps close together, a clip, and a black badge.
    void addLanyard(const Vec3& hook, float length, int number)
    {
        auto lanyard = group("Lanyard" + std::to_string(number), at(hook));
        auto straps = Vector<Primitive> {};

        for (auto side: {-1.f, 1.f})
            straps.add(strap({{0.f, 0.f, 0.004f},
                              {side * 0.012f, -length * 0.3f, 0.005f},
                              {side * 0.01f, -length * 0.7f, 0.005f},
                              {0.f, -length, 0.005f}},
                             0.012f,
                             0.0015f,
                             {.samplesPerSpan = 6, .up = {0.f, 0.f, 1.f}}));

        put("Strap", merged(straps), number == 0 ? archive : bag, {}, lanyard);
        put("Hook",
            merged({moved(roundedBox({0.022f, 0.036f, 0.016f}, 0.006f, 3), {}),
                    moved(roundedBox({0.012f, 0.03f, 0.006f}, 0.002f, 2),
                          {0.f, -length - 0.012f, 0.006f})}),
            nickel,
            {},
            lanyard);

        if (badge.index < 0)
            badge = builder.mesh(
                "Badge",
                fitUvs(mapPlanar(roundedBox({0.075f, 0.11f, 0.003f}, 0.0013f, 2),
                                 {0.f, 0.f, 1.f})),
                printMaterial(builder, "StudioBadge", badgePicture(), 0.35f));

        builder.add("BadgeCard",
                    badge,
                    at({0.f, -length - 0.08f, 0.006f}, turnZ(number == 0 ? 2.f : -4.f)),
                    lanyard);
    }

    // Black steel shelving with slotted sides, full of grey archive boxes.
    void addShelfUnit()
    {
        constexpr auto depth = 0.4f;
        auto unit = group("ShelfUnit",
                          at({cupboardRight + 0.02f + unitWidth * 0.5f,
                              0.f,
                              -halfDepth + 0.03f + depth * 0.5f}));
        auto metal = Vector<Primitive> {};
        constexpr auto levels = 4;
        constexpr auto pitch = (unitHeight - 0.06f) / static_cast<float>(levels);

        for (auto side: {-1.f, 1.f})
        {
            auto x = side * (unitWidth * 0.5f - 0.012f);

            for (auto z: {-depth * 0.5f + 0.02f, depth * 0.5f - 0.02f})
                metal.add(moved(roundedBox({0.024f, unitHeight, 0.04f}, 0.003f, 2),
                                {x, unitHeight * 0.5f, z}));

            for (auto y = 0.1f; y < unitHeight; y += 0.075f)
                metal.add(moved(roundedBox({0.012f, 0.042f, depth - 0.06f}, 0.003f, 1),
                                {x, y, 0.f}));
        }

        for (int level = 0; level <= levels; ++level)
            metal.add(moved(roundedBox({unitWidth, 0.022f, depth}, 0.004f, 2),
                            {0.f, 0.045f + pitch * static_cast<float>(level), 0.f}));

        put("Steelwork", merged(metal), steel, {}, unit);

        const std::string labels[] = {"MIDI", "TAPES 2", "M-ROOM", "XV A"};

        for (int level = 0; level < levels; ++level)
        {
            auto y = 0.058f + pitch * static_cast<float>(level);
            auto box = group("ArchiveBox" + std::to_string(level),
                             at({scatter(level + 3, -0.012f, 0.012f),
                                 y,
                                 scatter(level + 8, 0.f, 0.02f)},
                                turnY(scatter(level + 5, -1.5f, 1.5f))),
                             unit);
            addArchiveBox(box, labels[level], level);
        }

        put("OrangeSticker",
            moved(disc(0.026f, 32), {}, turnX(90.f)),
            glow("StudioSticker", {0.5f, 0.12f, 0.02f}, 0.05f),
            at({-0.2f, 0.2f, 0.222f}),
            unit);

        addBust(unit);
    }

    void addArchiveBox(NodeHandle box, const std::string& label, int number)
    {
        constexpr auto width = 0.64f;
        constexpr auto height = 0.325f;
        put("Carton",
            moved(roundedBox({width, height - 0.03f, 0.37f}, 0.006f, 3),
                  {0.f, (height - 0.03f) * 0.5f, 0.f}),
            archive,
            {},
            box);
        put("Lid",
            moved(roundedBox({width + 0.012f, 0.075f, 0.382f}, 0.006f, 3),
                  {0.f, height - 0.0375f, 0.f}),
            archiveLid,
            {},
            box);

        // The label holder: a black pocket with a card in its upper part.
        auto holder = group("LabelHolder", at({0.04f, 0.15f, 0.186f}), box);
        put("Pocket",
            merged({roundedBox({0.13f, 0.12f, 0.006f}, 0.002f, 2),
                    moved(frame({0.13f, 0.12f}, 0.01f, 0.012f, 0.002f), {0.f, 0.f, 0.004f})}),
            black,
            {},
            holder);
        put("Card",
            makePanel(0.108f, 0.052f),
            printMaterial(builder, "StudioLabel" + std::to_string(number), labelPicture(label)),
            at({0.f, 0.022f, 0.0045f}),
            holder);
    }

    // A composer out of nobody's portrait gallery: a heavy brow, a wide jaw and
    // hair standing off in all directions.
    void addBust(NodeHandle unit)
    {
        auto skull = Vector<BlendPart> {
            ball({0.f, 0.05f, 0.f}, {0.105f, 0.042f, 0.062f}),
            limb({0.f, 0.07f, -0.005f}, {0.f, 0.14f, 0.f}, 0.036f, 0.032f).soft(0.03f),
            ball({0.f, 0.19f, 0.f}, {0.05f, 0.062f, 0.058f}).soft(0.012f),
            block({0.f, 0.152f, 0.022f}, {0.066f, 0.04f, 0.052f}, 0.015f).soft(0.02f),
            limb({-0.028f, 0.197f, 0.05f}, {0.028f, 0.197f, 0.05f}, 0.0085f).soft(0.01f),
            limb({0.f, 0.192f, 0.054f}, {0.f, 0.171f, 0.067f}, 0.006f, 0.0095f).soft(0.008f),
            limb({-0.015f, 0.153f, 0.052f}, {0.015f, 0.153f, 0.052f}, 0.0055f).soft(0.006f),
            ball({0.f, 0.135f, 0.045f}, {0.017f, 0.012f, 0.012f}).soft(0.012f)};

        for (auto side: {-1.f, 1.f})
        {
            skull.add(ball({side * 0.021f, 0.184f, 0.06f}, {0.013f, 0.009f, 0.013f})
                          .soft(0.005f)
                          .carved());
            skull.add(ball({side * 0.031f, 0.166f, 0.038f}, {0.015f, 0.014f, 0.014f})
                          .soft(0.012f));
            // The collar, lying close to the chest.
            skull.add(limb({side * 0.044f, 0.09f, 0.006f},
                           {side * 0.014f, 0.045f, 0.056f},
                           0.012f,
                           0.008f)
                          .soft(0.012f));
        }

        // Spread evenly over the head, by the golden angle.
        constexpr auto locks = 92;

        for (int i = 0; i < locks; ++i)
        {
            auto around = 2.39996f * static_cast<float>(i);
            auto height =
                1.f - 1.6f * (static_cast<float>(i) + 0.5f) / static_cast<float>(locks);
            auto out = std::sqrt(1.f - height * height);
            auto direction =
                Vec3 {std::sin(around) * out, height, std::cos(around) * out};

            // Not over the face.
            if (direction.z > 0.35f && direction.y < 0.55f)
                continue;

            // A lock that lies along the head and curls out at its end.
            auto root = Vec3 {direction.x * 0.05f,
                              0.2f + direction.y * 0.058f,
                              direction.z * 0.055f};
            auto along = Vec3 {scatter(i + 5, -0.015f, 0.015f) + direction.x * 0.012f,
                               scatter(i + 9, -0.016f, 0.004f),
                               scatter(i + 13, -0.012f, 0.004f)};
            auto end = root + along + direction * scatter(i + 31, 0.004f, 0.013f);
            skull.add(limb(root, end, 0.0125f, 0.0075f).soft(0.0015f));
        }

        auto bust = group("Bust", at({0.1f, unitHeight + 0.012f, 0.03f}, turnY(-12.f)), unit);
        put("BustBooks",
            merged({tinted(moved(roundedBox({0.3f, 0.034f, 0.22f}, 0.004f, 2),
                                 {0.f, 0.017f, 0.f},
                                 turnY(5.f)),
                           {0.05f, 0.045f, 0.045f}),
                    tinted(moved(roundedBox({0.27f, 0.026f, 0.2f}, 0.004f, 2),
                                 {0.f, 0.047f, 0.f},
                                 turnY(-4.f)),
                           {0.3f, 0.29f, 0.27f})}),
            painted,
            {},
            bust);
        put("BustFigure",
            blend(skull, {.softness = 0.012f, .cell = 0.0042f}),
            use(Materials::mattePlastic(builder, {0.075f, 0.07f, 0.064f})),
            at({0.f, 0.088f, 0.f}, {}, 1.12f),
            bust);
        put("BustFoot",
            lathe({{0.f, 0.f}, {0.062f, 0.f}, {0.062f, 0.012f}, {0.045f, 0.022f},
                   {0.042f, 0.05f}, {0.f, 0.05f}},
                  {.segments = 40, .edge = 0.003f}),
            glossBlack,
            at({0.f, 0.06f, 0.f}),
            bust);
    }

    // Open shelves whose rows of spines catch a little light.
    void addSpineShelves(const std::string& name,
                         const TRS& placement,
                         float width,
                         float height,
                         float depth,
                         int levels,
                         int seed)
    {
        auto shelf = group(name, placement);
        auto wood = Vector<Primitive> {};
        auto spines = Vector<Primitive> {};
        auto pitch = (height - 0.08f) / static_cast<float>(levels);

        for (auto side: {-1.f, 1.f})
            wood.add(moved(roundedBox({0.02f, height, depth}, 0.003f, 2),
                           {side * (width * 0.5f - 0.01f), height * 0.5f, 0.f}));

        wood.add(moved(roundedBox({width, height, 0.008f}, 0.002f, 1),
                       {0.f, height * 0.5f, -depth * 0.5f + 0.004f}));

        for (int level = 0; level <= levels; ++level)
        {
            auto y = 0.06f + pitch * static_cast<float>(level);
            wood.add(moved(roundedBox({width, 0.02f, depth}, 0.003f, 2), {0.f, y, 0.f}));

            if (level == levels)
                break;

            for (auto x = -width * 0.5f + 0.03f; x < width * 0.5f - 0.05f; ++seed)
            {
                auto thickness = scatter(seed, 0.008f, 0.026f);
                auto tall = (pitch - 0.03f) * scatter(seed + 40, 0.72f, 0.94f);

                // Now and then a gap, with the next one leaning into it.
                auto leans = scatter(seed + 170) > 0.95f;
                auto shade = scatter(seed + 210, 0.02f, 0.13f);
                auto colour = scatter(seed + 330) > 0.8f
                                  ? folderColour(seed) * 0.8f
                                  : Vec3 {shade, shade * 1.02f, shade * 1.1f};
                spines.add(tinted(
                    moved(chamferedBox({thickness, tall, depth * 0.72f}, 0.0015f),
                          {x + thickness * 0.5f + (leans ? 0.02f : 0.f),
                           y + 0.012f + tall * 0.5f,
                           depth * 0.08f + scatter(seed + 77, -0.012f, 0.012f)},
                          turnZ(leans ? 7.f : 0.f)),
                    colour));
                x += thickness + (leans ? 0.045f : 0.0015f);
            }
        }

        put("Boards", merged(wood), steel, {}, shelf);
        put("Spines", merged(spines), painted, {}, shelf);
    }

    void addRecords()
    {
        addSpineShelves("RecordsUnderWindow",
                        at({2.03f, 0.f, -halfDepth + 0.16f}),
                        1.08f,
                        1.86f,
                        0.28f,
                        7,
                        1000);
        addSpineShelves("RecordsAtRight",
                        at({halfWidth - 0.16f, 0.f, -1.3f}, turnY(-90.f)),
                        1.4f,
                        1.95f,
                        0.28f,
                        6,
                        3000);

        // On the wall above the shelf unit: a louvred grille, and a picture.
        auto slats = Vector<Primitive> {};
        slats.add(frame({0.44f, 0.54f}, 0.025f, 0.025f));

        for (auto y = -0.23f; y < 0.24f; y += 0.021f)
            slats.add(moved(roundedBox({0.4f, 0.013f, 0.012f}, 0.003f, 1),
                            {0.f, y, 0.f},
                            turnX(-28.f)));

        put("Grille", merged(slats), archiveLid, at({1.13f, 2.18f, -halfDepth + 0.016f}));

        auto picture = group("Picture", at({0.63f, 2.3f, -halfDepth + 0.02f}));
        put("PictureFrame", frame({0.46f, 0.32f}, 0.018f, 0.022f), black, {}, picture);
        put("PicturePrint",
            makePanel(0.43f, 0.29f),
            printMaterial(builder, "StudioPicture", landscapePicture()),
            {},
            picture);

        // A black curtain from the records to the desk.
        auto folds = Vector<Vec2> {};

        for (int i = 0; i <= 44; ++i)
            folds.add({-0.42f + 0.84f * static_cast<float>(i) / 44.f,
                       0.028f * std::sin(static_cast<float>(i) * 0.93f)});

        for (int i = 44; i >= 0; --i)
            folds.add({folds[i].x, folds[i].y - 0.006f});

        put("Curtain",
            moved(extrude(folds, 2.3f), {}, turnX(-90.f)),
            curtain,
            at({halfWidth - 0.07f, 1.2f, -0.14f}, turnY(-90.f)));
        put("CurtainRail",
            pipe({halfWidth - 0.07f, 2.37f, -0.6f}, {halfWidth - 0.07f, 2.37f, 0.32f}, 0.011f),
            nickel);

        addBoomStand();
    }

    static Primitive tripodFoot(float radius, float hub)
    {
        auto legs = Vector<Primitive> {};

        for (int i = 0; i < 3; ++i)
        {
            auto angle = 0.5f + 2.0944f * static_cast<float>(i);
            auto x = std::sin(angle);
            auto z = std::cos(angle);
            legs.add(pipe({0.f, hub, 0.f}, {x * radius, 0.012f, z * radius}, 0.008f));
            legs.add(pipe({0.f, hub * 0.45f, 0.f},
                          {x * radius * 0.5f, hub * 0.52f, z * radius * 0.5f},
                          0.005f));
        }

        legs.add(moved(frustum(0.02f, 0.02f, 0.07f, {.edge = 0.003f, .segments = 24}),
                       {0.f, hub - 0.03f, 0.f}));
        return merged(legs);
    }

    // The chrome stand that leans across the records in the profile shots.
    void addBoomStand()
    {
        auto stand = group("BoomStand", at({1.62f, 0.f, -1.42f}));
        put("BoomChrome",
            merged({tripodFoot(0.34f, 0.42f),
                    pipe({0.f, 0.1f, 0.f}, {0.f, 0.98f, 0.f}, 0.011f),
                    pipe({-0.28f, 0.52f, 0.05f}, {0.25f, 1.86f, -0.05f}, 0.009f)}),
            chrome,
            {},
            stand);
        put("BoomClutch",
            merged({moved(roundedBox({0.045f, 0.055f, 0.045f}, 0.01f, 3), {0.f, 1.f, 0.f}),
                    moved(frustum(0.022f, 0.018f, 0.12f, {.edge = 0.005f}),
                          {-0.29f, 0.42f, 0.055f},
                          turnZ(-21.f))}),
            black,
            {},
            stand);
        put("RedCloth",
            sheet(0.5f,
                  0.42f,
                  [](float x, float z)
                  {
                      auto fall = std::max(0.f, 1.f - 3.4f * std::sqrt(x * x + z * z));
                      return 0.02f + 0.1f * fall + 0.012f * std::sin(x * 42.f + z * 17.f)
                             + 0.01f * std::sin(z * 55.f - x * 13.f);
                  },
                  {.columns = 44, .rows = 40, .thickness = 0.004f}),
            redCloth,
            at({1.12f, 0.012f, -1.05f}, turnY(24.f)));
    }

    // Origin under the middle, on what it stands on; the keys face +Z.
    void addKeyboard(const std::string& name,
                     const KeyboardStyle& style,
                     const TRS& placement,
                     NodeHandle parent = {})
    {
        constexpr auto pitch = 0.0235f;
        constexpr auto keyLength = 0.142f;
        auto whites = style.octaves * 7 + 1;
        auto keysWidth = static_cast<float>(whites) * pitch;
        auto width = keyboardWidth(style.octaves);
        auto bodyDepth = style.depth - keyLength - 0.016f;
        auto front = style.depth * 0.5f;
        auto keysLeft = width * 0.5f - 0.03f - keysWidth;
        auto keyboard = group(name, placement, parent);

        auto shell = Vector<Primitive> {};
        shell.add(moved(roundedBox({width, style.height, bodyDepth}, 0.007f, 3),
                        {0.f, style.height * 0.5f, -front + bodyDepth * 0.5f}));
        shell.add(moved(roundedBox({width, style.height * 0.42f, style.depth - 0.01f},
                                   0.006f,
                                   3),
                        {0.f, style.height * 0.21f, 0.f}));

        // The right end, and the left one with the wheels.
        shell.add(moved(roundedBox({0.028f, style.height * 0.93f, style.depth}, 0.006f, 3),
                        {width * 0.5f - 0.014f, style.height * 0.465f, 0.f}));
        auto wheelBlock = width - 0.03f - keysWidth;
        shell.add(moved(roundedBox({wheelBlock - 0.002f, style.height * 0.93f, style.depth},
                                   0.006f,
                                   3),
                        {-width * 0.5f + wheelBlock * 0.5f, style.height * 0.465f, 0.f}));
        put("Shell", merged(shell), style.shell, {}, keyboard);

        auto ivory = Vector<Primitive> {};
        auto ebony = Vector<Primitive> {};
        auto keyZ = front - 0.01f - keyLength * 0.5f;
        auto keyTop = style.height * 0.86f;
        auto whiteKey = chamferedBox({pitch - 0.0011f, 0.022f, keyLength}, 0.0014f);
        auto blackKey = deformed(chamferedBox({0.0115f, 0.017f, 0.092f}, 0.0018f),
                                 [](const Vec3& p)
                                 {
                                     auto slope = p.y > 0.f && p.z > 0.f ? 0.006f : 0.f;
                                     return Vec3 {p.x * (p.y > 0.f ? 0.82f : 1.f),
                                                  p.y,
                                                  p.z - slope};
                                 });

        for (int i = 0; i < whites; ++i)
        {
            auto x = keysLeft + pitch * (static_cast<float>(i) + 0.5f);
            ivory.add(moved(whiteKey, {x, keyTop - 0.011f, keyZ}));
            auto step = i % 7;

            if (step != 2 && step != 6 && i + 1 < whites)
                ebony.add(moved(blackKey,
                                {x + pitch * 0.5f,
                                 keyTop + 0.003f,
                                 keyZ - keyLength * 0.5f + 0.047f}));
        }

        put("WhiteKeys", merged(ivory), keyWhite, {}, keyboard);
        put("BlackKeys", merged(ebony), keyBlack, {}, keyboard);
        put("Wheels",
            merged({moved(frustum(0.024f, 0.024f, 0.012f, {.edge = 0.002f, .segments = 28}),
                          {-width * 0.5f + 0.035f, style.height * 0.88f, 0.05f},
                          turnZ(90.f)),
                    moved(frustum(0.024f, 0.024f, 0.012f, {.edge = 0.002f, .segments = 28}),
                          {-width * 0.5f + 0.07f, style.height * 0.88f, 0.05f},
                          turnZ(90.f))}),
            rubber,
            {},
            keyboard);

        auto panelDepth = bodyDepth - 0.022f;
        put("Panel",
            makePanel(width - 0.03f, panelDepth),
            style.panel,
            at({0.f, style.height + 0.0006f, -front + bodyDepth * 0.5f}, turnX(-90.f)),
            keyboard);

        if (style.knobs)
        {
            auto knobs = Vector<Primitive> {};
            auto knob = frustum(0.0085f, 0.007f, 0.015f, {.edge = 0.0015f, .segments = 18});

            for (int i = 0; i < 8; ++i)
                knobs.add(moved(knob,
                                {width * (0.05f + 0.045f * static_cast<float>(i)),
                                 style.height,
                                 -front + bodyDepth * 0.78f}));

            put("Knobs", merged(knobs), rubber, {}, keyboard);
        }
    }

    // Two uprights on feet, with an arm on each for every tier.
    void addTierStand(const std::string& name,
                      const TRS& placement,
                      float width,
                      const Vector<float>& heights,
                      float reach)
    {
        auto stand = group(name, placement);
        auto metal = Vector<Primitive> {};
        auto top = heights[heights.size() - 1] + 0.05f;

        for (auto side: {-1.f, 1.f})
        {
            auto x = side * width * 0.5f;
            metal.add(moved(roundedBox({0.04f, top, 0.05f}, 0.006f, 2),
                            {x, top * 0.5f, -reach * 0.5f - 0.03f}));
            metal.add(moved(roundedBox({0.045f, 0.035f, reach + 0.18f}, 0.008f, 3),
                            {x, 0.02f, 0.f}));

            for (auto height: heights)
            {
                metal.add(moved(roundedBox({0.035f, 0.025f, reach + 0.02f}, 0.005f, 2),
                                {x, height - 0.0135f, 0.f}));
                metal.add(moved(roundedBox({0.035f, 0.045f, 0.012f}, 0.004f, 2),
                                {x, height + 0.004f, reach * 0.5f + 0.012f}));
            }
        }

        metal.add(moved(roundedBox({width, 0.035f, 0.03f}, 0.005f, 2),
                        {0.f, 0.3f, -reach * 0.5f - 0.03f}));
        put("Steel", merged(metal), steel, {}, stand);
    }

    // White, silver and red keyboards under a white lamp, in the back left
    // corner, and a black one with a bag on it along the doors.
    void addBackRack()
    {
        auto placement = at({-2.12f, 0.f, -0.92f}, turnY(62.f));
        addTierStand("BackRackStand", placement, 0.8f, {0.56f, 0.84f, 1.12f}, 0.3f);
        auto rack = group("BackRack", placement);
        addKeyboard("WhiteKeyboard",
                    {.depth = 0.33f, .height = 0.1f, .shell = white, .panel = palePanel},
                    at({0.f, 1.12f, 0.f}, turnX(4.f)),
                    rack);
        addKeyboard("RedKeyboard",
                    {.depth = 0.32f, .height = 0.085f, .shell = red, .panel = red},
                    at({0.04f, 0.84f, 0.05f}),
                    rack);
        addKeyboard("LowKeyboard",
                    {.depth = 0.31f, .shell = glossBlack, .panel = darkPanel},
                    at({0.f, 0.56f, 0.02f}),
                    rack);
        put("SilverModule",
            roundedBox({0.42f, 0.07f, 0.16f}, 0.008f, 3),
            silver,
            at({0.18f, 1.265f, -0.1f}, turnX(10.f)),
            rack);
        put("SilverModulePanel",
            makePanel(0.4f, 0.13f),
            palePanel,
            at({0.18f, 1.302f, -0.094f}, turnX(-80.f)),
            rack);

        addLamp();
        addBottle({-1.63f, 0.f, -0.98f});

        addTierStand("LedgeStand", at({-1.75f, 0.f, -1.72f}), 0.6f, {0.76f}, 0.26f);
        addKeyboard("LedgeKeyboard",
                    {.octaves = 4, .shell = glossBlack, .panel = darkPanel},
                    at({-1.75f, 0.76f, -1.72f}));
        put("BlackBag",
            blob({0.46f, 0.24f, 0.2f},
                 {.boxiness = 0.62f, .boxinessAbove = 0.6f, .top = {0.86f, 0.7f}, .detail = 24}),
            bag,
            at({-1.68f, 0.965f, -1.79f}, turnY(5.f)));
        put("BagStraps",
            merged({strap({{-0.12f, 0.1f, 0.05f}, {-0.09f, 0.17f, 0.06f}, {0.09f, 0.17f, 0.06f},
                           {0.12f, 0.1f, 0.05f}},
                          0.025f,
                          0.004f),
                    strap({{-0.1f, 0.05f, 0.112f}, {0.f, 0.055f, 0.12f}, {0.1f, 0.05f, 0.112f}},
                          0.018f,
                          0.003f,
                          {.up = {0.f, 0.f, 1.f}})}),
            rubber,
            at({-1.68f, 0.965f, -1.79f}, turnY(5.f)));
    }

    void addLamp()
    {
        auto lamp = group("Lamp", at({-2.42f, 1.24f, -1.2f}));
        put("LampArm",
            sweep({{0.f, 0.f, 0.f},
                   {0.f, 0.24f, 0.f},
                   {0.03f, 0.42f, 0.02f},
                   {0.13f, 0.47f, 0.08f},
                   {0.2f, 0.42f, 0.13f}},
                  0.008f,
                  {.around = 12}),
            white,
            {},
            lamp);
        auto head = group("LampHead", at({0.21f, 0.4f, 0.14f}, turnZ(28.f)), lamp);
        put("LampShade",
            lathe({{0.024f, 0.05f}, {0.068f, -0.05f}, {0.064f, -0.05f}, {0.02f, 0.046f}},
                  {.segments = 40, .closed = true, .edge = 0.001f}),
            white,
            {},
            head);
        put("LampBulb", makeBulb(), bulb, at({0.f, -0.012f, 0.f}), head);
        put("LampCollar",
            frustum(0.026f, 0.018f, 0.03f, {.edge = 0.003f, .segments = 24}),
            white,
            at({0.f, 0.045f, 0.f}),
            head);
    }

    static Primitive makeBulb()
    {
        return blob({0.044f, 0.05f, 0.044f}, {.detail = 8});
    }

    void addBottle(const Vec3& foot)
    {
        auto table = group("SideTable", at(foot));
        put("TableTop",
            merged({moved(frustum(0.17f, 0.17f, 0.02f, {.edge = 0.004f}), {0.f, 0.6f, 0.f}),
                    moved(frustum(0.016f, 0.016f, 0.6f, {.segments = 20}), {}),
                    moved(frustum(0.13f, 0.1f, 0.02f, {.edge = 0.004f}), {})}),
            steel,
            {},
            table);
        auto bottle = group("Bottle", at({0.02f, 0.62f, 0.02f}), table);
        auto water = Materials::clearGlass(builder);
        water.name = "StudioBottle";
        water.baseColourFactor = {0.62f, 0.76f, 0.85f, 0.45f};
        put("BottleBody",
            lathe({{0.f, 0.f}, {0.031f, 0.f}, {0.033f, 0.02f}, {0.031f, 0.06f}, {0.033f, 0.1f},
                   {0.032f, 0.14f}, {0.014f, 0.175f}, {0.013f, 0.19f}, {0.f, 0.19f}},
                  {.segments = 32, .edge = 0.004f}),
            use(std::move(water)),
            {},
            bottle);
        put("BottleCap",
            frustum(0.016f, 0.015f, 0.018f, {.edge = 0.002f, .segments = 24}),
            use(Materials::glossyPlastic(builder, {0.03f, 0.16f, 0.5f})),
            at({0.f, 0.184f, 0.f}),
            bottle);
        put("Mug",
            lathe({{0.f, 0.f}, {0.038f, 0.f}, {0.04f, 0.09f}, {0.036f, 0.09f}, {0.034f, 0.01f},
                   {0.f, 0.01f}},
                  {.segments = 36, .edge = 0.0015f}),
            black,
            at({-0.08f, 0.62f, 0.04f}),
            table);
    }

    // An old square monitor on a chrome stand, its picture a dull grey-green.
    void addMonitor()
    {
        constexpr auto height = 1.345f;
        auto foot = Vec3 {-0.66f, 0.f, -0.5f};
        auto stand = group("MonitorStand", at(foot));
        put("MonitorPole",
            merged({tripodFoot(0.33f, 0.36f),
                    pipe({0.f, 0.08f, 0.f}, {0.f, height, 0.f}, 0.0125f),
                    moved(makeBall(0.026f), {0.f, height + 0.015f, 0.f})}),
            chrome,
            {},
            stand);
        put("PoleClutch",
            merged({moved(frustum(0.021f, 0.021f, 0.06f, {.edge = 0.004f}), {0.f, 0.72f, 0.f}),
                    moved(roundedBox({0.05f, 0.02f, 0.018f}, 0.005f, 2), {0.035f, 0.75f, 0.f})}),
            black,
            {},
            stand);

        parts.monitor = group("Monitor",
                              at(foot + Vec3 {0.f, height + 0.015f, 0.f},
                                 turnY(97.f) * turnX(-9.f)));
        auto body = Vector<Primitive> {
            moved(frame({0.4f, 0.34f}, 0.027f, 0.045f, 0.006f), {0.f, 0.05f, 0.075f}),
            moved(roundedBox({0.385f, 0.325f, 0.03f}, 0.01f, 3), {0.f, 0.05f, 0.055f}),
            moved(roundedBox({0.25f, 0.2f, 0.035f}, 0.012f, 3), {0.f, 0.05f, 0.03f}),
            moved(frustum(0.03f, 0.03f, 0.03f, {.edge = 0.003f}), {}, turnX(90.f))};

        // Vents across the back.
        for (int i = 0; i < 9; ++i)
            body.add(moved(roundedBox({0.2f, 0.006f, 0.006f}, 0.002f, 1),
                           {0.f, -0.02f + 0.017f * static_cast<float>(i), 0.012f}));

        put("MonitorCase", merged(body), black, {}, parts.monitor);
        put("MonitorScreen",
            makePanel(0.35f, 0.29f),
            screenMaterial(builder, toScreenImage(monitorPicture(), "StudioMonitor", 0.14f)),
            at({0.f, 0.05f, 0.082f}),
            parts.monitor);
        put("MonitorLed",
            moved(makeBall(0.0025f), {}),
            ledGreen,
            at({0.17f, -0.108f, 0.098f}),
            parts.monitor);
    }

    static Primitive makeBall(float radius)
    {
        return blob({radius * 2.f, radius * 2.f, radius * 2.f}, {.detail = 10});
    }

    // Under and around the workstation's place: cables, pedals, a power strip.
    void addWorkstationClutter()
    {
        auto cables = Vector<Primitive> {};
        auto lay = [&](const Vector<Vec3>& path, float radius)
        { cables.add(sweep(path, radius, {.samplesPerSpan = 8, .around = 8})); };

        // Down from the workstation's back, then away over the carpet.
        lay({{-0.42f, 1.09f, -0.35f}, {-0.5f, 0.8f, -0.3f}, {-0.47f, 0.35f, -0.26f},
             {-0.52f, 0.05f, -0.2f}, {-0.4f, 0.008f, 0.05f}, {-0.05f, 0.008f, 0.12f},
             {0.25f, 0.008f, -0.05f}},
            0.0045f);
        lay({{-0.42f, 1.08f, -0.6f}, {-0.56f, 0.7f, -0.62f}, {-0.6f, 0.2f, -0.7f},
             {-0.9f, 0.008f, -0.8f}, {-1.3f, 0.008f, -0.6f}, {-1.8f, 0.008f, -0.75f}},
            0.004f);
        lay({{-0.42f, 1.08f, -0.9f}, {-0.52f, 0.6f, -1.f}, {-0.45f, 0.1f, -1.2f},
             {-0.2f, 0.008f, -1.5f}, {0.05f, 0.008f, -1.42f}, {0.3f, 0.008f, -1.6f}},
            0.005f);
        lay({{-0.64f, 1.27f, -0.52f}, {-0.72f, 0.9f, -0.44f}, {-0.66f, 0.4f, -0.4f},
             {-0.75f, 0.03f, -0.32f}, {-1.05f, 0.008f, -0.15f}, {-1.6f, 0.008f, 0.f},
             {-2.2f, 0.008f, 0.1f}},
            0.0035f);
        lay({{0.9f, 0.008f, -1.5f}, {0.6f, 0.008f, -1.3f}, {0.35f, 0.008f, -1.45f},
             {0.1f, 0.008f, -1.2f}, {-0.1f, 0.008f, -0.9f}},
            0.004f);
        lay({{1.6f, 0.008f, 1.7f}, {1.3f, 0.008f, 1.9f}, {0.9f, 0.008f, 1.75f},
             {0.5f, 0.008f, 1.95f}, {0.1f, 0.1f, 2.2f}},
            0.004f);
        put("Cables", merged(cables), rubber);

        auto pale = Vector<Primitive> {
            sweep({{-0.4f, 1.09f, -0.2f}, {-0.53f, 0.82f, -0.18f}, {-0.5f, 0.3f, -0.1f},
                   {-0.42f, 0.01f, 0.1f}, {-0.2f, 0.007f, 0.28f}, {0.1f, 0.007f, 0.2f}},
                  0.003f,
                  {.around = 8}),
            sweep({{1.72f, 0.72f, 1.15f}, {1.6f, 0.765f, 1.05f}, {1.5f, 0.68f, 1.08f},
                   {1.45f, 0.5f, 1.12f}},
                  0.002f,
                  {.around = 8})};
        put("PaleCables", merged(pale), white);

        auto strip = group("PowerStrip", at({0.2f, 0.f, 0.12f}, turnY(9.f)));
        put("StripCase",
            moved(roundedBox({0.36f, 0.035f, 0.055f}, 0.006f, 3), {0.f, 0.02f, 0.f}),
            white,
            {},
            strip);

        auto plugs = Vector<Primitive> {};

        for (int i = 0; i < 4; ++i)
            plugs.add(moved(roundedBox({0.034f, 0.045f, 0.036f}, 0.006f, 2),
                            {-0.12f + 0.07f * static_cast<float>(i), 0.055f, 0.f}));

        put("Plugs", merged(plugs), black, {}, strip);
        put("StripLed", makeBall(0.004f), ledRed, at({0.155f, 0.038f, 0.f}), strip);

        // Two foot pedals under the player's feet.
        for (int i = 0; i < 2; ++i)
        {
            auto pedal = group("FootPedal" + std::to_string(i),
                               at({0.05f, 0.f, -0.85f + 0.22f * static_cast<float>(i)},
                                  turnY(90.f)));
            put("PedalBase",
                moved(roundedBox({0.09f, 0.022f, 0.22f}, 0.006f, 3), {0.f, 0.012f, 0.f}),
                steel,
                {},
                pedal);
            put("PedalPlate",
                moved(roundedBox({0.07f, 0.012f, 0.15f}, 0.004f, 3),
                      {0.f, 0.045f, 0.03f},
                      turnX(9.f)),
                chrome,
                {},
                pedal);
        }

        put("TealBag",
            blob({0.32f, 0.34f, 0.17f},
                 {.boxiness = 0.5f,
                  .boxinessAbove = 0.55f,
                  .top = {0.7f, 0.5f},
                  .lean = {0.02f, 0.f, -0.03f}}),
            use(Materials::wovenFabric(builder, {.colour = {0.012f, 0.065f, 0.09f}})),
            at({0.08f, 0.165f, -1.78f}, turnY(-10.f)));
        put("TealBagHandle",
            strap({{-0.06f, 0.13f, 0.02f}, {-0.05f, 0.24f, 0.02f}, {0.05f, 0.24f, 0.02f},
                   {0.06f, 0.13f, 0.02f}},
                  0.022f,
                  0.004f),
            bag,
            at({0.08f, 0.165f, -1.78f}, turnY(-10.f)));
    }

    // Against the right wall: the desk with the white computer keyboard, and
    // the black keyboard with the spiral-bound book along its edge.
    void addDesk()
    {
        auto desk = group("Desk", at({2.22f, 0.f, 1.12f}));
        auto stone = Canvas {marblePicture()};
        put("DeskTop",
            scaledUvs(roundedBox({0.7f, 0.035f, 1.56f}, 0.007f, 3), {1.2f, 1.2f}),
            use(marbleMaterial(stone)),
            at({0.f, 0.7f, 0.f}),
            desk);
        auto legs = Vector<Primitive> {};

        for (auto side: {-1.f, 1.f})
        {
            legs.add(moved(roundedBox({0.6f, 0.05f, 0.05f}, 0.006f, 2),
                           {0.f, 0.03f, side * 0.7f}));
            legs.add(moved(roundedBox({0.05f, 0.66f, 0.05f}, 0.006f, 2),
                           {0.2f, 0.35f, side * 0.7f}));
        }

        legs.add(moved(roundedBox({0.02f, 0.3f, 1.36f}, 0.004f, 2), {0.21f, 0.5f, 0.f}));
        put("DeskLegs", merged(legs), steel, {}, desk);

        addComputerKeyboard(desk);

        put("FlatCase",
            roundedBox({0.25f, 0.026f, 0.36f}, 0.009f, 4),
            silver,
            at({-0.16f, 0.731f, 0.26f}, turnY(4.f)),
            desk);
        put("Paper",
            makePanel(0.21f, 0.297f),
            notes,
            at({-0.19f, 0.7186f, 0.6f}, turnY(-98.f) * turnX(-90.f)),
            desk);
        put("PaperBelow",
            makePanel(0.21f, 0.297f),
            music,
            at({-0.16f, 0.7181f, 0.5f}, turnY(-75.f) * turnX(-90.f)),
            desk);
        put("Pencil",
            pipe({-0.22f, 0.7225f, 0.5f}, {-0.15f, 0.7225f, 0.64f}, 0.0035f),
            use(Materials::glossyPlastic(builder, {0.5f, 0.24f, 0.03f})),
            {},
            desk);

        addSpeakers(desk);

        auto placement = at({deskKeyboardX, 0.f, 1.1f}, turnY(-90.f));
        addTierStand("DeskKeyboardStand", placement, 0.84f, {deskKeyboardY}, 0.25f);
        addKeyboard("DeskKeyboard",
                    {.depth = 0.28f, .height = 0.075f, .shell = black, .panel = darkPanel},
                    at({deskKeyboardX, deskKeyboardY, 1.1f}, turnY(-90.f)));
        addSpiralBook();

        // The black module that stands at the far end of the keyboard.
        auto module = group("SynthModule",
                            at({2.08f, 0.76f, 2.03f}, turnY(200.f) * turnX(-52.f)));
        put("ModuleCase", roundedBox({0.48f, 0.27f, 0.09f}, 0.008f, 3), black, {}, module);
        put("ModulePanel",
            makePanel(0.46f, 0.12f),
            darkPanel,
            at({0.f, 0.06f, 0.0456f}),
            module);
        auto knobs = Vector<Primitive> {};

        for (int i = 0; i < 20; ++i)
            knobs.add(moved(frustum(0.012f, 0.0095f, 0.017f, {.edge = 0.002f, .segments = 20}),
                            {-0.2f + 0.0445f * static_cast<float>(i % 10),
                             i < 10 ? -0.035f : -0.085f,
                             0.045f},
                            turnX(90.f)));

        put("ModuleKnobs", merged(knobs), rubber, {}, module);
        put("ModuleLed", makeBall(0.004f), ledRed, at({0.215f, 0.1f, 0.047f}), module);

        parts.seat = addSeat("Seat", {seatX, 0.f, seatZ}, -90.f);
    }

    EACPModels::Material marbleMaterial(const Canvas& stone)
    {
        auto material = EACPModels::Material {};
        material.name = "StudioMarble";
        material.baseColourTexture = builder.texture(toImage(stone, "StudioMarble"), true);
        material.metallicFactor = 0.f;
        material.roughnessFactor = 0.28f;
        return material;
    }

    void addComputerKeyboard(NodeHandle desk)
    {
        auto keyboard = group("ComputerKeyboard",
                              at({-0.262f, 0.7185f, -0.19f}, turnY(-87.f)),
                              desk);
        put("KeyboardBase",
            moved(roundedBox({0.45f, 0.016f, 0.145f}, 0.006f, 3), {0.f, 0.009f, 0.f}),
            white,
            {},
            keyboard);
        auto caps = Vector<Primitive> {};

        for (int row = 0; row < 6; ++row)
            for (int column = 0; column < 22; ++column)
            {
                // Gaps before the arrows and the number pad, and a space bar.
                if (row == 5 && column > 2 && column < 9)
                    continue;

                auto shift = column > 17 ? 0.014f : column > 14 ? 0.007f : 0.f;
                caps.add(moved(chamferedBox({0.0168f, 0.008f, 0.0185f}, 0.0018f),
                               {-0.213f + 0.0191f * static_cast<float>(column) + shift,
                                0.019f,
                                -0.055f + 0.0218f * static_cast<float>(row)}));
            }

        caps.add(moved(chamferedBox({0.112f, 0.008f, 0.0185f}, 0.0018f),
                       {-0.108f, 0.019f, 0.054f}));
        put("KeyCaps", merged(caps), keyWhite, {}, keyboard);
    }

    void addSpeakers(NodeHandle desk)
    {
        for (int i = 0; i < 2; ++i)
        {
            auto speaker = group("Speaker" + std::to_string(i),
                                 at({0.22f, 0.718f, i == 0 ? -0.6f : 0.02f},
                                    turnY(i == 0 ? -72.f : -100.f)),
                                 desk);
            put("SpeakerCase",
                moved(roundedBox({0.17f, 0.27f, 0.18f}, 0.012f, 3), {0.f, 0.135f, 0.f}),
                black,
                {},
                speaker);
            put("SpeakerCone",
                lathe({{0.063f, 0.f}, {0.063f, 0.006f}, {0.054f, 0.008f}, {0.022f, -0.012f},
                       {0.018f, -0.004f}, {0.f, 0.002f}},
                      {.segments = 48}),
                pads,
                at({0.f, 0.095f, 0.0905f}, turnX(90.f)),
                speaker);
            put("SpeakerDome",
                lathe({{0.024f, 0.f}, {0.022f, 0.005f}, {0.012f, 0.004f}, {0.f, 0.009f}},
                      {.segments = 36}),
                nickel,
                at({0.f, 0.21f, 0.0905f}, turnX(90.f)),
                speaker);
            put("SpeakerLed",
                makeBall(0.0025f),
                ledBlue,
                at({0.06f, 0.02f, 0.0905f}),
                speaker);
        }
    }

    // Open on the far end of the desk keyboard, its wire towards the player.
    void addSpiralBook()
    {
        auto book = group("SpiralBook",
                          at({deskKeyboardX + 0.02f, deskKeyboardY + 0.084f, 1.62f},
                             turnY(172.f) * turnX(3.f)));
        put("BookPages",
            roundedBox({0.3f, 0.01f, 0.22f}, 0.002f, 2),
            keyWhite,
            {},
            book);
        put("BookPage",
            makePanel(0.29f, 0.21f),
            music,
            at({0.f, 0.0054f, 0.f}, turnX(-90.f)),
            book);
        auto wire = Vector<Primitive> {};

        for (int i = 0; i < 26; ++i)
            wire.add(moved(torus(0.0085f, 0.0009f, {.segments = 16, .around = 6}),
                           {-0.142f + 0.0114f * static_cast<float>(i), 0.004f, 0.112f},
                           turnZ(90.f)));

        put("BookWire", merged(wire), nickel, {}, book);
    }

    // The top of the cushion is 0.42 m high.
    NodeHandle addSeat(const std::string& name, const Vec3& foot, float facing)
    {
        auto seat = group(name, at(foot, turnY(facing)));
        put("Cushion",
            moved(lathe({{0.f, 0.36f}, {0.17f, 0.36f}, {0.185f, 0.39f}, {0.17f, 0.415f},
                         {0.f, 0.42f}},
                        {.segments = 48, .edge = 0.008f}),
                  {}),
            use(Materials::leather(builder, {.colour = {0.02f, 0.02f, 0.022f}})),
            {},
            seat);
        auto metal = Vector<Primitive> {
            moved(frustum(0.024f, 0.024f, 0.3f, {.segments = 24}), {0.f, 0.06f, 0.f})};

        for (int i = 0; i < 5; ++i)
        {
            auto angle = 1.2566f * static_cast<float>(i);
            metal.add(pipe({0.f, 0.075f, 0.f},
                           {0.22f * std::sin(angle), 0.045f, 0.22f * std::cos(angle)},
                           0.012f));
            metal.add(moved(makeBall(0.022f),
                            {0.22f * std::sin(angle), 0.022f, 0.22f * std::cos(angle)}));
        }

        put("SeatStand", merged(metal), steel, {}, seat);
        return seat;
    }

    // Seen when he sits with the tablet: a wide pale frame around dark glass,
    // and three keyboards one above the other.
    void addFrontWall()
    {
        auto window = group("DarkWindow", at({1.82f, 1.42f, halfDepth - 0.02f}, turnY(180.f)));
        put("DarkWindowFrame",
            merged({frame({1.3f, 1.f}, 0.075f, 0.05f, 0.006f),
                    moved(frame({1.17f, 0.87f}, 0.02f, 0.075f, 0.004f), {0.f, 0.f, 0.01f}),
                    moved(roundedBox({1.4f, 0.03f, 0.14f}, 0.006f, 3), {0.f, -0.515f, 0.05f})}),
            archive,
            {},
            window);
        put("DarkWindowGlass",
            makePanel(1.15f, 0.85f),
            use(Materials::screenGlass(builder)),
            at({0.f, 0.f, 0.005f}),
            window);

        // The lamp in the next room, a soft shape in the glass.
        auto light = Canvas {256, 256};
        light.clear(hex(0x05060a));
        light.fillEllipse({70, 110, 130, 60}, hex(0xffe9c8));
        light.fillEllipse({150, 80, 50, 70}, hex(0xc8a070));
        light.blur(9.f);
        put("LampBehindGlass",
            makePanel(0.2f, 0.2f),
            screenMaterial(builder, toScreenImage(light, "StudioFarLamp", 0.5f)),
            at({0.2f, -0.13f, 0.0065f}),
            window);

        auto placement = at({0.42f, 0.f, 2.13f}, turnY(180.f));
        addTierStand("FrontRackStand", placement, 0.86f, {0.6f, 0.86f, 1.12f}, 0.28f);
        auto rack = group("FrontRack", placement);
        addKeyboard("FrontRackLow",
                    {.depth = 0.32f, .shell = black, .panel = darkPanel},
                    at({0.f, 0.6f, 0.05f}),
                    rack);
        addKeyboard("FrontRackMiddle",
                    {.depth = 0.3f, .height = 0.08f, .shell = silver, .panel = palePanel},
                    at({0.03f, 0.86f, 0.f}),
                    rack);
        addKeyboard("FrontRackTop",
                    {.depth = 0.28f, .height = 0.075f, .shell = glossBlack, .panel = darkPanel},
                    at({0.f, 1.12f, -0.02f}),
                    rack);
        addHeadphones(rack);

        // On the floor under the tiers, a low rack with a few boxes.
        put("LowGear",
            merged({moved(roundedBox({0.44f, 0.09f, 0.26f}, 0.006f, 3), {-0.12f, 0.1f, 0.f}),
                    moved(roundedBox({0.4f, 0.05f, 0.24f}, 0.006f, 3), {-0.1f, 0.172f, 0.01f}),
                    moved(roundedBox({0.2f, 0.13f, 0.2f}, 0.01f, 3), {0.26f, 0.12f, 0.f})}),
            black,
            {},
            rack);
        put("LowGearLed", makeBall(0.0035f), ledBlue, at({-0.27f, 0.1f, 0.132f}), rack);
    }

    void addHeadphones(NodeHandle rack)
    {
        auto phones = group("Headphones",
                            at({-0.24f, 0.74f, 0.12f}, turnY(20.f) * turnX(-78.f)),
                            rack);
        put("Band",
            merged({moved(torus(0.085f, 0.006f, {.sweepDegrees = 200.f, .startDegrees = 80.f, .segments = 40, .around = 10}),
                          {},
                          turnX(90.f)),
                    moved(torus(0.078f, 0.004f, {.sweepDegrees = 200.f, .startDegrees = 80.f, .segments = 40, .around = 10}),
                          {},
                          turnX(90.f))}),
            black,
            {},
            phones);
        auto cups = Vector<Primitive> {};
        auto cushions = Vector<Primitive> {};

        for (auto side: {-1.f, 1.f})
        {
            cups.add(moved(frustum(0.048f, 0.04f, 0.026f, {.edge = 0.006f, .segments = 36}),
                           {side * 0.078f, -0.03f, 0.f},
                           turnZ(side * -90.f)));
            cushions.add(moved(torus(0.034f, 0.013f, {.segments = 36, .around = 14}),
                               {side * 0.068f, -0.03f, 0.f},
                               turnZ(90.f)));
        }

        put("EarCups", merged(cups), glossBlack, {}, phones);
        put("EarCushions", merged(cushions), pads, {}, phones);
    }

    // Nineteen-inch gear along the left wall, facing the room.
    void addEquipmentRack()
    {
        auto rack = group("EquipmentRack", at({-2.32f, 0.f, 0.12f}, turnY(90.f)));
        auto metal = Vector<Primitive> {
            moved(roundedBox({0.56f, 0.03f, 0.46f}, 0.006f, 2), {0.f, 0.05f, 0.f}),
            moved(roundedBox({0.56f, 0.03f, 0.46f}, 0.006f, 2), {0.f, 1.08f, 0.f})};

        for (auto side: {-1.f, 1.f})
        {
            metal.add(moved(roundedBox({0.025f, 1.06f, 0.46f}, 0.005f, 2),
                            {side * 0.267f, 0.56f, 0.f}));
            metal.add(moved(roundedBox({0.02f, 1.f, 0.012f}, 0.002f, 1),
                            {side * 0.241f, 0.56f, 0.216f}));
        }

        put("RackCase", merged(metal), steel, {}, rack);

        auto darkUnits = Vector<Primitive> {};
        auto silverUnits = Vector<Primitive> {};
        auto knobs = Vector<Primitive> {};
        auto screws = Vector<Primitive> {};
        auto greens = Vector<Primitive> {};
        auto reds = Vector<Primitive> {};
        auto y = 0.075f;

        for (int i = 0; y < 0.98f; ++i)
        {
            auto units = scatter(i + 60) > 0.55f ? 2.f : 1.f;
            auto height = 0.0445f * units;
            auto middle = y + height * 0.5f;
            auto plate = moved(roundedBox({0.482f, height - 0.002f, 0.3f}, 0.002f, 2),
                               {0.f, middle, 0.078f});
            (scatter(i + 91) > 0.72f ? silverUnits : darkUnits).add(plate);

            for (auto side: {-1.f, 1.f})
                screws.add(moved(frustum(0.0045f, 0.004f, 0.003f, {.segments = 12}),
                                 {side * 0.23f, middle, 0.228f},
                                 turnX(90.f)));

            auto count = 2 + static_cast<int>(scatter(i + 17) * 7.f);

            for (int k = 0; k < count; ++k)
                knobs.add(moved(frustum(0.009f * std::sqrt(units), 0.008f, 0.014f,
                                        {.edge = 0.0015f, .segments = 18}),
                                {-0.17f + 0.036f * static_cast<float>(k), middle, 0.227f},
                                turnX(90.f)));

            for (int k = 0; k < 6; ++k)
                if (scatter(i * 7 + k) > 0.45f)
                    (k > 4 ? reds : greens)
                        .add(moved(roundedBox({0.005f, 0.0035f, 0.002f}, 0.0008f, 1),
                                   {0.12f + 0.012f * static_cast<float>(k), middle, 0.2285f}));

            y += height;
        }

        put("RackUnits", merged(darkUnits), black, {}, rack);

        if (!silverUnits.empty())
            put("RackSilverUnits", merged(silverUnits), aluminium, {}, rack);

        put("RackKnobs", merged(knobs), rubber, {}, rack);
        put("RackScrews", merged(screws), nickel, {}, rack);

        if (!greens.empty())
            put("RackGreenLeds", merged(greens), ledGreen, {}, rack);

        if (!reds.empty())
            put("RackRedLeds", merged(reds), ledRed, {}, rack);
    }

    // Only what stands around the synth, which is a prop of its own.
    void addSynthCorner()
    {
        parts.synthStool = addSeat("SynthStool", {-1.12f, 0.f, 1.2f}, -90.f);

        // A flight case and a pile of papers in the corner beyond it.
        auto chest = group("FlightCase", at({-2.1f, 0.f, 2.17f}, turnY(90.f)));
        put("CasePanels",
            moved(roundedBox({0.4f, 0.46f, 0.7f}, 0.006f, 3), {0.f, 0.25f, 0.f}),
            black,
            {},
            chest);
        auto edges = Vector<Primitive> {};

        for (auto x: {-0.2f, 0.2f})
            for (auto z: {-0.35f, 0.35f})
                edges.add(moved(roundedBox({0.028f, 0.47f, 0.028f}, 0.003f, 2),
                                {x, 0.25f, z}));

        for (auto height: {0.022f, 0.34f, 0.478f})
            for (auto z: {-0.35f, 0.35f})
                edges.add(moved(roundedBox({0.41f, 0.024f, 0.024f}, 0.003f, 2),
                                {0.f, height, z}));

        for (auto height: {0.022f, 0.34f, 0.478f})
            for (auto x: {-0.2f, 0.2f})
                edges.add(moved(roundedBox({0.024f, 0.024f, 0.71f}, 0.003f, 2),
                                {x, height, 0.f}));

        put("CaseEdges", merged(edges), aluminium, {}, chest);
    }

    void addLight(const std::string& name,
                  const Vec3& colour,
                  float intensity,
                  const Vec3& from,
                  const Vec3& target,
                  float inner,
                  float outer,
                  float size)
    {
        if (intensity > 0.f)
            builder.spot({.name = name, .colour = colour, .intensity = intensity, .size = size},
                         from,
                         target,
                         inner,
                         outer,
                         parts.root);
    }

    void addFill(const std::string& name,
                 const Vec3& colour,
                 float intensity,
                 const Vec3& from,
                 const Vec3& target,
                 const Vec2& size)
    {
        if (intensity > 0.f)
            builder.rect({.name = name,
                          .colour = colour,
                          .intensity = intensity,
                          .castsShadows = false},
                         from,
                         target,
                         size,
                         parts.root);
    }

    void addLights()
    {
        const auto& light = options.lighting;

        // One key for each place he plays at. The workstation's comes from in
        // front of him, on the camera's side; the rack's is the white lamp.
        addLight("WorkstationKey", {1.f, 0.97f, 0.93f}, 34.f * light.workstation,
                 light.workstationKeyFrom, {-0.15f, 1.05f, -0.95f}, 24.f, 58.f, 0.12f);
        addLight("RackLamp", {1.f, 0.97f, 0.92f}, 6.f * light.rack,
                 {-2.2f, 1.6f, -1.02f}, {-2.02f, 0.9f, -0.85f}, 40.f, 72.f, 0.06f);
        addLight("DeskKey", {1.f, 0.94f, 0.86f}, 16.f * light.desk,
                 {1.75f, 2.45f, 0.55f}, {1.45f, 0.6f, 1.4f}, 20.f, 42.f, 0.1f);
        addLight("SynthKey", {1.f, 0.88f, 0.74f}, 16.f * light.synth,
                 {-0.75f, 2.4f, 2.05f}, {-1.75f, 0.85f, 1.15f}, 4.f, 36.f, 0.1f);

        // Cool light with no shadows, for the edges of black things.
        addFill("BackRim", {0.88f, 0.94f, 1.f},1.6f * light.fill,
                {2.3f, 2.3f, -1.9f}, {0.f, 0.8f, 0.f}, {0.5f, 0.4f});
        addFill("RoomFill", {1.f, 0.96f, 0.92f}, 1.4f * light.fill,
                {0.f, 2.55f, 0.2f}, {0.f, 0.f, 0.f}, {2.4f, 2.4f});
        addFill("MonitorGlow", {0.8f, 0.95f, 0.95f}, 0.12f * light.fill,
                {-0.55f, 1.2f, -0.46f}, {0.4f, 1.05f, -0.1f}, {0.35f, 0.29f});

        if (options.dimEnvironment)
            builder.setEnvironment({}, 0.05f);
    }

    StudioAnchor anchor(const std::string& name, const Vec3& position, float facing)
    {
        return {group(name, at(position, turnY(facing))), position, facing};
    }

    void addAnchors()
    {
        parts.workstationZone = anchor("ZoneWorkstation", {0.4f, 0.f, -0.75f}, -90.f);
        parts.workstationKneelZone =
            anchor("ZoneWorkstationKneel", {0.48f, 0.f, -0.75f}, -90.f);
        parts.floorZone = anchor("ZoneFloor", {seatX, 0.42f, seatZ}, 180.f);
        parts.deskZone = anchor("ZoneDesk", {seatX, 0.42f, seatZ}, 90.f);
        parts.synthZone = anchor("ZoneSynth", {-1.12f, 0.42f, 1.2f}, -90.f);
        parts.carpetZone = anchor("ZoneCarpet", {0.75f, 0.f, -0.45f}, 25.f);

        parts.workstation = anchor("PlaceWorkstation", {-0.22f, 0.f, -0.75f}, 90.f);
        parts.synth = anchor("PlaceSynth", {-1.9f, 0.f, 1.2f}, 90.f);
        parts.tabletOnWorkstation = anchor("PlaceTabletOnWorkstation", {-0.26f, 1.17f, -0.31f}, 90.f);
        parts.tabletOnLap = anchor("PlaceTabletOnLap", {seatX, 0.6f, seatZ - 0.3f}, 0.f);
        parts.tabletOnSynthKeys = anchor("PlaceTabletOnSynthKeys", {-1.72f, 0.82f, 1.2f}, 90.f);
        parts.tabletOnDeskKeys = anchor(
            "PlaceTabletOnDeskKeys",
            {deskKeyboardX - 0.03f, deskKeyboardY + 0.085f, 0.9f},
            -90.f);
    }

    static constexpr auto openDoor = 3;
    static constexpr auto windowLeft = 1.8f;
    static constexpr auto windowRight = 2.42f;
    static constexpr auto windowBottom = 1.99f;
    static constexpr auto windowTop = 2.42f;
    static constexpr auto deskKeyboardX = 1.71f;
    static constexpr auto deskKeyboardY = 0.62f;
    static constexpr auto seatX = 1.08f;
    static constexpr auto seatZ = 1.22f;

    StageBuilder& builder;
    const JordanStudioOptions& options;
    JordanStudioParts parts;
    MeshHandle badge;

    MaterialHandle wall, paleWall, door, ceiling, carpet, archive, archiveLid;
    MaterialHandle steel, black, glossBlack, white, silver, red, keyWhite, keyBlack;
    MaterialHandle rubber, chrome, nickel, aluminium, painted, bag, curtain;
    MaterialHandle redCloth, blueCloth, pads, darkPanel, palePanel, music, notes;
    MaterialHandle bulb, ledGreen, ledRed, ledBlue;
};
} // namespace

JordanStudioParts addJordanStudio(StageBuilder& builder,
                                  const JordanStudioOptions& options)
{
    return Studio {builder, options}.build();
}
} // namespace Avenger::Sets
