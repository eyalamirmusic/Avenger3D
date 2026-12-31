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
const auto ink = hex(0xe4e6e6);

constexpr auto deskHeightBelowKeys = 0.074f;

// Where the two instruments stand, along the station's own depth: the player's
// side is -Z.
constexpr auto lowerZ = -0.205f;
constexpr auto upperZ = 0.115f;

std::string numbered(const std::string& name, int number)
{
    return name + "-" + std::to_string(number);
}

// An app that plays a violet night sky: two rows of outlined keys over stars.
Canvas starKeyboard()
{
    auto app = Canvas {1536, 1152, 1.5f};
    app.clear(hex(0x0c0a2c));
    app.fillRect(app.getBounds(),
                 Paint::radial({560.f, 470.f},
                               620.f,
                               {{0.f, hex(0xd9d2ff)},
                                {0.12f, hex(0x9a86f5)},
                                {0.45f, hex(0x4a35b8)},
                                {1.f, hex(0x120d42)}}));

    // Stars where the golden ratio puts them.
    for (int i = 0; i < 260; ++i)
    {
        auto n = static_cast<float>(i);
        auto x = 1024.f * std::fmod(n * 0.618034f, 1.f);
        auto y = 768.f * std::fmod(n * 0.754878f, 1.f);
        app.fillCircle({x, y}, 0.7f + 1.6f * std::fmod(n * 0.37f, 1.f), hex(0xffffff, 0.75f));
    }

    app.fillRect({0.f, 0.f, 1024.f, 118.f}, hex(0x120e38, 0.8f));
    const char* titles[] = {"SOUNDS", "SCALE", "LAYERS", "TEMPO"};

    for (int i = 0; i < 4; ++i)
    {
        auto x = 90.f + 150.f * static_cast<float>(i) + (i > 1 ? 230.f : 0.f);
        app.strokeRoundedRect({x - 58.f, 22.f, 116.f, 64.f}, 12.f, 3.f, hex(0xf6f2ff));
        app.drawText(titles[i], {x, 54.f}, 22.f, hex(0xf6f2ff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    }

    app.fillCircle({430.f, 54.f}, 34.f, hex(0xff5fa8));
    app.fillCircle({430.f, 54.f}, 14.f, hex(0xffe1ee));

    const std::uint32_t dots[] = {0xff5b5b, 0xffa04d, 0xffe14d, 0x7fe05a, 0x4dd7e0, 0x5a8cff, 0xb56bff, 0xff6bd0};

    for (int i = 0; i < 16; ++i)
        app.fillCircle({62.f + 60.f * static_cast<float>(i), 152.f}, 17.f, hex(dots[i % 8]));

    for (int row = 0; row < 2; ++row)
    {
        auto y = 196.f + 286.f * static_cast<float>(row);
        constexpr auto width = 1024.f / 12.f;

        for (int i = 0; i < 12; ++i)
        {
            auto key = Box2 {static_cast<float>(i) * width, y, width, 272.f};
            auto isDown = (row == 0 && i == 5) || (row == 1 && (i == 6 || i == 8));

            if (isDown)
                app.fillRoundedRect(key.inset(4.f), 8.f, hex(0xffffff, 0.7f));

            app.strokeRoundedRect(key.inset(3.f), 8.f, 4.f, hex(0xe9e4ff));
        }

        for (int i = 0; i < 12; ++i)
        {
            auto step = i % 7;

            if (step == 2 || step == 6)
                continue;

            auto x = static_cast<float>(i + 1) * width;
            auto key = Box2 {x - 25.f, y, 50.f, 162.f};
            app.fillRoundedRect(key, 7.f, hex(0x0d0930, 0.85f));
            app.strokeRoundedRect(key, 7.f, 4.f, hex(0xe9e4ff));
        }
    }

    return app;
}

// The analogue synthesiser.
constexpr auto synthKeys = 26.f * 0.0235f;
constexpr auto wheelsWidth = 0.112f;
constexpr auto synthInner = synthKeys + wheelsWidth + 0.013f;
constexpr auto cheekWidth = 0.050f;
constexpr auto synthWidth = synthInner + 2.f * cheekWidth;
constexpr auto synthBottom = -0.062f;
constexpr auto synthKeysBack = 0.050f;

// Its panel rises from here, behind a level strip above the keys.
constexpr auto riseZ = 0.004f;
constexpr auto riseY = 0.022f;
constexpr auto crestZ = -0.172f;
constexpr auto crestY = 0.196f;

void addSynthCase(StageBuilder& builder, NodeHandle parent)
{
    auto black = builder.material(Materials::powderCoat(builder));
    auto silver = builder.material(Materials::powderCoat(builder, {0.17f, 0.175f, 0.185f}));

    auto body = roundedOutline({{0.044f, -0.034f},
                                {0.044f, 0.019f},
                                {riseZ, riseY},
                                {crestZ, crestY},
                                {-0.200f, crestY - 0.004f},
                                {-0.205f, synthBottom + 0.002f},
                                {-0.15f, synthBottom + 0.002f},
                                {-0.15f, -0.034f}},
                               0.004f,
                               4);
    builder.add("Body", alongKeys(body, synthInner), black, {}, parent);
    builder.add("Chassis",
                alongKeys({{-0.18f, synthBottom},
                           {0.194f, synthBottom},
                           {0.206f, -0.050f},
                           {0.206f, -0.0215f},
                           {0.2025f, -0.0215f},
                           {0.2025f, -0.0345f},
                           {-0.18f, -0.0345f}},
                          synthInner),
                black,
                {},
                parent);

    // Thick curved cheeks: level past the keys, sweeping up beside the panel.
    auto cheek = Vector<Vec2> {{-0.200f, synthBottom - 0.006f},
                               {0.180f, synthBottom - 0.006f}};
    auto front = smoothCurve(Vector<Vec2> {{0.206f, -0.062f},
                                          {0.218f, -0.045f},
                                          {0.221f, -0.018f},
                                          {0.217f, 0.004f},
                                          {0.202f, 0.014f}},
                             8);
    auto sweepUp = smoothCurve(Vector<Vec2> {{0.120f, 0.0205f},
                                            {0.060f, 0.032f},
                                            {0.014f, 0.062f},
                                            {-0.045f, 0.120f},
                                            {-0.105f, 0.178f},
                                            {-0.140f, 0.203f},
                                            {-0.172f, 0.212f}},
                               10);
    auto back = smoothCurve(Vector<Vec2> {{-0.203f, 0.209f},
                                         {-0.217f, 0.196f},
                                         {-0.221f, 0.170f},
                                         {-0.221f, -0.040f},
                                         {-0.215f, -0.060f}},
                            6);

    for (const auto* run: {&front, &sweepUp, &back})
        for (auto point: *run)
            cheek.add(point);

    auto emblem = Canvas {512, 512, 1.f};
    emblem.clear(hex(0x9a9da2, 0.f));
    emblem.strokeCircle({256.f, 256.f}, 222.f, 26.f, hex(0x26282b));
    emblem.drawCurve({{96.f, 256.f}, {150.f, 150.f}, {216.f, 256.f}, {256.f, 340.f}, {300.f, 256.f}, {360.f, 160.f}, {416.f, 256.f}}, 30.f, hex(0x26282b));
    auto emblemInk = decalMaterial(builder, "Synth emblem", emblem, 0.4f);

    for (auto end: {-1.f, 1.f})
    {
        builder.add("Cheek",
                    alongKeys(cheek, cheekWidth, 0.009f),
                    silver,
                    at({end * 0.5f * (synthInner + cheekWidth), 0.f, 0.f}),
                    parent);
        builder.add("Emblem",
                    makePanel(0.036f, 0.036f),
                    emblemInk,
                    at({end * (0.5f * synthWidth + 0.0006f), -0.024f, 0.176f}, turnY(90.f * end)),
                    parent);
    }

    // The gap between the treble key and the cheek.
    builder.add("KeyBlock",
                roundedBox({0.0045f, 0.034f, 0.155f}, 0.001f),
                black,
                at({0.5f * synthInner - 0.0024f, -0.0165f, 0.1265f}),
                parent);
}

void addSynthWheels(StageBuilder& builder, KeyboardParts& synth)
{
    auto black = builder.material(Materials::powderCoat(builder));
    auto x = -0.5f * synthInner + 0.5f * wheelsWidth + 0.002f;
    auto deck = ControlPanel {
        builder, synth, "Synth wheels", {wheelsWidth * 1000.f, 158.f}, at({x, 0.0036f, 0.1255f}), 5.f};
    builder.add("WheelDeck",
                roundedBox({wheelsWidth, 0.036f, 0.160f}, 0.002f),
                black,
                at({0.f, -0.0186f, 0.f}),
                deck.getNode());
    deck.canvas.clear(hex(0x111113));

    auto clear = Materials::glossyPlastic(builder, {0.10f, 0.10f, 0.11f});
    auto wheelHandle = builder.mesh(
        "SynthWheel",
        transformed(lathe({{0.f, -0.0085f}, {0.027f, -0.0085f}, {0.029f, 0.f}, {0.027f, 0.0085f}, {0.f, 0.0085f}},
                          {.segments = 72, .edge = 0.0015f}),
                    at({}, turnZ(90.f))),
        builder.material(std::move(clear)));

    for (int i = 0; i < 2; ++i)
    {
        const char* names[] = {"pitch-wheel", "mod-wheel"};
        const char* labels[] = {"PITCH", "MOD"};
        auto place = Vec2 {34.f + 42.f * static_cast<float>(i), 66.f};
        deck.canvas.fillRoundedRect({place.x - 12.f, place.y - 31.f, 24.f, 62.f}, 4.f, hex(0x020202));
        deck.label(labels[i], {place.x, 106.f}, 4.f, ink);
        auto node = builder.add(names[i], wheelHandle, at(deck.point(place, -16.f)), deck.getNode());
        builder.add(numbered("WheelNotch", i + 1),
                    chamferedBox({0.015f, 0.0008f, 0.0022f}, 0.0002f),
                    builder.material(Materials::mattePlastic(builder, {0.7f, 0.7f, 0.68f})),
                    at({0.f, 0.0288f, 0.f}),
                    node);
        deck.addControl(names[i], ControlKind::Wheel, node, {0.f, 0.029f, 0.f});
    }

    deck.button("octave-down", {34.f, 128.f}, {16.f, 9.f}, CapColour::Black, "OCT -");
    deck.button("octave-up", {76.f, 128.f}, {16.f, 9.f}, CapColour::Black, "OCT +");
    deck.finish(Materials::powderCoat(builder));
}

void addSynthPanel(StageBuilder& builder, KeyboardParts& synth)
{
    auto run = Vec2 {riseZ - crestZ, crestY - riseY};
    auto depth = 1000.f * std::sqrt(run.x * run.x + run.y * run.y) - 7.f;
    auto tilt = std::atan2(run.y, run.x) * 180.f / std::numbers::pi_v<float>;
    auto width = 1000.f * synthInner - 2.f;
    auto out = normalize(Vec3 {0.f, run.x, run.y}) * 0.0005f;
    auto panel = ControlPanel {
        builder,
        synth,
        "Synth panel",
        {width, depth},
        at(Vec3 {0.f, 0.5f * (riseY + crestY), 0.5f * (riseZ + crestZ)} + out, turnX(tilt)),
        5.f};
    panel.canvas.clear(hex(0x0f0f11));

    struct Section
    {
        const char* title;
        float x, width;
        int columns;
        const char* names[12];
    };

    const Section sections[] = {
        {"CONTROLLERS", 8.f, 112.f, 3, {"RATE", "SYNC", "AMOUNT", "SHAPE", "SOURCE", "DEST", "RATE", "PEDAL", "AMOUNT", "GLIDE", "TUNE", "TOUCH"}},
        {"OSCILLATORS", 124.f, 152.f, 4, {"OCTAVE", "WAVE", "FREQ 2", "FREQ 3", "OCTAVE", "WAVE", "SYNC", "FM", "OCTAVE", "WAVE", "FINE", "TRACK"}},
        {"MIXER", 382.f, 74.f, 2, {"OSC 1", "OSC 2", "OSC 3", "NOISE", "INPUT", "FEED"}},
        {"FILTERS", 460.f, 76.f, 2, {"CUTOFF", "SPACE", "RES", "KB AMT", "ENV", "POLES"}},
        {"ENVELOPES", 540.f, 112.f, 3, {"ATTACK", "DECAY", "SUSTAIN", "RELEASE", "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "GATE", "AMOUNT", "LOOP", "HOLD"}}};

    auto number = 0;

    for (const auto& section: sections)
    {
        auto box = Box2 {section.x, 8.f, section.width, depth - 24.f};
        panel.canvas.strokeRoundedRect(box, 3.f, 0.8f, ink);
        panel.label(section.title, {box.centre().x, 15.f}, 4.6f, ink);
        auto rows = section.columns == 2 ? 3 : section.columns == 4 ? 3 : 4;
        auto stepX = section.width / static_cast<float>(section.columns);
        auto stepY = (box.height - 16.f) / static_cast<float>(rows);

        for (int i = 0; i < rows * section.columns; ++i)
        {
            auto place = Vec2 {section.x + stepX * (static_cast<float>(i % section.columns) + 0.5f),
                               25.f + stepY * (static_cast<float>(i / section.columns) + 0.32f)};
            panel.knob(numbered("synth-knob", ++number),
                       place,
                       {.diameter = 18.f, .height = 15.f, .ticks = 11, .isSkirted = true},
                       section.names[i]);
        }

        // Dividers between the rows, as on a wiring diagram.
        for (int row = 1; row < rows; ++row)
        {
            auto y = 19.f + stepY * static_cast<float>(row) + 2.f;
            panel.canvas.drawLine({section.x + 4.f, y}, {section.x + section.width - 4.f, y}, 0.35f, ink.withAlpha(0.6f));
        }
    }

    // Centre: the two square buttons in a pale block, over a small display.
    panel.canvas.strokeRoundedRect({280.f, 8.f, 98.f, depth - 24.f}, 3.f, 0.8f, ink);
    panel.canvas.fillRoundedRect({287.f, 16.f, 84.f, 46.f}, 3.f, hex(0xb9bcb8));
    panel.button("mode-square-1", {309.f, 36.f}, {26.f, 24.f}, CapColour::White);
    panel.button("mode-square-2", {349.f, 36.f}, {26.f, 24.f}, CapColour::White);
    panel.label("EDIT", {309.f, 55.f}, 4.f, hex(0x18181a));
    panel.label("PLAY", {349.f, 55.f}, 4.f, hex(0x18181a));

    auto text = Canvas {512, 192, 1.f};
    text.clear(hex(0x0b2c63));
    text.drawText("PRESET 041", {20.f, 70.f}, 50.f, hex(0xcfe6ff), {.bold = true});
    text.drawText("Violet Lead", {20.f, 148.f}, 56.f, hex(0xffffff), {.bold = true});
    panel.display("Synth display", {289.f, 72.f, 80.f, 30.f}, text, 0.9f);

    for (int i = 0; i < 4; ++i)
    {
        const char* names[] = {"-", "+", "ENTER", "BACK"};
        panel.button(numbered("menu", i + 1), {297.f + 21.5f * static_cast<float>(i), 118.f}, {14.f, 9.f}, CapColour::Black, names[i]);
    }

    panel.knob("value", {329.f, 158.f}, {.diameter = 34.f, .height = 17.f, .ticks = 0, .isSkirted = false}, "VALUE");

    // The output block at the treble end, with its large socket.
    auto right = width - 40.f;
    panel.canvas.strokeRoundedRect({656.f, 8.f, width - 664.f, depth - 24.f}, 3.f, 0.8f, ink);
    panel.label("OUTPUT", {right, 15.f}, 4.6f, ink);
    panel.knob("volume", {right, 48.f}, {.diameter = 24.f, .height = 17.f, .ticks = 11, .isSkirted = true}, "VOLUME");
    panel.button("glide-switch", {right, 92.f}, {12.f, 16.f}, CapColour::White, "GLIDE");
    panel.button("release-switch", {right, 128.f}, {12.f, 16.f}, CapColour::White, "RELEASE");
    panel.lamp({right, 150.f}, {1.f, 0.1f, 0.05f}, true);
    auto socket = panel.point({right, depth - 46.f}, 0.5f);
    builder.add("SynthSocket",
                torus(0.0078f, 0.0026f),
                builder.material(Materials::nickel(builder)),
                at(socket),
                panel.getNode());
    panel.canvas.fillCircle({right, depth - 46.f}, 7.f, hex(0x000000));
    panel.label("PHONES", {right, depth - 32.f}, 4.f, ink);

    for (auto x: {4.f, width - 4.f})
        for (auto y: {4.f, depth - 8.f})
            panel.screw({x, y});

    panel.finish(Materials::powderCoat(builder));

    auto strip = Canvas {1024, 64, 4.f};
    strip.clear(hex(0x111113));
    strip.drawText("analogue", {128.f, 8.f}, 13.f, hex(0xf2f2ee), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    auto level = std::atan2(riseY - 0.019f, 0.044f - riseZ) * 180.f / std::numbers::pi_v<float>;
    builder.add("Name strip",
                makePanel(0.256f, 0.016f),
                printMaterial(builder, "Synth name", strip, 0.42f),
                at({0.05f, 0.0212f, 0.0225f}, turnX(level - 90.f)),
                synth.instrument);
}

KeyboardParts addSynth(StageBuilder& builder, float keyTopHeight, NodeHandle root)
{
    auto synth = KeyboardParts {};
    synth.root = root;
    synth.instrument = builder.group(
        "AnalogueSynth", at({0.f, keyTopHeight, upperZ}, turnY(180.f)), root);
    synth.size = {synthWidth, 0.280f, 0.442f};

    addSynthCase(builder, synth.instrument);
    giveKeys(builder,
             synth,
             {.lowestNote = 41, .highestNote = 84, .feltColour = {0.02f, 0.02f, 0.022f}},
             {0.5f * (synthInner - synthKeys) - 0.005f, 0.f, synthKeysBack});
    addSynthWheels(builder, synth);
    addSynthPanel(builder, synth);
    return synth;
}

KeyboardParts addLowerKeyboard(StageBuilder& builder, float keyTopHeight, NodeHandle root)
{
    constexpr auto width = 1.2f;
    constexpr auto keysWidth = 43.f * 0.0235f;
    constexpr auto low = -0.062f;

    auto lower = KeyboardParts {};
    lower.root = root;
    lower.instrument = builder.group(
        "LowerKeyboard", at({0.f, keyTopHeight, lowerZ}, turnY(180.f)), root);
    lower.size = {width, 0.092f, 0.341f};

    auto matt = builder.material(evenBlack(builder, 0.45f));
    auto body = roundedOutline({{0.013f, -0.034f},
                                {0.013f, 0.015f},
                                {-0.165f, 0.018f},
                                {-0.170f, low + 0.002f},
                                {-0.12f, low + 0.002f},
                                {-0.12f, -0.034f}},
                               0.005f,
                               5);
    builder.add("Body", alongKeys(body, width - 0.02f), matt, {}, lower.instrument);
    builder.add("Chassis",
                alongKeys({{-0.15f, low},
                           {0.160f, low},
                           {0.171f, -0.052f},
                           {0.171f, -0.0215f},
                           {0.168f, -0.0215f},
                           {0.168f, -0.0345f},
                           {-0.15f, -0.0345f}},
                          width - 0.02f),
                matt,
                {},
                lower.instrument);

    constexpr auto end = 0.5f * (width - keysWidth) - 0.001f;

    for (auto side: {-1.f, 1.f})
        builder.add("End",
                    roundedBox({end, 0.0645f, 0.172f}, 0.006f, 4),
                    matt,
                    at({side * 0.5f * (width - end), -0.0285f, 0.0865f}),
                    lower.instrument);

    giveKeys(builder,
             lower,
             {.lowestNote = 28, .highestNote = 100, .feltColour = {0.02f, 0.02f, 0.022f}},
             {0.f, 0.f, 0.019f});

    auto panel = ControlPanel {builder,
                               lower,
                               "Lower panel",
                               {1170.f, 164.f},
                               at({0.f, 0.0169f, -0.076f}, turnX(0.97f)),
                               3.f};
    panel.canvas.clear(hex(0x0c0c0e));

    // Two grey blocks of small white keys, and the slider beside them.
    for (int block = 0; block < 2; ++block)
    {
        auto x = 788.f + 120.f * static_cast<float>(block);
        panel.canvas.fillRoundedRect({x, 34.f, 114.f, 96.f}, 3.f, hex(0x83837d));
        panel.canvas.strokeRoundedRect({x + 2.f, 36.f, 110.f, 92.f}, 2.f, 0.8f, hex(0x2a2a2a));

        for (int i = 0; i < 8; ++i)
        {
            auto place = Vec2 {x + 21.f + 24.f * static_cast<float>(i % 4),
                               i < 4 ? 64.f : 104.f};
            panel.button(numbered("rhythm", block * 8 + i + 1), place, {19.f, 11.f}, CapColour::White);
            panel.label(std::to_string(block * 8 + i + 1), place + Vec2 {0.f, -12.f}, 5.f, hex(0x18181a));
        }
    }

    panel.slider("lower-volume", {1054.f, 82.f}, 72.f, 0.65f, "VOLUME");
    panel.slider("lower-balance", {1086.f, 82.f}, 72.f, 0.4f, "BALANCE");

    for (int i = 0; i < 12; ++i)
        panel.button(numbered("voice", i + 1), {150.f + 38.f * static_cast<float>(i), 96.f}, {22.f, 9.f}, CapColour::Black, numbered("VOICE", i + 1));

    panel.finish(evenBlack(builder, 0.45f));
    return lower;
}

NodeHandle addDesk(StageBuilder& builder, float height, float synthFeet, NodeHandle root)
{
    auto desk = builder.group("Desk", {}, root);
    auto top = builder.material(Materials::paintedWall(builder, {0.022f, 0.021f, 0.022f}, 0.15f, 0.45f));
    builder.add("DeskTop", roundedBox({1.5f, 0.030f, 0.8f}, 0.004f), top, at({0.f, height - 0.015f, 0.f}), desk);

    for (auto side: {-1.f, 1.f})
    {
        auto x = 0.70f * side;
        addSquareTube(builder, "DeskLeg", {x, 0.004f, -0.33f}, {x, height - 0.034f, -0.33f}, 0.04f, desk);
        addSquareTube(builder, "DeskLeg", {x, 0.004f, 0.33f}, {x, height - 0.034f, 0.33f}, 0.04f, desk);
        addSquareTube(builder, "DeskRail", {x, height - 0.055f, -0.30f}, {x, height - 0.055f, 0.30f}, 0.03f, desk);

        // The rack that carries the synthesiser over the lower keyboard.
        auto rack = 0.33f * side;
        addSquareTube(builder, "RackPost", {rack, height + 0.002f, 0.30f}, {rack, synthFeet - 0.016f, 0.30f}, 0.03f, desk);
        addSquareTube(builder, "RackArm", {rack, synthFeet - 0.016f, 0.335f}, {rack, synthFeet - 0.016f, -0.035f}, 0.03f, desk);
        addSquareTube(builder, "RackBrace", {rack, synthFeet - 0.17f, 0.30f}, {rack, synthFeet - 0.03f, 0.12f}, 0.022f, desk);
        addSquareTube(builder, "RackFoot", {rack, height + 0.016f, 0.36f}, {rack, height + 0.016f, 0.02f}, 0.03f, desk);
    }

    addSquareTube(builder, "DeskBar", {-0.68f, height * 0.4f, 0.33f}, {0.68f, height * 0.4f, 0.33f}, 0.03f, desk);
    return desk;
}
} // namespace

SynthStationParts addSynthStation(StageBuilder& builder,
                                  const SynthStationOptions& options,
                                  const TRS& placement,
                                  NodeHandle parent)
{
    auto parts = SynthStationParts {};
    parts.root = builder.group("SynthStation", placement, parent);
    parts.lower = addLowerKeyboard(builder, options.lowerKeyTopHeight, parts.root);
    parts.synth = addSynth(builder, options.upperKeyTopHeight, parts.root);

    // He leans over the lower keyboard to reach the one above.
    parts.lower.playerPosition = {0.f, 0.f, lowerZ - 0.42f};
    parts.synth.playerPosition = parts.lower.playerPosition;

    if (options.desk)
        parts.desk = addDesk(builder,
                             options.lowerKeyTopHeight - deskHeightBelowKeys,
                             options.upperKeyTopHeight + synthBottom - 0.006f,
                             parts.root);

    auto rubber = builder.material(Materials::rubber(builder));

    for (auto x: {-0.52f, 0.52f})
        for (auto z: {-0.11f, 0.11f})
            builder.add("Foot", frustum(0.012f, 0.011f, 0.012f, {.edge = 0.0015f, .segments = 24}), rubber, at({x, -0.062f, z}, turnX(180.f)), parts.lower.instrument);

    if (options.tablet)
    {
        // From the panel's edge down over the black keys.
        auto tilt = 1.2f;
        parts.tablet = addTablet(builder,
                                 "MusicTablet",
                                 starKeyboard(),
                                 1.3f,
                                 at({0.075f, 0.0175f, 0.052f}, turnX(tilt)),
                                 parts.lower.instrument);
        parts.tabletCentre =
            pointInRoot(builder, parts.tablet, parts.root, {0.f, 0.0085f, 0.f});
    }

    return parts;
}
} // namespace Avenger::Props
