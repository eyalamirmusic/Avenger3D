#include "Film/Props/KeyboardWorkshop.h"

#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <cmath>
#include <numbers>
#include <utility>

namespace Avenger::Props
{
using namespace Shapes;

namespace
{
constexpr auto totalWidth = 1.45f;
constexpr auto keysWidth = 52.f * 0.0235f;
constexpr auto innerWidth = keysWidth + 0.003f;
constexpr auto endWidth = 0.5f * (totalWidth - innerWidth);
constexpr auto keysBack = 0.055f;
constexpr auto bottom = -0.082f;

// The panel's slope, from its lip above the keys to the far edge.
constexpr auto lipZ = 0.049f;
constexpr auto lipY = 0.016f;
constexpr auto farZ = -0.205f;
constexpr auto farY = 0.056f;

constexpr auto panelWidth = 1220.f;
constexpr auto panelDepth = 228.f;

const auto ink = hex(0xdfe2e4);
constexpr auto blueGlow = Vec3 {0.12f, 0.35f, 1.f};
constexpr auto redGlow = Vec3 {1.f, 0.08f, 0.04f};

std::string numbered(const std::string& name, int number)
{
    return name + "-" + std::to_string(number);
}

Canvas soundPage()
{
    auto page = Canvas {1024, 640, 1.6f};
    page.clear(hex(0x7f94ad));
    page.fillRect({0.f, 0.f, 640.f, 44.f}, hex(0x3c4d66));
    page.drawText("COMBINATION", {16.f, 30.f}, 24.f, hex(0xf2f6fa), {.bold = true});
    page.drawText("BANK A   024", {624.f, 30.f}, 22.f, hex(0xf2f6fa), {.align = TextAlign::Right});
    page.fillRoundedRect({16.f, 58.f, 608.f, 70.f}, 6.f, hex(0xdbe6f0));
    page.drawText("Glass Choir & Strings", {34.f, 105.f}, 38.f, hex(0x1b2a3f), {.bold = true});

    for (int i = 0; i < 8; ++i)
    {
        auto x = 16.f + 77.f * static_cast<float>(i);
        auto level = 40.f + 13.f * static_cast<float>((i * 5) % 8);
        page.fillRoundedRect({x, 144.f, 69.f, 190.f}, 4.f, hex(0x9fb2c6));
        page.fillRect({x + 24.f, 154.f, 20.f, 150.f}, hex(0x5d7189));
        page.fillRect({x + 24.f, 304.f - level, 20.f, level}, hex(0xeaf6ff));
        page.drawText(std::to_string(i + 1), {x + 34.f, 326.f}, 20.f, hex(0x1b2a3f), {.align = TextAlign::Centre, .bold = true});
    }

    const char* tabs[] = {"PLAY", "MIX", "TONE", "ZONES", "FX"};

    for (int i = 0; i < 5; ++i)
    {
        auto box = Box2 {16.f + 123.f * static_cast<float>(i), 350.f, 115.f, 36.f};
        page.fillRoundedRect(box, 4.f, i == 0 ? hex(0xf2f6fa) : hex(0x5d7189));
        page.drawText(tabs[i], box.centre(), 20.f, i == 0 ? hex(0x1b2a3f) : hex(0xe5edf5), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    }

    return page;
}

// The sound controls at the bass end, partly under the tablet in the film.
void addFaders(ControlPanel& panel)
{
    for (int i = 0; i < 8; ++i)
    {
        auto x = 26.f + 19.f * static_cast<float>(i);
        panel.knob(numbered("pad-knob", i + 1),
                   {x, 40.f},
                   {.diameter = 11.f, .height = 13.f, .ticks = 7});
        panel.button(numbered("mix-button", i + 1), {x, 66.f}, {11.f, 5.5f});
        panel.lamp({x, 59.f}, blueGlow, i % 3 != 1);
        panel.slider(numbered("fader", i + 1),
                     {x, 124.f},
                     84.f,
                     0.25f + 0.6f * std::fmod(0.618f * static_cast<float>(i + 1), 1.f),
                     std::to_string(i + 1));
    }

    panel.label("CONTROL SURFACE", {92.f, 22.f}, 4.f, ink);
    panel.slider("master-fader", {184.f, 124.f}, 84.f, 0.7f, "MASTER");
}

void addButtons(ControlPanel& panel)
{
    auto number = 0;
    auto grid = [&](const Vec2& corner, int columns, int rows, const Vec2& step, const Vec2& size, const char* const* names)
    {
        for (int i = 0; i < columns * rows; ++i)
        {
            auto place = corner
                         + Vec2 {step.x * static_cast<float>(i % columns),
                                 step.y * static_cast<float>(i / columns)};
            panel.button(numbered("button", ++number), place, size, CapColour::Black, names[i]);
        }
    };

    const char* modes[] = {"COMBI", "PROGRAM", "SEQUENCE", "SAMPLE", "GLOBAL", "DISK", "HELP", "COMPARE"};
    grid({446.f, 50.f}, 2, 4, {27.f, 36.f}, {17.f, 8.f}, modes);
    panel.label("MODE", {459.f, 30.f}, 4.f, ink);

    const char* numbers[] = {"7", "8", "9", "4", "5", "6", "1", "2", "3", "-", "0", "ENTER"};
    grid({716.f, 50.f}, 3, 4, {24.f, 36.f}, {16.f, 8.f}, numbers);
    panel.label("VALUE", {740.f, 30.f}, 4.f, ink);

    const char* banks[] = {"I-A", "I-B", "I-C", "I-D", "I-E", "I-F", "U-A", "U-B", "U-C", "U-D", "U-E", "U-F"};
    grid({886.f, 54.f}, 6, 2, {24.f, 34.f}, {16.f, 8.f}, banks);
    panel.label("BANK SELECT", {946.f, 32.f}, 4.f, ink);

    const char* transport[] = {"PAUSE", "REWIND", "FORWARD", "LOCATE", "RECORD", "START"};
    grid({886.f, 160.f}, 6, 1, {24.f, 34.f}, {17.f, 9.f}, transport);
    panel.label("SEQUENCER", {946.f, 140.f}, 4.f, ink);

    const char* tracks[] = {"KARMA", "DRUMS", "LINEAR", "LATCH", "TAP", "CHORD"};
    grid({1064.f, 54.f}, 2, 3, {28.f, 34.f}, {17.f, 8.f}, tracks);
    panel.label("RHYTHM", {1078.f, 32.f}, 4.f, ink);

    for (int i = 0; i < 6; ++i)
        panel.lamp({886.f + 24.f * static_cast<float>(i), 46.f}, blueGlow, i == 2);

    for (int i = 0; i < 4; ++i)
        panel.lamp({446.f, 43.f + 36.f * static_cast<float>(i)}, blueGlow, i == 0);

    panel.lamp({982.f, 152.f}, redGlow, true);
    panel.knob("tempo", {1078.f, 172.f}, {.diameter = 16.f, .height = 14.f, .ticks = 11}, "TEMPO");
    panel.knob("volume", {1160.f, 60.f}, {.diameter = 18.f, .height = 15.f, .ticks = 11}, "VOLUME");

    for (int i = 0; i < 30; ++i)
        panel.canvas.fillRoundedRect({1132.f + 2.2f * static_cast<float>(i), 110.f, 1.1f, 60.f}, 0.5f, hex(0x000000));
}

void addDataWheel(StageBuilder& builder, ControlPanel& panel)
{
    auto place = Vec2 {830.f, 98.f};
    panel.canvas.fillCircle(place, 27.f, hex(0x040405));
    panel.canvas.strokeCircle(place, 28.f, 0.8f, hex(0x9fa6ad));
    auto dark = builder.material(Materials::mattePlastic(builder, {0.03f, 0.03f, 0.033f}));
    auto wheel = builder.add("data-wheel",
                             lathe({{0.f, 0.f}, {0.025f, 0.f}, {0.025f, 0.006f}, {0.022f, 0.0095f}, {0.f, 0.0088f}},
                                   {.segments = 72, .edge = 0.0014f}),
                             dark,
                             at(panel.point(place)),
                             panel.getNode());
    builder.add("data-wheel dimple",
                lathe({{0.f, 0.f}, {0.0068f, 0.f}, {0.0064f, 0.0007f}, {0.0052f, 0.0001f}, {0.f, 0.00005f}},
                      {.segments = 32}),
                builder.material(Materials::glossyPlastic(builder)),
                at({0.f, 0.0089f, 0.0135f}),
                wheel);
    panel.addControl("data-wheel", ControlKind::Knob, wheel, {0.f, 0.009f, 0.0135f});
}

// On the wide end block beside the bass keys.
void addJoystick(StageBuilder& builder, WorkstationParts& parts)
{
    auto chrome = builder.material(Materials::nickel(builder));
    auto plastic = builder.material(Materials::mattePlastic(builder));
    auto print = Canvas {512, 512, 6.4f};
    print.clear(hex(0x0b0b0d));
    print.strokeRoundedRect({3.f, 3.f, 74.f, 74.f}, 6.f, 0.6f, hex(0x767b80));
    print.drawText("+Y", {40.f, 13.f}, 4.4f, ink, {.align = TextAlign::Centre, .bold = true});
    print.drawText("-Y", {40.f, 72.f}, 4.4f, ink, {.align = TextAlign::Centre, .bold = true});
    print.drawText("-X", {9.f, 42.f}, 4.4f, ink, {.align = TextAlign::Centre, .bold = true});
    print.drawText("+X", {71.f, 42.f}, 4.4f, ink, {.align = TextAlign::Centre, .bold = true});

    auto place = Vec3 {-0.5f * (totalWidth - endWidth), 0.0098f, 0.112f};
    auto base = builder.group("JoystickBase", at(place), parts.instrument);
    builder.add("Joystick print", makePanel(0.076f, 0.076f), printMaterial(builder, "Joystick print", print, 0.4f), at({0.f, 0.0008f, 0.f}, turnX(-90.f)), base);
    builder.add("JoystickRing", torus(0.021f, 0.002f), chrome, at({0.f, 0.001f, 0.f}), base);
    builder.add("JoystickBoot", lathe(smoothProfile({{0.0205f, 0.f}, {0.016f, 0.005f}, {0.008f, 0.008f}, {0.f, 0.009f}}), {.segments = 40}), builder.material(Materials::rubber(builder)), {}, base);

    auto stick = builder.group("joystick", at({}, turnX(-6.f)), base);
    builder.add("joystick shaft", capsule(0.0032f, 0.030f), chrome, {}, stick);
    builder.add("joystick cap", lathe(smoothProfile({{0.f, 0.f}, {0.008f, 0.002f}, {0.0095f, 0.008f}, {0.0075f, 0.013f}, {0.f, 0.0145f}}), {.segments = 32}), plastic, at({0.f, 0.026f, 0.f}), stick);

    auto touch = pointInRoot(builder, stick, parts.root, {0.f, 0.040f, 0.f});
    parts.controls.add({"joystick", ControlKind::Wheel, stick, touch});

    // Two small glowing switches by the stick, and the ribbon in front.
    for (int i = 0; i < 2; ++i)
    {
        auto lit = EACPModels::Material {};
        lit.name = "BlueSwitch";
        lit.baseColourFactor = {0.02f, 0.05f, 0.12f, 1.f};
        lit.metallicFactor = 0.f;
        lit.roughnessFactor = 0.3f;
        lit.emissiveFactor = blueGlow;
        lit.emissiveStrength = 1.5f;
        auto x = i == 0 ? -0.016f : 0.016f;
        auto node = builder.add(numbered("switch", i + 1), roundedBox({0.016f, 0.006f, 0.008f}, 0.0012f), builder.material(std::move(lit)), at({x, 0.001f, -0.054f}), base);
        parts.controls.add({numbered("switch", i + 1), ControlKind::Button, node, pointInRoot(builder, node, parts.root, {0.f, 0.003f, 0.f})});
    }

    builder.add("Ribbon", roundedBox({0.072f, 0.0014f, 0.014f}, 0.0006f), builder.material(Materials::brushedAluminium(builder)), at({0.f, 0.0008f, 0.055f}), base);
}

void addCase(StageBuilder& builder, NodeHandle parent)
{
    auto shell = Materials::glossyPlastic(builder, {0.011f, 0.011f, 0.012f});
    auto gloss = builder.material(std::move(shell));
    auto matt = builder.material(Materials::mattePlastic(builder));

    auto body = roundedOutline({{lipZ, -0.036f},
                                {lipZ, lipY},
                                {farZ, farY},
                                {farZ - 0.008f, bottom + 0.004f},
                                {-0.15f, bottom + 0.004f},
                                {-0.15f, -0.036f}},
                               0.0055f,
                               6);
    builder.add("Body", alongKeys(body, innerWidth + 0.004f), gloss, {}, parent);
    builder.add("Chassis",
                alongKeys({{-0.18f, bottom},
                           {0.105f, bottom},
                           {0.196f, -0.052f},
                           {0.210f, -0.036f},
                           {0.210f, -0.0215f},
                           {0.2068f, -0.0215f},
                           {0.2068f, -0.0345f},
                           {-0.18f, -0.0345f}},
                          innerWidth + 0.004f),
                matt,
                {},
                parent);

    // The ends: thick at the front, rounded like a wing's edge.
    auto side = Vector<Vec2> {{-0.190f, bottom - 0.004f},
                              {0.098f, bottom - 0.004f}};

    for (auto point: smoothCurve(Vector<Vec2> {{0.150f, -0.074f},
                                              {0.196f, -0.052f},
                                              {0.2155f, -0.026f},
                                              {0.2120f, -0.002f},
                                              {0.192f, 0.0075f}},
                                 8))
        side.add(point);

    side.add({0.098f, 0.0095f});

    for (auto point: smoothCurve(
             Vector<Vec2> {{0.070f, 0.0135f}, {0.030f, 0.0235f}, {-0.02f, 0.0325f}},
             6))
        side.add(point);

    for (auto point: smoothCurve(Vector<Vec2> {{-0.190f, farY + 0.002f},
                                              {-0.210f, farY - 0.004f},
                                              {-0.219f, farY - 0.022f},
                                              {-0.219f, -0.050f},
                                              {-0.212f, -0.074f}},
                                 6))
        side.add(point);

    for (auto end: {-1.f, 1.f})
        builder.add("End",
                    alongKeys(side, endWidth, 0.0095f),
                    gloss,
                    at({end * 0.5f * (totalWidth - endWidth), 0.f, 0.f}),
                    parent);

    auto rubber = builder.material(Materials::rubber(builder));

    for (auto x: {-0.55f, 0.55f})
        for (auto z: {-0.14f, 0.07f})
            builder.add("Foot", frustum(0.016f, 0.014f, 0.012f, {.edge = 0.002f, .segments = 32}), rubber, at({x, bottom, z}, turnX(180.f)), parent);

    auto metal = builder.material(Materials::nickel(builder));
    auto socket = builder.mesh("Socket", transformed(torus(0.0052f, 0.0014f), at({}, turnX(90.f))), metal);

    for (int i = 0; i < 9; ++i)
        builder.add("Socket", socket, at({0.42f - 0.03f * static_cast<float>(i), -0.02f, farZ - 0.0085f}), parent);
}

// A pair of tall frames of black posts, joined at the back.
NodeHandle addPostStand(StageBuilder& builder, float height, NodeHandle root)
{
    auto stand = builder.group("Stand", at({}, turnY(180.f)), root);
    constexpr auto tube = 0.038f;
    auto top = height - 0.5f * tube;
    auto floor = 0.5f * tube + 0.005f;

    for (auto side: {-1.f, 1.f})
    {
        auto x = 0.50f * side;
        addSquareTube(builder, "StandFoot", {x, floor, -0.26f}, {x, floor, 0.24f}, tube, stand);
        addSquareTube(builder, "StandArm", {x, top, -0.19f}, {x, top, 0.13f}, tube, stand);

        for (auto z: {-0.13f, 0.02f})
            addSquareTube(builder, "Post", {x, floor, z}, {x, top, z}, tube, stand);
    }

    for (auto share: {0.18f, 0.72f})
        addSquareTube(builder,
                      "CrossBar",
                      {-0.50f, height * share, -0.13f},
                      {0.50f, height * share, -0.13f},
                      0.03f,
                      stand);

    // The knobs that hold the height.
    auto plastic = builder.material(Materials::mattePlastic(builder));

    for (auto side: {-1.f, 1.f})
        builder.add("StandKnob",
                    lathe({{0.f, 0.f}, {0.008f, 0.f}, {0.008f, 0.012f}, {0.02f, 0.015f}, {0.02f, 0.03f}, {0.f, 0.032f}},
                          {.segments = 24, .edge = 0.0025f}),
                    plastic,
                    at({side * (0.5f + 0.5f * tube), height * 0.6f, 0.02f}, turnZ(-90.f * side)),
                    stand);

    return stand;
}
} // namespace

WorkstationParts addWorkstation(StageBuilder& builder,
                                const WorkstationOptions& options,
                                const TRS& placement,
                                NodeHandle parent)
{
    auto parts = WorkstationParts {};
    parts.root = builder.group("Workstation", placement, parent);
    parts.instrument = builder.group("WorkstationInstrument",
                                     at({0.f, options.keyTopHeight, 0.f}, turnY(180.f)),
                                     parts.root);
    parts.size = {totalWidth, 0.156f, 0.435f};
    parts.playerPosition = {0.f, 0.f, -0.46f};

    addCase(builder, parts.instrument);
    giveKeys(builder,
             parts,
             {.lowestNote = 21, .highestNote = 108, .feltColour = {0.02f, 0.02f, 0.022f}},
             {0.f, 0.f, keysBack});
    addJoystick(builder, parts);

    auto slope = (farY - lipY) / (lipZ - farZ);
    auto tilt = std::atan(slope) * 180.f / std::numbers::pi_v<float>;
    constexpr auto middle = 0.5f * (lipZ + farZ) + 0.001f;
    auto panel = ControlPanel {
        builder,
        parts,
        "Workstation panel",
        {panelWidth, panelDepth},
        at({0.f, lipY + (lipZ - middle) * slope + 0.0005f, middle}, turnX(tilt)),
        4.f};
    panel.canvas.clear(hex(0x0c0c0e));
    panel.canvas.drawLine({6.f, 219.f}, {1214.f, 219.f}, 0.5f, hex(0x5a6066));
    addFaders(panel);
    addButtons(panel);
    addDataWheel(builder, panel);
    panel.finish(evenBlack(builder, 0.32f));

    // The display leans up out of the panel, towards the player.
    auto lifted = builder.group("DisplayMount",
                                at(panel.point({597.f, 100.f}, 9.f), turnX(9.f)),
                                panel.getNode());
    auto dark = builder.material(Materials::glossyPlastic(builder));
    builder.add("DisplayHousing", roundedBox({0.196f, 0.018f, 0.138f}, 0.005f), dark, at({0.f, -0.004f, 0.f}), lifted);
    parts.display = builder.add("Workstation display",
                                makePanel(0.168f, 0.105f),
                                screenMaterial(builder, toScreenImage(soundPage(), "Workstation display", 0.55f)),
                                at({0.f, 0.0054f, 0.f}, turnX(-90.f)),
                                lifted);

    if (options.tablet)
    {
        auto blank = Canvas {64, 48, 1.f};
        blank.clear(hex(0xf1f5ff));
        parts.tablet = addTablet(builder,
                                 "BlankTablet",
                                 blank,
                                 2.2f,
                                 at(panel.point({300.f, 118.f}, 7.f), turnY(1.5f)),
                                 panel.getNode());
    }

    if (options.stand)
    {
        parts.stand =
            addPostStand(builder, options.keyTopHeight + bottom - 0.012f, parts.root);
        auto floor = -options.keyTopHeight;
        addLead(builder, "PowerLead", {0.42f, -0.02f, -0.214f}, {0.47f, floor, -0.40f}, parts.instrument);
        addLead(builder, "AudioLead", {0.33f, -0.02f, -0.214f}, {0.25f, floor, -0.44f}, parts.instrument);
        addLead(builder, "AudioLead", {0.30f, -0.02f, -0.214f}, {0.12f, floor, -0.42f}, parts.instrument);
    }

    return parts;
}
} // namespace Avenger::Props
