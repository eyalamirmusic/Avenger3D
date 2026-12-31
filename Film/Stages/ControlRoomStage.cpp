#include "Film/Stages/ControlRoomStage.h"

#include "Film/Kit/Canvas/Canvas.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"
#include "Film/Stages/ControlRoomCast.h"

#include <EACPModels/Scene/SceneBuilding.h>

#include <cmath>
#include <stdexcept>
#include <utility>

namespace Avenger
{
namespace
{
using EACPModels::Vector;
using Sets::controlRoomPoint;

constexpr auto towardsSofaWall = -90.f;
constexpr auto towardsWindowWall = 90.f;
constexpr auto towardsPiano = 180.f;
constexpr auto towardsEntrance = 0.f;

constexpr auto sofaSeatHeight = 0.42f;

ControlRoomStage& parts()
{
    static auto handles = ControlRoomStage {};
    return handles;
}

// In the bible's coordinates, turned to face `yaw`.
TRS on(float x, float y, float z, float yaw = 0.f)
{
    return at(controlRoomPoint(x, y, z), turnY(yaw));
}

Vec3 placed(const TRS& placement, const Vec3& point)
{
    return placement.translation + placement.rotation * point;
}

// Where the player of a keyboard stands, facing as it does.
TRS playerOf(const TRS& keyboard, float distance)
{
    return at(placed(keyboard, {0.f, 0.f, -distance}), keyboard.rotation);
}

// Upright on its end pin, the front to the room, the neck against the edge of
// the sofa's seat. `below` is from the instrument's origin to its lower end.
TRS leaningOnSofa(float z, float below)
{
    constexpr auto lean = 23.f;
    auto turn = turnY(towardsWindowWall) * turnX(-lean);
    auto up = turn * Vec3 {0.f, 1.f, 0.f};
    return at(controlRoomPoint(1.13f, 0.006f, z) + up * below, turn * turnZ(90.f));
}

ControlRoomPlaces makePlaces()
{
    auto p = ControlRoomPlaces {};
    p.keyboard = {on(1.5f, 0.f, 3.f, 62.f), on(1.7f, 0.f, 3.15f, towardsEntrance), on(2.6f, 0.f, 2.5f, -15.f)};

    for (std::size_t i = 0; i < p.keyboard.size(); ++i)
        p.keyboardPlayer[i] = playerOf(p.keyboard[i], 0.45f);

    p.benchAtPiano = on(1.1f, 0.f, 3.75f, towardsPiano);
    p.benchAtKeyboard = playerOf(p.keyboard[0], 0.52f);
    p.benchAtSofaFront = on(1.1f, 0.f, 3.1f, towardsWindowWall);
    p.stoolParked = on(1.05f, 0.f, 0.26f, towardsPiano);
    p.stoolAtShelf = on(2.9f, 0.f, 1.1f, towardsSofaWall);
    p.chairAtDesk = on(2.3f, 0.f, 3.35f, towardsWindowWall);
    p.chairAtKeyboard = playerOf(p.keyboard[0], 0.55f);
    p.chairByPiano = on(1.02f, 0.f, 3.2f, 100.f);
    p.ampParked = on(1.7f, 0.f, 0.2f, towardsPiano);
    p.ampAtShelf = on(2.5f, 0.f, 1.6f, towardsSofaWall);
    p.ampBySofa = on(0.62f, 0.f, 1.32f, towardsWindowWall);
    p.redPedal = on(1.55f, 0.f, 2.3f, towardsSofaWall);
    p.bluePedal = on(1.55f, 0.f, 2.02f, towardsSofaWall - 6.f);

    p.redBrownGuitarAtRest = leaningOnSofa(3.3f, 0.262f);
    p.bassAtRest = leaningOnSofa(1.8f, 0.25f);
    p.sunburstGuitarAtRest =
        at(controlRoomPoint(0.7f, sofaSeatHeight + 0.028f, 2.3f), turnY(towardsWindowWall) * turnX(-90.f));
    p.pickAtRest = at(controlRoomPoint(0.76f, sofaSeatHeight + 0.004f, 2.05f), turnX(-90.f));
    return p;
}

// ---- What the set left out: the things on the sofa

// Builds in a space of the sofa's own: on its seat, x along it from the middle
// towards the piano, +Z into the room. The backrest begins at z = -0.2.
class SofaThings
{
public:
    explicit SofaThings(StageBuilder& builderToUse)
        : b(builderToUse)
    {
        side = b.group("SofaThings", on(0.45f, sofaSeatHeight, 2.55f, towardsWindowWall));
        black = b.material(Materials::mattePlastic(b));
        silver = b.material(Materials::brushedAluminium(b));
        chrome = b.material(Materials::chrome(b));
    }

    void build(ControlRoomStage& stage)
    {
        for (std::size_t i = 0; i < stage.sofaDressings.size(); ++i)
            stage.sofaDressings[i] = b.group("SofaDressing", {}, side);

        auto of = [&](SofaDressing dressing)
        { return stage.sofaDressings[static_cast<std::size_t>(dressing)]; };

        addBag(of(SofaDressing::BagAndMicrophone));
        addMicrophone(of(SofaDressing::BagAndMicrophone));
        addLaptop(of(SofaDressing::Laptop));
        stage.drumHead = addDrumHead(of(SofaDressing::GuitarSession));
        stage.mediaPlayer = addMediaPlayer(of(SofaDressing::GuitarSession));
        stage.flightCase =
            addFlightCase(at({0.74f, 0.002f, 0.08f}, turnY(-9.f)), of(SofaDressing::GuitarSession));
        stage.flightCaseOnPiano = addFlightCase(on(0.72f, 1.252f, 4.33f, 8.f), {});
        addSoftwareBox(of(SofaDressing::SoftwareBox));
        addLeaflet(of(SofaDressing::SoftwareBox));
    }

private:
    void addBag(NodeHandle parent)
    {
        auto leather = b.material(Materials::leather(b, {.colour = {0.11f, 0.045f, 0.018f}, .gloss = 0.35f, .wear = 0.9f}));
        auto bag = b.group("BrownBag", at({0.3f, 0.f, -0.03f}, turnY(14.f)), parent);
        b.add("Body",
              Shapes::mapBox(Shapes::cushion({0.36f, 0.2f, 0.15f}, {.edge = 0.05f, .puff = 0.012f}), 0.2f),
              leather,
              at({0.f, 0.1f, 0.f}, turnX(-12.f)),
              bag);
        b.add("Flap",
              Shapes::mapBox(Shapes::cushion({0.33f, 0.125f, 0.024f}, {.edge = 0.011f, .puff = 0.003f}), 0.2f),
              leather,
              at({0.f, 0.135f, 0.079f}, turnX(-15.f)),
              bag);

        for (auto x: {-0.09f, 0.09f})
            b.add("Buckle", Shapes::frame({0.026f, 0.032f}, 0.005f, 0.004f, 0.001f), chrome, at({x, 0.085f, 0.105f}, turnX(-15.f)), bag);

        b.add("Strap",
              Shapes::sweep({{-0.17f, 0.17f, -0.02f},
                             {-0.21f, 0.08f, 0.07f},
                             {-0.15f, 0.012f, 0.17f},
                             {0.02f, 0.01f, 0.22f},
                             {0.17f, 0.012f, 0.17f},
                             {0.2f, 0.09f, 0.06f},
                             {0.17f, 0.17f, -0.02f}},
                            0.009f),
              leather,
              {},
              bag);
    }

    void addMicrophone(NodeHandle parent)
    {
        auto root = b.group("HandMicrophone", at({-0.02f, 0.028f, 0.12f}, turnY(35.f) * turnZ(-88.f)), parent);
        b.add("Handle",
              Shapes::lathe({{0.f, -0.1f}, {0.0115f, -0.1f}, {0.0125f, -0.09f}, {0.0175f, 0.05f}, {0.023f, 0.066f}, {0.f, 0.066f}},
                            {.edge = 0.002f}),
              black,
              {},
              root);
        b.add("Ring", Shapes::frustum(0.026f, 0.026f, 0.008f, {.edge = 0.002f}), silver, at({0.f, 0.066f, 0.f}), root);
        b.add("Grille",
              Shapes::blob({0.05f, 0.054f, 0.05f}, {.detail = 24}),
              b.material(Materials::microphoneGrille(b, Materials::grilleSilver)),
              at({0.f, 0.092f, 0.f}),
              root);
    }

    void addLaptop(NodeHandle parent)
    {
        auto canvas = Canvas {512, 384};
        canvas.clear(hex(0xb9b2a4));

        for (int i = 0; i < 16; ++i)
        {
            auto along = 32.f * static_cast<float>(i);
            canvas.fillRect({along, 0.f, 15.f, 384.f}, hex(0x5b1f22, 0.62f));
            canvas.fillRect({0.f, along, 512.f, 15.f}, hex(0x27304a, 0.55f));
        }

        // Folds that run out towards the hem.
        auto cloth = Shapes::sheet(
            0.46f,
            0.36f,
            [](float x, float z)
            { return 0.006f + 0.0045f * std::sin(x * 31.f + z * 14.f) * std::sin(z * 23.f - x * 9.f); },
            {.columns = 48, .rows = 40, .thickness = 0.003f});
        b.add("CheckedCloth", Shapes::fitUvs(std::move(cloth)), printMaterial(b, "CheckedCloth", canvas, 0.9f), at({-0.13f, 0.002f, 0.06f}, turnY(7.f)), parent);

        auto laptop = b.group("Laptop", at({-0.12f, 0.012f, 0.08f}, turnY(-8.f)), parent);
        b.add("Base", Shapes::roundedBox({0.325f, 0.013f, 0.227f}, 0.005f), silver, at({0.f, 0.0065f, 0.f}), laptop);
        b.add("Lid", Shapes::roundedBox({0.325f, 0.007f, 0.227f}, 0.0033f), silver, at({0.f, 0.0172f, 0.f}), laptop);
        b.add("Hinge", Shapes::roundedBox({0.24f, 0.009f, 0.008f}, 0.003f), black, at({0.f, 0.0125f, -0.111f}), laptop);
    }

    NodeHandle addDrumHead(NodeHandle parent)
    {
        // Leaning on the backrest.
        auto root = b.group("DrumHead", at({0.42f, 0.15f, -0.222f}, turnX(74.f)), parent);
        b.add("Skin", Shapes::frustum(0.148f, 0.145f, 0.008f, {.edge = 0.003f, .segments = 96}), b.material(Materials::drumHead(b, 0.25f)), {}, root);
        b.add("Hoop", Shapes::torus(0.148f, 0.005f, {.segments = 96, .around = 12}), silver, at({0.f, 0.003f, 0.f}), root);
        auto tape = b.material("BlueTape", {0.02f, 0.13f, 0.5f}, 0.55f);

        for (int i = 0; i < 5; ++i)
            b.add("Tape",
                  Shapes::roundedBox({0.011f, 0.0006f, i % 2 == 0 ? 0.034f : 0.022f}, 0.0002f, 1),
                  tape,
                  at({-0.05f + 0.023f * static_cast<float>(i), 0.0086f, 0.02f}, turnY(22.f - 17.f * static_cast<float>(i))),
                  root);

        return root;
    }

    NodeHandle addMediaPlayer(NodeHandle parent)
    {
        auto canvas = Canvas {240, 320};
        canvas.clear(hex(0xe9eef2));
        canvas.fillRect({0, 0, 240, 26}, hex(0x9db0c0));

        for (int i = 0; i < 7; ++i)
            canvas.fillRect({14.f, 44.f + 36.f * static_cast<float>(i), 150.f - 13.f * static_cast<float>(i % 3), 12.f}, hex(0x3b4650));

        auto root = b.group("MediaPlayer", at({0.12f, 0.003f, 0.2f}, turnY(32.f)), parent);
        b.add("Body", Shapes::roundedBox({0.058f, 0.009f, 0.106f}, 0.0035f), silver, at({0.f, 0.0045f, 0.f}), root);
        b.add("Screen", makePanel(0.046f, 0.062f), screenMaterial(b, toScreenImage(canvas, "MediaPlayerScreen", 0.8f)), at({0.f, 0.0094f, -0.017f}, turnX(-90.f)), root);
        b.add("Wheel", Shapes::ring(0.018f, 0.007f), black, at({0.f, 0.0094f, 0.033f}), root);
        return root;
    }

    // 0.45 x 0.2 x 0.35, on its origin, the latches to +Z.
    NodeHandle addFlightCase(const TRS& placement, NodeHandle parent)
    {
        constexpr auto w = 0.45f;
        constexpr auto h = 0.2f;
        constexpr auto d = 0.35f;
        auto root = b.group("FlightCase", placement, parent);
        b.add("Lower", Shapes::mapBox(Shapes::roundedBox({w, 0.128f, d}, 0.006f), 0.3f), silver, at({0.f, 0.064f, 0.f}), root);
        b.add("Upper", Shapes::mapBox(Shapes::roundedBox({w, 0.069f, d}, 0.006f), 0.3f), silver, at({0.f, h - 0.0345f, 0.f}), root);

        for (auto x: {-0.5f, 0.5f})
            for (auto z: {-0.5f, 0.5f})
                for (auto y: {0.02f, h - 0.02f})
                    b.add("Corner", Shapes::roundedBox({0.046f, 0.044f, 0.046f}, 0.012f), black, at({x * (w - 0.036f), y, z * (d - 0.036f)}), root);

        for (auto x: {-0.13f, 0.13f})
        {
            b.add("Latch", Shapes::roundedBox({0.038f, 0.052f, 0.007f}, 0.002f), chrome, at({x, 0.13f, d * 0.5f + 0.003f}), root);
            b.add("LatchBar", Shapes::roundedBox({0.022f, 0.012f, 0.007f}, 0.002f), chrome, at({x, 0.142f, d * 0.5f + 0.008f}), root);
        }

        auto grip = Shapes::roundedPath({{-0.055f, 0.f, 0.f}, {-0.055f, 0.f, 0.032f}, {0.055f, 0.f, 0.032f}, {0.055f, 0.f, 0.f}}, 0.018f);
        b.add("Grip", Shapes::sweep(grip, 0.008f, {.smooth = false}), black, at({0.f, 0.1f, d * 0.5f}, turnX(35.f)), root);

        // Three interlocked rings, the maker's mark.
        auto ring = b.mesh("CaseRing", Shapes::ring(0.034f, 0.027f), b.material("CaseInk", {0.02f, 0.02f, 0.022f}, 0.5f));

        for (int i = 0; i < 3; ++i)
        {
            auto angle = 2.0944f * static_cast<float>(i);
            b.add("Ring", ring, at({0.024f * std::sin(angle), h + 0.0006f, -0.024f * std::cos(angle)}), root);
        }

        return root;
    }

    void addSoftwareBox(NodeHandle parent)
    {
        auto canvas = Canvas {384, 480};
        canvas.fillRect(canvas.getBounds(), Paint::linear({0, 0}, {0, 480}, hex(0x061a4e), hex(0x0d4fa8)));
        canvas.fillCircle({192, 285}, 150, Paint::radial({192, 285}, 150, hex(0x7fd4ff, 0.85f), hex(0x2f8bff, 0.f)));
        canvas.fillCircle({192, 285}, 88, Paint::radial({165, 250}, 130, hex(0xdff6ff), hex(0x0b3c92)));
        canvas.strokeEllipse({52, 262, 280, 50}, 5, hex(0xbfe9ff));
        canvas.drawText("ORBIT", {192, 72}, 62, hex(0xffffff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
        canvas.drawText("studio suite", {192, 118}, 25, hex(0xa9d4ff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle});

        auto root = b.group("SoftwareBox", at({0.62f, 0.f, -0.135f}, turnY(-10.f) * turnX(-12.f)), parent);
        b.add("Carton", Shapes::roundedBox({0.19f, 0.24f, 0.042f}, 0.0015f, 1), b.material("BoxBlue", {0.006f, 0.035f, 0.19f}, 0.35f), at({0.f, 0.12f, 0.f}), root);
        b.add("Front", makePanel(0.188f, 0.238f), printMaterial(b, "SoftwareBox", canvas, 0.3f), at({0.f, 0.12f, 0.0214f}), root);
    }

    void addLeaflet(NodeHandle parent)
    {
        auto canvas = Canvas {200, 400};
        canvas.clear(hex(0xf6f6f3));
        canvas.fillRect({18, 24, 164, 74}, hex(0x3f79b5));

        for (int i = 0; i < 15; ++i)
            canvas.fillRect({20.f, 122.f + 16.f * static_cast<float>(i), i % 5 == 4 ? 92.f : 160.f, 5.f}, hex(0x8b8f94));

        auto root = b.group("Leaflet", at({0.83f, 0.f, -0.12f}, turnY(-24.f) * turnX(-14.f)), parent);
        b.add("Paper", Shapes::roundedBox({0.1f, 0.2f, 0.0014f}, 0.0004f, 1), b.material("LeafletPaper", {0.8f, 0.8f, 0.78f}, 0.7f), at({0.f, 0.1f, 0.f}), root);
        b.add("Print", makePanel(0.0995f, 0.1995f), printMaterial(b, "Leaflet", canvas, 0.55f), at({0.f, 0.1f, 0.0009f}), root);
    }

    StageBuilder& b;
    NodeHandle side;
    MaterialHandle black;
    MaterialHandle silver;
    MaterialHandle chrome;
};

// ---- Light

// What useLights() and controlRoomLook() change with each set.
struct LightMood
{
    // Times what the lamps' covers, the window's curtain and the lamp of the
    // backdrop were built with.
    float lampGlow = 1.f;
    float daylight = 1.f;
    float backdrop = 1.f;

    float environment = 1.f;
    float exposure = 1.f;
    float contrast = 1.05f;
    float saturation = 1.f;
    Vec3 tint {1.f, 1.f, 1.f};
};

LightMood moodOf(ControlRoomLights lights)
{
    switch (lights)
    {
        case ControlRoomLights::General:
            return {.environment = 0.7f, .exposure = 1.1f, .contrast = 1.17f};
        case ControlRoomLights::Warm:
            return {.daylight = 0.9f, .environment = 0.7f, .exposure = 1.2f, .contrast = 1.12f, .tint = {1.01f, 1.f, 0.97f}};
        case ControlRoomLights::Cold:
            return {.lampGlow = 0.5f, .daylight = 0.15f, .backdrop = 0.3f, .environment = 0.22f, .contrast = 1.22f, .saturation = 0.85f, .tint = {0.92f, 0.98f, 1.08f}};
        case ControlRoomLights::Window:
            return {.lampGlow = 0.25f, .daylight = 3.f, .backdrop = 0.4f, .environment = 0.3f, .contrast = 1.15f, .saturation = 0.95f};
        case ControlRoomLights::Pool:
            return {.lampGlow = 0.3f, .daylight = 0.1f, .backdrop = 0.15f, .environment = 0.12f, .contrast = 1.18f};
        case ControlRoomLights::Dim:
            return {.lampGlow = 0.08f, .daylight = 0.02f, .backdrop = 0.05f, .environment = 0.08f, .contrast = 1.12f, .tint = {1.03f, 1.f, 0.94f}};
    }

    return {};
}

class LightRig
{
public:
    explicit LightRig(StageBuilder& builderToUse)
        : b(builderToUse)
    {
    }

    ControlRoomLightSets build()
    {
        auto result = ControlRoomLightSets {};
        const char* names[] = {"GeneralLights", "WarmLights", "ColdLights", "WindowLights", "PoolLights", "DimLights"};

        for (std::size_t i = 0; i < result.sets.size(); ++i)
            result.sets[i] = b.group(names[i]);

        // The first is on.
        addCeiling(result.of(ControlRoomLights::General), {0.96f, 0.985f, 1.f}, 1.f, true);
        addCeiling(result.of(ControlRoomLights::Warm), {1.f, 0.955f, 0.86f}, 1.05f, false);
        addCold(result.of(ControlRoomLights::Cold));
        addWindow(result.of(ControlRoomLights::Window));
        addPool(result.of(ControlRoomLights::Pool));
        addDim(result.of(ControlRoomLights::Dim));

        // One-sided and turned away from this room, so none of it leaks back.
        result.backdrop = b.rect({.name = "BackdropGlow", .colour = {1.f, 0.96f, 0.9f}, .intensity = 11.f, .castsShadows = false},
                                 controlRoomPoint(3.82f, 2.1f, 2.85f), controlRoomPoint(5.5f, 1.2f, 2.85f), {1.6f, 0.3f});

        b.setEnvironment(EACPModels::HdrImage::filled(64, 32, {0.95f, 0.98f, 1.f}), 1.05f);
        return result;
    }

private:
    // As Sets::ControlRoom lights itself.
    void addCeiling(NodeHandle set, const Vec3& colour, float level, bool isOn)
    {
        for (auto x: {1.2f, 2.5f})
            b.spot({.name = "CeilingKey", .colour = colour, .intensity = 7.f * level, .size = 0.6f, .isOn = isOn},
                   controlRoomPoint(x, 2.44f, 2.3f), controlRoomPoint(x, 0.f, 2.3f), 36.f, 62.f, set);

        for (auto z: {1.2f, 3.4f})
            b.point({.name = "WallFill", .colour = colour, .intensity = 3.6f * level, .castsShadows = false, .isOn = isOn},
                    controlRoomPoint(1.85f, 1.75f, z), set);

        b.rect({.name = "FloorBounce", .colour = {1.f, 0.96f, 0.9f}, .intensity = 3.f * level, .castsShadows = false, .isOn = isOn},
               controlRoomPoint(1.8f, 0.05f, 2.3f), controlRoomPoint(1.8f, 2.5f, 2.3f), {3.f, 4.f}, set);
        b.rect({.name = "WindowLight", .colour = {0.93f, 0.97f, 1.f}, .intensity = 2.5f, .castsShadows = false, .isOn = isOn},
               controlRoomPoint(2.375f, 1.72f, 4.52f), controlRoomPoint(2.1f, 1.f, 1.f), {0.8f, 0.9f}, set);
    }

    void addCold(NodeHandle set)
    {
        auto cold = Vec3 {0.7f, 0.86f, 1.f};
        b.spot({.name = "ColdKey", .colour = cold, .intensity = 26.f, .size = 0.12f, .isOn = false},
               controlRoomPoint(1.45f, 2.42f, 2.2f), controlRoomPoint(0.6f, 0.4f, 2.45f), 26.f, 52.f, set);
        b.point({.name = "ColdFill", .colour = cold, .intensity = 1.1f, .castsShadows = false, .isOn = false},
                controlRoomPoint(2.2f, 1.8f, 1.8f), set);
    }

    void addWindow(NodeHandle set)
    {
        auto day = Vec3 {0.93f, 0.97f, 1.f};
        b.spot({.name = "WindowKey", .colour = day, .intensity = 20.f, .size = 0.5f, .isOn = false},
               controlRoomPoint(2.375f, 1.85f, 4.5f), controlRoomPoint(1.2f, 0.8f, 2.6f), 34.f, 66.f, set);
        b.rect({.name = "WindowSky", .colour = day, .intensity = 5.f, .castsShadows = false, .isOn = false},
               controlRoomPoint(2.375f, 1.72f, 4.52f), controlRoomPoint(1.6f, 1.f, 1.f), {0.8f, 0.9f}, set);

        // From behind the camera, so the faces are not black, and on the wall
        // around the window, which clips.
        b.point({.name = "FrontFill", .colour = day, .intensity = 0.8f, .castsShadows = false, .isOn = false},
                controlRoomPoint(1.6f, 1.7f, 1.2f), set);
        b.point({.name = "WindowWallGlow", .colour = day, .intensity = 1.6f, .castsShadows = false, .isOn = false},
                controlRoomPoint(1.9f, 1.9f, 3.9f), set);
    }

    void addPool(NodeHandle set)
    {
        auto white = Vec3 {1.f, 0.985f, 0.96f};
        b.spot({.name = "PoolKey", .colour = white, .intensity = 21.f, .size = 0.4f, .isOn = false},
               controlRoomPoint(1.75f, 2.4f, 2.35f), controlRoomPoint(1.6f, 0.85f, 3.35f), 20.f, 40.f, set);
        b.point({.name = "PoolFill", .colour = white, .intensity = 0.55f, .castsShadows = false, .isOn = false},
                controlRoomPoint(1.7f, 1.8f, 2.f), set);
    }

    void addDim(NodeHandle set)
    {
        auto warm = Vec3 {1.f, 0.78f, 0.55f};
        b.spot({.name = "DimKey", .colour = warm, .intensity = 16.f, .size = 0.12f, .isOn = false},
               controlRoomPoint(2.3f, 2.3f, 2.9f), controlRoomPoint(1.5f, 0.f, 2.2f), 24.f, 50.f, set);
        b.point({.name = "DimFill", .colour = warm, .intensity = 0.3f, .castsShadows = false, .isOn = false},
                controlRoomPoint(1.8f, 1.8f, 2.3f), set);
    }

    StageBuilder& b;
};

// ---- Cables on the floor

Props::CableEnd socketOf(const TRS& pedal, const Props::PedalJack& jack)
{
    return {.position = placed(pedal, jack.position),
            .outwards = pedal.rotation * jack.outwards,
            .plug = Props::PlugKind::Angled};
}

void addPedalCables(StageBuilder& b, ControlRoomStage& stage)
{
    using namespace Props;
    const auto& places = stage.places;
    auto group = stage.pedalCables = b.group("PedalCables");
    auto spare = [&](float x, float z, float radius, float turns, float start)
    { return cableLoops(controlRoomPoint(x, 0.f, z), radius, turns, start); };

    addCable(b, socketOf(places.redPedal, stage.redPedal.output), socketOf(places.bluePedal, stage.bluePedal.input),
             {.name = "PatchCable", .slack = 0.3f, .parent = group});
    addCable(b, socketOf(places.redPedal, stage.redPedal.input), {.position = controlRoomPoint(1.02f, 0.004f, 2.75f)},
             {.name = "GuitarCable", .seed = 3, .through = spare(1.72f, 2.78f, 0.13f, 2.2f, 40.f), .parent = group});
    addCable(b, socketOf(places.bluePedal, stage.bluePedal.output), {.position = controlRoomPoint(1.9f, 0.004f, 0.42f)},
             {.name = "AmpCable", .seed = 5, .through = spare(1.95f, 1.5f, 0.15f, 1.6f, 200.f), .parent = group});

    // The mains adapter both pedals hang from.
    auto adapter = b.group("PowerAdapter", on(1.98f, 0.f, 2.16f, 24.f), group);
    b.add("Brick", Shapes::roundedBox({0.062f, 0.036f, 0.098f}, 0.006f), b.material(Materials::mattePlastic(b)), at({0.f, 0.018f, 0.f}), adapter);

    for (auto [pedal, jack, seed]: {std::tuple {places.redPedal, stage.redPedal.power, 7}, std::tuple {places.bluePedal, stage.bluePedal.power, 8}})
        addCable(b, {.position = controlRoomPoint(1.96f, 0.018f, 2.16f), .plug = PlugKind::None}, socketOf(pedal, jack),
                 {.name = "PowerCable", .radius = 0.0021f, .slack = 0.25f, .seed = seed, .blackPlugs = true, .parent = group});
}

// Between the desk's end and the door, as in shots 063 and 090.
void addDeskCables(StageBuilder& b, ControlRoomStage& stage)
{
    using namespace Props;
    auto group = stage.deskCables = b.group("DeskCables");
    addCable(b, {.position = controlRoomPoint(2.98f, 0.004f, 2.9f), .plug = PlugKind::None}, {.position = controlRoomPoint(2.45f, 0.004f, 1.55f)},
             {.name = "FloorCable", .seed = 2, .through = cableLoops(controlRoomPoint(2.72f, 0.f, 2.1f), 0.14f, 2.4f, 90.f), .parent = group});
    addCable(b, {.position = controlRoomPoint(3.02f, 0.004f, 3.1f), .plug = PlugKind::None}, {.position = controlRoomPoint(2.1f, 0.004f, 1.95f)},
             {.name = "FloorCable", .slack = 0.35f, .seed = 9, .parent = group});
    addCable(b, {.position = controlRoomPoint(2.95f, 0.004f, 3.4f), .plug = PlugKind::None}, {.position = controlRoomPoint(3.3f, 0.004f, 2.3f), .plug = PlugKind::None},
             {.name = "FloorCable", .radius = 0.004f, .slack = 0.3f, .seed = 4, .parent = group});
}

// ---- The stage

class ControlRoom final : public Stage
{
public:
    void build(StageBuilder& builder) override
    {
        auto& p = parts();
        p.places = makePlaces();
        p.room = Sets::addControlRoom(
            builder, {.lights = false, .toy = false, .cupboardSide = true});
        p.lights = LightRig {builder}.build();
        addFurniture(builder, p);
        addMovables(builder, p);
        addInstruments(builder, p);
        addPedalCables(builder, p);
        addDeskCables(builder, p);

        addPerformers(builder, p);
    }

    void pose(double, StagePose& pose) const override
    {
        const auto& p = parts();
        useLights(pose, p, ControlRoomLights::General);
        placeKeyboard(pose, p, KeyboardPlace::Sofa, seatedKeyHeight);
        placeDoll(pose, p, DollPlace::PianoLid);
        dressSofa(pose, p, SofaDressing::Nothing);
        pose.hide(p.flightCaseOnPiano);
        pose.hide(p.room.cupboardSide);

        pose.hide(p.redBrownGuitar.root);
        pose.hide(p.redBrownStrap);
        pose.hide(p.sunburstGuitar.root);
        pose.hide(p.sunburstStrap);
        pose.hide(p.bass.root);
        pose.hide(p.pick);

        for (auto strap: p.bassStraps)
            pose.hide(strap);

        const auto& people = p.performers;

        for (const auto* person: {&people.keys, &people.bassist, &people.guitarist, &people.secondMan})
            pose.hide(person->root);

        for (const auto* straps: {&people.seatedStraps, &people.standingStraps})
        {
            pose.hide(straps->redBrown);
            pose.hide(straps->sunburst);

            for (auto strap: straps->bass)
                pose.hide(strap);
        }

        for (const auto& strap: people.fittedBassStraps)
            pose.hide(strap.node);
    }

private:
    static void addPerformers(StageBuilder& builder, ControlRoomStage& p)
    {
        using namespace Characters;
        auto& people = p.performers;
        people.keys = addFigure(builder, castFigure(CastMember::Keys));
        people.bassist = addFigure(builder, castFigure(CastMember::Bassist));
        people.guitarist = addFigure(builder, castFigure(CastMember::Guitarist));
        people.secondMan = addFigure(builder, castFigure(CastMember::SecondMan));
        people.seatedStraps = addStraps(builder, p, true);
        people.standingStraps = addStraps(builder, p, false);

        for (const auto& fit: FittedBassStrap::allFits())
        {
            auto scratch = StagePose {builder.getModel()};
            auto options = fit(p, scratch);
            people.fittedBassStraps.push_back(
                {Props::addBassStrap(builder, p.bass, options), options.shoulder});
        }
    }

    static ControlRoomPerformers::Straps addStraps(StageBuilder& builder, const ControlRoomStage& p, bool isSeated)
    {
        const auto& people = p.performers;
        auto straps = ControlRoomPerformers::Straps {};
        auto onBassist = strapLineOn(people.bassist, HeldInstrument::Bass, isSeated);

        for (auto style: {Props::BassStrapStyle::RedStitched, Props::BassStrapStyle::LightPunched, Props::BassStrapStyle::PlainDark})
            straps.bass[static_cast<std::size_t>(style)] =
                Props::addBassStrap(builder,
                                    p.bass,
                                    {.style = style, .shoulder = onBassist.shoulder, .middleOfBack = onBassist.middleOfBack});

        straps.redBrown = Props::addGuitarStrap(
            builder, p.redBrownGuitar, strapLineOn(people.guitarist, HeldInstrument::RedBrownGuitar, isSeated).shoulder);
        straps.sunburst = Props::addGuitarStrap(
            builder, p.sunburstGuitar, strapLineOn(people.guitarist, HeldInstrument::SunburstGuitar, isSeated).shoulder);
        return straps;
    }

    static void addFurniture(StageBuilder& builder, ControlRoomStage& p)
    {
        const auto& anchors = p.room.anchors;
        p.sofa = Props::addSofa(builder, {.parent = anchors.sofa.node});
        p.piano = Props::addUprightPiano(builder, {.parent = anchors.piano.node});

        // The piano keeps no handle to the doll on its lid; it is the only one
        // so far.
        p.dollOnPiano = {EACPModels::findNode(builder.getModel(), "StripedDoll")};
        p.doll = Props::addStripedDoll(builder);

        p.bench = Props::addPianoBench(builder, {.placement = p.places.benchAtPiano});
        p.stool = Props::addStool(builder, {.placement = p.places.stoolParked});
        p.officeChair = Props::addOfficeChair(builder, {.placement = p.places.chairAtDesk, .turn = -24.f});
        SofaThings {builder}.build(p);
    }

    static void addMovables(StageBuilder& builder, ControlRoomStage& p)
    {
        p.keyboard = Props::addRedKeyboard(builder, {.keyTopHeight = standingKeyHeight}, p.places.keyboard[0]);
        p.amp = Props::addAmp(builder, {.placement = p.places.ampParked});
        p.redPedal = Props::addPedal(builder, {.kind = Props::PedalKind::Red, .placement = p.places.redPedal});
        p.bluePedal = Props::addPedal(builder, {.kind = Props::PedalKind::Blue, .placement = p.places.bluePedal});
    }

    static void addInstruments(StageBuilder& builder, ControlRoomStage& p)
    {
        // The top of the left shoulder, for a guitar that hangs at the hip.
        constexpr auto shoulder = Vec3 {0.1f, 0.44f, -0.1f};
        p.redBrownGuitar = Props::addRedBrownGuitar(builder, {.placement = p.places.redBrownGuitarAtRest});
        p.redBrownStrap = Props::addGuitarStrap(builder, p.redBrownGuitar, shoulder);
        p.sunburstGuitar = Props::addSunburstGuitar(builder, {.placement = p.places.sunburstGuitarAtRest});
        p.sunburstStrap = Props::addGuitarStrap(builder, p.sunburstGuitar, shoulder);
        p.bass = Props::addBass(builder, {.placement = p.places.bassAtRest});

        for (auto style: {Props::BassStrapStyle::RedStitched, Props::BassStrapStyle::LightPunched, Props::BassStrapStyle::PlainDark})
            p.bassStraps[static_cast<std::size_t>(style)] = Props::addBassStrap(builder, p.bass, {.style = style});

        p.pick = Props::addGuitarPick(builder, {.placement = p.places.pickAtRest});
    }
};
} // namespace

const ControlRoomStage& controlRoomStage()
{
    findStage(controlRoomStageId);
    return parts();
}

const Characters::FigureParts& ControlRoomPerformers::of(Characters::CastMember member) const
{
    using Characters::CastMember;

    switch (member)
    {
        case CastMember::Keys:
            return keys;
        case CastMember::Bassist:
            return bassist;
        case CastMember::Guitarist:
            return guitarist;
        case CastMember::SecondMan:
            return secondMan;
        default:
            throw std::invalid_argument {"This performer is never in the control room"};
    }
}

void useLights(StagePose& pose, const ControlRoomStage& stage, ControlRoomLights lights)
{
    for (auto set: stage.lights.sets)
        pose.switchOff(set);

    auto mood = moodOf(lights);
    pose.switchOn(stage.lights.of(lights));
    pose.scaleLight(stage.lights.backdrop, mood.backdrop);
    pose.scaleGlow(stage.room.lampCover, mood.lampGlow);
    pose.scaleGlow(stage.room.daylight, mood.daylight);
}

Look controlRoomLook(ControlRoomLights lights)
{
    auto mood = moodOf(lights);
    auto look = Look {};
    look.exposure = mood.exposure;
    look.environmentIntensity = mood.environment;
    look.grade.contrast = mood.contrast;
    look.grade.saturation = mood.saturation;
    look.grade.tint = mood.tint;
    look.bloom = 0.08f;
    return look;
}

void placeKeyboard(StagePose& pose, const ControlRoomStage& stage, KeyboardPlace place, float keyTopHeight)
{
    const auto& keyboard = stage.keyboard;
    auto lift = keyboardLift(keyTopHeight);
    pose.place(keyboard.root, stage.places.keyboard[static_cast<std::size_t>(place)]);
    pose.shift(keyboard.instrument, {0.f, lift, 0.f});

    // The instrument lies on the stand's arms, this far below the keys.
    constexpr auto armsHeight = standingKeyHeight - 0.1f;
    auto stand = pose.rest(keyboard.stand);
    stand.scale.y *= (armsHeight + lift) / armsHeight;
    pose.place(keyboard.stand, stand);
}

void dressSofa(StagePose& pose, const ControlRoomStage& stage, SofaDressing dressing)
{
    for (auto node: stage.sofaDressings)
        pose.hide(node);

    pose.show(stage.sofaDressings[static_cast<std::size_t>(dressing)]);
}

void placeDoll(StagePose& pose, const ControlRoomStage& stage, DollPlace place)
{
    pose.hide(stage.dollOnPiano);
    pose.hide(stage.doll.root);

    if (place == DollPlace::PianoLid)
    {
        pose.show(stage.dollOnPiano);
        return;
    }

    // On the seat it has slid down against the backrest.
    auto onSofa = on(0.4f, sofaSeatHeight + 0.004f, 2.84f, towardsWindowWall - 14.f);
    onSofa.rotation = onSofa.rotation * turnX(-20.f);
    pose.show(stage.doll.root);
    pose.place(stage.doll.root, place == DollPlace::Sofa ? onSofa : on(0.27f, 0.752f, 1.35f, towardsWindowWall - 12.f));
}

AVENGER_STAGE("control-room", ControlRoom)
} // namespace Avenger
