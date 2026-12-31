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
constexpr auto innerWidth = 1.032f;
constexpr auto cheekWidth = 0.024f;
constexpr auto totalWidth = innerWidth + 2.f * cheekWidth;
constexpr auto keysBack = 0.023f;
constexpr auto bottom = -0.062f;
constexpr auto rear = -0.175f;

// The panel's print; its strip nearest the keys carries only screws.
constexpr auto panelWidth = 1032.f;
constexpr auto panelDepth = 175.f;
constexpr auto blockTop = 36.f;
constexpr auto blockHeight = 127.f;

// The same red twice: linear for the case, sRGB for the print.
constexpr auto crimson = Vec3 {0.1f, 0.015f, 0.017f};
const auto redInk = hex(0x592123);
const auto navy = hex(0x383a4e);
const auto slate = hex(0x858c9a);
const auto cream = hex(0xeadfc4);
const auto darkInk = hex(0x1b2036);

constexpr auto redGlow = Vec3 {1.f, 0.07f, 0.03f};
constexpr auto greenGlow = Vec3 {0.25f, 1.f, 0.2f};
constexpr auto amberGlow = Vec3 {1.f, 0.55f, 0.06f};

void section(ControlPanel& panel,
             float x,
             float width,
             const Rgba& colour,
             const std::string& title = {})
{
    panel.canvas.fillRoundedRect({x, blockTop, width, blockHeight}, 1.5f, colour);

    if (title.empty())
        return;

    panel.canvas.fillRect({x, blockTop, width, 5.5f}, cream);
    panel.label(title, {x + 0.5f * width, blockTop + 2.8f}, 2.8f, darkInk);
}

std::string numbered(const std::string& name, int number)
{
    return name + "-" + std::to_string(number);
}

void smallPrint(ControlPanel& panel,
                const std::string& text,
                const Vec2& position,
                const Rgba& ink = cream)
{
    panel.label(text, position, 1.9f, ink);
}

// The cream block at a section's top: its level, and what switches it on.
void addLevelBlock(ControlPanel& panel, float x, const std::string& name)
{
    auto centre = x + 17.f;
    panel.canvas.fillRoundedRect({x, blockTop, 34.f, 52.f}, 2.f, cream);
    panel.canvas.fillCircle({centre, 55.f}, 11.5f, hex(0x14151a));
    panel.knob(name + "-level",
               {centre, 55.f},
               {.diameter = 17.f, .height = 15.f, .isSkirted = true});
    panel.button(name + "-on", {centre, 78.f}, {13.f, 7.f});
    smallPrint(panel, "ON", {centre, 84.8f}, darkInk);

    for (int i = 0; i < 3; ++i)
        panel.lamp({x + 11.f + 6.f * static_cast<float>(i), 70.5f}, redGlow, i == 0);
}

// Lamps under each other, each with what it stands for.
void addChoices(ControlPanel& panel,
                const Vec2& position,
                std::initializer_list<const char*> names,
                int chosen)
{
    auto y = position.y;
    auto index = 0;

    for (const auto* name: names)
    {
        panel.lamp({position.x, y}, redGlow, index++ == chosen);
        smallPrint(panel, name, {position.x + 8.f, y});
        y += 5.f;
    }
}

void divider(ControlPanel& panel, float x, float top, float height)
{
    panel.canvas.fillRect({x - 0.4f, top, 0.8f, height}, cream);
}

void addDigits(ControlPanel& panel,
               const std::string& name,
               const Box2& box,
               const std::string& text)
{
    auto digits = Canvas {static_cast<int>(12.f * box.width),
                          static_cast<int>(12.f * box.height),
                          12.f};
    digits.clear(hex(0x1c0405));
    digits.drawText(text,
                    {0.5f * box.width, 0.5f * box.height},
                    0.9f * box.height,
                    hex(0xff3322),
                    {.align = TextAlign::Centre,
                     .anchor = TextAnchor::Middle,
                     .bold = true});
    panel.display(name, box, digits, 0.9f);
}

// A silver half disc to push sideways, and the wheel beside it.
void addPitchAndWheel(StageBuilder& builder, ControlPanel& panel)
{
    auto silver = builder.material(Materials::brushedAluminium(builder));
    constexpr auto centre = Vec2 {90.f, 94.f};
    panel.canvas.fillCircle(centre, 23.f, hex(0x3a0a0c));
    panel.canvas.fillCircle(centre, 21.5f, hex(0x0a0a0c));

    auto stick =
        builder.group("pitch-stick", at(panel.point(centre, 1.f)), panel.getNode());
    auto half = Vector<Vec2> {};

    for (int i = 0; i <= 32; ++i)
    {
        auto angle = std::numbers::pi_v<float> * static_cast<float>(i) / 32.f;
        half.add({0.020f * std::cos(angle), 0.020f * std::sin(angle)});
    }

    builder.add("pitch-stick disc",
                transformed(extrude(half, 0.007f, {.edge = 0.0016f}),
                            at({0.f, 0.0035f, 0.f}, turnX(-90.f))),
                silver,
                {},
                stick);
    builder.add("pitch-stick grip",
                roundedBox({0.007f, 0.011f, 0.030f}, 0.003f, 4),
                silver,
                at({0.f, 0.010f, -0.004f}),
                stick);
    panel.addControl("pitch-stick", ControlKind::Wheel, stick, {0.f, 0.0155f, 0.004f});
    smallPrint(panel, "PITCH", {90.f, 121.f});

    panel.canvas.fillRoundedRect({38.5f, 41.f, 15.f, 42.f}, 2.5f, hex(0x060607));
    auto amber = Materials::glossyPlastic(builder, {0.72f, 0.36f, 0.09f});
    amber.emissiveFactor = {1.f, 0.42f, 0.08f};
    amber.emissiveStrength = 0.12f;
    auto wheel = builder.add(
        "mod-wheel",
        transformed(lathe({{0.f, -0.0055f},
                           {0.022f, -0.0055f},
                           {0.0235f, 0.f},
                           {0.022f, 0.0055f},
                           {0.f, 0.0055f}},
                          {.segments = 64, .edge = 0.001f}),
                    at({}, turnZ(90.f))),
        builder.material(std::move(amber)),
        at(panel.point({46.f, 62.f}, -11.f)),
        panel.getNode());
    panel.addControl("mod-wheel", ControlKind::Wheel, wheel, {0.f, 0.0235f, 0.f});
    smallPrint(panel, "MOD", {46.f, 88.f});
    panel.knob("master-level", {168.5f, 44.f}, {.ticks = 11});
    smallPrint(panel, "MASTER LEVEL", {168.5f, 55.f});
}

// How far the drawbars' lights lie below their place on the panel, to be unseen.
constexpr auto lightsSunk = 0.004f;

// Gives the drawbars' lights.
NodeHandle addOrgan(StageBuilder& builder, ControlPanel& panel)
{
    // The cabinet's own controls, boxed on the bare red.
    panel.canvas.strokeRoundedRect({157.f, 62.f, 23.f, 100.f}, 1.f, 0.8f, cream);
    panel.canvas.fillRect({157.f, 62.f, 23.f, 6.f}, cream);
    panel.label("ROTOR", {168.5f, 65.2f}, 2.8f, darkInk);
    panel.knob("rotary-drive", {168.5f, 82.f}, {.ticks = 9});
    smallPrint(panel, "DRIVE", {168.5f, 93.f});
    panel.button("rotary-on", {168.5f, 105.f}, {13.f, 7.f}, CapColour::Grey);
    smallPrint(panel, "ON", {168.5f, 111.5f});
    panel.button("rotary-stop", {168.5f, 127.f}, {13.f, 7.f});
    smallPrint(panel, "STOP", {168.5f, 120.f});
    panel.button("rotary-fast", {168.5f, 149.f}, {13.f, 7.f});
    smallPrint(panel, "FAST", {168.5f, 142.f});

    constexpr auto left = 184.f;
    section(panel, left, 176.f, navy, "ORGAN");
    addLevelBlock(panel, left, "organ");
    smallPrint(panel, "OCTAVE", {left + 17.f, 92.f});
    panel.button("organ-octave-down", {left + 9.f, 99.f}, {13.f, 7.f});
    panel.button("organ-octave-up", {left + 25.f, 99.f}, {13.f, 7.f});
    panel.button("organ-preset", {left + 15.f, 152.f}, {13.f, 7.f});
    smallPrint(panel, "PRESET", {left + 15.f, 145.f});

    addChoices(panel, {left + 41.f, 47.f}, {"CLEAN", "WARM", "WORN"}, -1);
    panel.button("organ-model", {left + 47.f, 67.f}, {13.f, 7.f});
    smallPrint(panel, "MODEL", {left + 47.f, 74.f});
    divider(panel, left + 65.f, 44.f, 34.f);

    for (int i = 0; i < 6; ++i)
        panel.lamp({left + 82.f + 8.f * static_cast<float>(i % 3),
                    50.f + 6.f * static_cast<float>(i / 3)},
                   redGlow,
                   false);

    panel.button("vibrato-type", {left + 73.f, 55.f}, {7.f, 13.f});
    panel.button("vibrato", {left + 85.f, 71.f}, {13.f, 7.f}, CapColour::Grey);
    smallPrint(panel, "VIBRATO", {left + 90.f, 45.f});
    divider(panel, left + 105.f, 44.f, 34.f);

    const char* clicks[] = {"SOFT", "FAST", "THIRD"};

    for (int i = 0; i < 3; ++i)
    {
        auto x = left + 119.f + 20.f * static_cast<float>(i);
        panel.button(numbered("percussion", i + 1), {x, 56.f}, {13.f, 7.f});
        smallPrint(panel, clicks[i], {x, 48.f});
    }

    panel.button("percussion-on", {left + 139.f, 71.f}, {13.f, 7.f}, CapColour::Grey);
    smallPrint(panel, "PERCUSSION", {left + 158.f, 71.f});

    // A pale strip of nine lamps for every drawbar. The glowing ones are windows
    // onto one picture, laid over the print.
    constexpr auto pitch = 14.7f;
    constexpr auto firstBar = left + 45.f;
    constexpr auto strip = Vec2 {8.6f, 47.f};
    constexpr int settings[] = {8, 8, 8, 0, 0, 0, 0, 0, 0};
    constexpr bool isPale[] = {
        false, false, true, true, false, true, false, false, true};
    const char* pipes[] = {
        "16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'"};
    const auto pale = hex(0x858c9a);
    const auto dim = hex(0x646b7c);
    auto lights = Canvas {9 * 48, 9 * 32, 1.f};
    auto strips = EACPModels::Primitive {};
    lights.clear(pale);

    for (int bar = 0; bar < 9; ++bar)
    {
        auto column = static_cast<float>(bar);
        auto x = firstBar + pitch * column;

        constexpr auto top = 108.f - 0.5f * strip.y;
        panel.canvas.fillRect({x - 0.5f * strip.x, top, strip.x, strip.y}, pale);

        for (int step = 0; step < 9; ++step)
        {
            auto along = static_cast<float>(step);
            panel.canvas.fillRoundedRect(
                {x - 2.8f, top + strip.y * (along + 0.16f) / 9.f, 5.6f, 3.5f}, 0.8f, dim);
            lights.fillRoundedRect({48.f * column + 9.f, 32.f * along + 5.f, 30.f, 22.f},
                                   5.f,
                                   step < settings[bar] ? hex(0xff3f5c) : dim);
        }

        auto window = makePanel(strip.x * 0.001f, strip.y * 0.001f);

        for (auto& vertex: window.vertices)
            vertex.uv0.x = (column + vertex.uv0.x) / 9.f;

        append(strips,
               transformed(std::move(window),
                           at(panel.point({x, 108.f}, 0.4f), turnX(-90.f))));

        smallPrint(panel, pipes[bar], {x, 81.f});
        auto cap = isPale[bar] ? CapColour::Grey : CapColour::Black;
        panel.button(numbered("drawbar-up", bar + 1), {x, 137.f}, {12.5f, 8.f}, cap);
        panel.button(numbered("drawbar-down", bar + 1), {x, 148.f}, {12.5f, 8.f}, cap);
    }

    return builder.add("drawbar-lights",
                       std::move(strips),
                       screenMaterial(builder, toScreenImage(lights, "drawbar-lights", 1.f)),
                       at({0.f, -lightsSunk, 0.f}),
                       panel.getNode());
}

void addPiano(ControlPanel& panel)
{
    constexpr auto left = 360.f;
    section(panel, left, 58.f, mix(navy, slate, 0.2f), "PIANO");
    addLevelBlock(panel, left, "piano");
    smallPrint(panel, "OCTAVE", {left + 46.f, 46.f});
    panel.button("piano-octave-down", {left + 46.f, 53.f}, {13.f, 7.f});
    panel.button("piano-octave-up", {left + 46.f, 73.f}, {13.f, 7.f});
    smallPrint(panel, "SHIFT", {left + 46.f, 66.f});

    for (int i = 0; i < 2; ++i)
    {
        auto x = left + 12.f + 15.f * static_cast<float>(i);
        panel.button(numbered("piano-touch", i + 1), {x, 97.f}, {14.f, 7.5f});
        panel.lamp({x, 105.5f}, redGlow, true);
    }

    addChoices(panel,
               {left + 9.f, 118.f},
               {"GRAND", "UPRIGHT", "ELECTRIC", "CLAV", "HARPSI"},
               2);
    panel.button("piano-type", {left + 16.f, 150.f}, {13.f, 7.5f});
    addDigits(panel, "piano-number", {left + 37.f, 119.f, 9.f, 12.f}, "2");
    panel.button("piano-model", {left + 43.f, 150.f}, {13.f, 7.5f});
    smallPrint(panel, "TYPE", {left + 16.f, 157.5f});
    smallPrint(panel, "MODEL", {left + 43.f, 157.5f});

    for (int i = 0; i < 3; ++i)
        panel.lamp({left + 53.f, 120.f + 5.f * static_cast<float>(i)}, redGlow, false);
}

NodeHandle addProgramSection(ControlPanel& panel)
{
    auto picture = Canvas {480, 240, 1.f};
    picture.clear(hex(0xa9c4c9));
    picture.drawText("12", {36.f, 118.f}, 100.f, hex(0x14242c), {.bold = true});
    picture.drawText("GRAND+PAD", {170.f, 74.f}, 44.f, hex(0x14242c), {.bold = true});
    picture.drawText("STAGE SET", {170.f, 122.f}, 36.f, hex(0x14242c));
    picture.drawLine({30.f, 150.f}, {450.f, 150.f}, 4.f, hex(0x14242c));
    picture.drawText("SPLIT C4   KB 1-2", {36.f, 202.f}, 36.f, hex(0x14242c));
    auto display =
        panel.display("program-display", {431.f, 68.f, 46.f, 18.f}, picture, 1.4f);

    panel.knob("program-dial",
               {512.f, 73.f},
               {.diameter = 25.f, .height = 19.f, .isSkirted = false});
    panel.canvas.fillRect({500.f, 91.f, 32.f, 4.5f}, cream);
    smallPrint(panel, "PAGE", {516.f, 93.4f}, darkInk);
    panel.button("page-left", {510.f, 106.f}, {8.f, 14.f});
    panel.button("page-right", {522.f, 106.f}, {8.f, 14.f});

    // The rows that pick a program, each with its lamp.
    panel.canvas.fillRect({425.f, 92.f, 66.f, 4.5f}, cream);
    smallPrint(panel, "PROGRAM", {458.f, 94.4f}, darkInk);

    for (int i = 0; i < 10; ++i)
    {
        auto x = 431.f + 13.5f * static_cast<float>(i % 5);
        auto y = i < 5 ? 109.f : 127.f;
        panel.button(numbered("program", i + 1),
                     {x, y},
                     {12.f, 7.5f},
                     i > 6 ? CapColour::Grey : CapColour::Black);
        smallPrint(panel, std::to_string(i + 1), {x - 3.f, y - 8.f});
        panel.lamp({x + 3.f, y - 8.f}, redGlow, i == 2);
    }

    panel.canvas.fillRect({442.f, 138.f, 36.f, 4.5f}, cream);
    smallPrint(panel, "LIVE", {450.f, 140.4f}, darkInk);
    smallPrint(panel, "SPLIT", {470.f, 140.4f}, darkInk);

    for (int i = 0; i < 2; ++i)
    {
        auto x = 450.f + 20.f * static_cast<float>(i);
        panel.button(numbered("mode", i + 1), {x, 149.f}, {13.f, 7.5f});
        panel.lamp({x, 156.f}, redGlow, i == 0);
    }

    panel.canvas.fillRoundedRect({516.5f, 131.f, 14.f, 32.f}, 2.5f, cream);
    panel.button("shift", {523.5f, 147.f}, {8.f, 17.f});
    smallPrint(panel, "SHIFT", {523.5f, 134.5f}, darkInk);
    smallPrint(panel, "EXIT", {523.5f, 159.5f}, darkInk);
    return display;
}

void addSynth(ControlPanel& panel)
{
    constexpr auto left = 549.f;
    section(panel, left, 192.f, navy, "SYNTH");
    addLevelBlock(panel, left, "synth");

    // Navy along the bass side and the top, for what is set once a song.
    smallPrint(panel, "OCTAVE SHIFT", {left + 17.f, 92.f});
    panel.button("synth-octave-down", {left + 9.f, 99.f}, {13.f, 7.f});
    panel.button("synth-octave-up", {left + 25.f, 99.f}, {13.f, 7.f});
    addChoices(panel, {left + 5.f, 117.f}, {"LEAD", "PAD", "BASS"}, -1);
    addDigits(panel, "synth-number", {left + 19.f, 118.f, 13.f, 9.f}, "07");
    panel.button("sound-up", {left + 25.f, 142.f}, {13.f, 7.5f});
    panel.button("sound-down", {left + 25.f, 153.f}, {13.f, 7.5f});

    addChoices(panel, {left + 44.f, 47.f}, {"MONO", "LEGATO"}, -1);
    panel.button("voice", {left + 50.f, 62.f}, {13.f, 7.5f});
    divider(panel, left + 104.f, 44.f, 26.f);
    addChoices(panel, {left + 111.f, 46.f}, {"WHEEL", "TOUCH", "SLOW"}, -1);
    panel.button("synth-vibrato", {left + 117.f, 65.f}, {13.f, 7.5f});
    divider(panel, left + 134.f, 44.f, 26.f);

    // Slate for the sound itself: envelope, oscillator over filter, envelope.
    auto white = hex(0xf6f8fc);
    constexpr Box2 blocks[] = {{left + 36.f, 74.f, 21.f, 86.f},
                               {left + 59.f, 74.f, 105.f, 42.f},
                               {left + 59.f, 118.f, 105.f, 42.f},
                               {left + 166.f, 74.f, 22.f, 86.f}};
    const char* titles[] = {"MOD ENV", "OSCILLATOR", "FILTER", "AMP ENV"};

    for (int i = 0; i < 4; ++i)
    {
        panel.canvas.fillRoundedRect(blocks[i], 1.5f, slate);
        smallPrint(panel, titles[i], {blocks[i].centre().x, blocks[i].y + 3.f}, white);
    }

    constexpr auto style = KnobStyle {.diameter = 12.5f, .height = 16.f, .ticks = 11};
    const char* names[] = {"ATTACK", "DECAY", "SHAPE", "RESONANCE", "FREQ MOD",
                           "ATTACK", "DECAY", "GLIDE", "ARP RATE", "UNISON"};
    constexpr Vec2 places[] = {{left + 46.5f, 90.f},
                               {left + 46.5f, 133.f},
                               {left + 149.f, 96.f},
                               {left + 104.f, 139.f},
                               {left + 149.f, 139.f},
                               {left + 177.f, 90.f},
                               {left + 177.f, 133.f},
                               {left + 85.f, 55.f},
                               {left + 149.f, 55.f},
                               {left + 176.f, 55.f}};
    constexpr auto waveform = Vec2 {left + 117.f, 96.f};
    constexpr auto filter = Vec2 {left + 77.f, 140.f};

    for (int i = 0; i < 10; ++i)
    {
        panel.knob(numbered("synth-knob", i + 1), places[i], style);
        smallPrint(panel, names[i], places[i] + Vec2 {0.f, 11.f}, white);
    }

    // The two large ones stand on a dark disc with pale rays.
    auto dial = KnobStyle {.diameter = 14.f, .height = 18.f, .isSkirted = true};

    for (auto place: {waveform, filter})
    {
        panel.canvas.fillCircle(place, 13.5f, hex(0x14151a));

        for (int i = 0; i < 24; ++i)
        {
            auto angle = std::numbers::pi_v<float> * static_cast<float>(i) / 12.f;
            auto out = Vec2 {std::sin(angle), std::cos(angle)};
            panel.canvas.drawLine(place + out * 9.5f, place + out * 12.5f, 0.9f, slate);
        }
    }

    panel.knob("waveform-dial", waveform, dial);
    panel.knob("filter-dial", filter, dial);

    addChoices(panel, {left + 64.f, 83.f}, {"ANALOG", "FM", "WAVE"}, -1);
    addDigits(panel, "wave-number", {left + 64.f, 102.f, 13.f, 9.f}, "12");
    panel.button("wave-up", {left + 91.f, 89.f}, {13.f, 7.5f});
    panel.button("wave-down", {left + 91.f, 103.f}, {13.f, 7.5f});
    panel.button("filter-type", {left + 126.f, 148.f}, {13.f, 7.5f});
    addChoices(panel, {left + 121.f, 130.f}, {"TRACK", "SLOPE"}, -1);

    for (auto x: {left + 46.5f, left + 177.f})
        for (auto y: {150.f, 155.f})
            panel.lamp({x - 5.f, y}, redGlow, false);
}

void addParts(ControlPanel& panel)
{
    constexpr auto left = 744.f;
    section(panel, left, 34.f, navy);
    addLevelBlock(panel, left, "extern");
    panel.button("extern-octave-down", {left + 9.f, 97.f}, {13.f, 7.f});
    panel.button("extern-octave-up", {left + 25.f, 97.f}, {13.f, 7.f});
    panel.label("PARAMETER", {left + 17.f, 118.f}, 2.4f);
    panel.label("SELECT", {left + 17.f, 123.f}, 2.4f);
    const char* targets[] = {"VOLUME", "PROGRAM", "CONTROL"};

    for (int i = 0; i < 3; ++i)
    {
        auto y = 130.f + 6.f * static_cast<float>(i);
        smallPrint(panel, targets[i], {left + 19.f, y});
        panel.lamp({left + 7.f, y}, redGlow, false);
    }

    panel.button("parameter", {left + 17.f, 151.f}, {15.f, 8.5f});

    // Four effects side by side, each fed by one of the three sections.
    section(panel, 781.f, 197.f, navy, "EFFECTS");
    const char* names[] = {"MOTION", "PHASE", "AMP", "ECHO"};
    const char* kinds[][2] = {{"PAN", "WAH"}, {"PHASE", "CHOR"}, {"SMALL", "TWIN"}, {"TAP", "PING"}};
    const char* sources[] = {"ORG", "PNO", "SYN"};

    for (int i = 0; i < 4; ++i)
    {
        auto x = 795.f + 28.f * static_cast<float>(i);

        if (i > 0)
            divider(panel, x - 14.f, 44.f, 117.f);

        panel.label(names[i], {x, 45.f}, 2.4f);
        panel.knob(numbered("part-rate", i + 1), {x, 57.f}, {.ticks = 9});
        smallPrint(panel, "RATE", {x, 67.5f});
        panel.knob(numbered("part-amount", i + 1), {x, 81.f}, {.ticks = 9});
        smallPrint(panel, "AMOUNT", {x, 91.5f});

        for (int kind = 0; kind < 4; ++kind)
        {
            auto side = kind % 2 == 0 ? -1.f : 1.f;
            auto y = 100.f + 6.f * static_cast<float>(kind / 2);
            panel.lamp({x + 2.6f * side, y}, redGlow, kind == 1 && i == 0);
            smallPrint(panel, kinds[i][kind % 2], {x + 9.f * side, y});
        }

        panel.button(numbered("part-type", i + 1), {x, 119.f}, {15.f, 8.5f});

        for (int source = 0; source < 3; ++source)
        {
            auto along = x + 8.f * static_cast<float>(source - 1);
            smallPrint(panel, sources[source], {along, 135.5f});
            panel.lamp({along, 140.5f}, redGlow, i == 0 && source == 1);
        }

        panel.button(numbered("part-button", i + 1), {x, 151.f}, {15.f, 8.5f}, CapColour::Grey);
        smallPrint(panel, "SOURCE", {x, 159.f});
    }
}

void addEffects(ControlPanel& panel)
{
    divider(panel, 893.f, 44.f, 117.f);
    const char* names[] = {"BASS", "MID", "TREBLE", "COMP", "ROOM", "MIX"};

    for (int i = 0; i < 6; ++i)
    {
        auto x = 908.f + 27.f * static_cast<float>(i % 3);
        auto y = i < 3 ? 55.f : 84.f;
        panel.knob(numbered("effect-knob", i + 1), {x, y}, {.ticks = 11});
        smallPrint(panel, names[i], {x, y + 11.f});
    }

    const char* rooms[] = {"EQUALISER", "SQUEEZE", "REVERB"};

    for (int i = 0; i < 3; ++i)
    {
        auto x = 908.f + 27.f * static_cast<float>(i);
        panel.button(numbered("effect-type", i + 1), {x, 119.f}, {15.f, 8.5f});
        smallPrint(panel, rooms[i], {x, 135.5f});
        panel.lamp({x, 140.5f}, i == 1 ? greenGlow : redGlow, i > 0);
        panel.button(numbered("effect-on", i + 1), {x, 151.f}, {15.f, 8.5f}, CapColour::Grey);
        smallPrint(panel, "ON", {x, 159.f});
    }

    // Bare red at the treble end, but for the maker's large pale letters.
    panel.canvas.drawText("octave",
                          {1005.f, 62.f},
                          15.f,
                          hex(0xf0eeea),
                          {.align = TextAlign::Centre, .bold = true});
}

void addScrews(ControlPanel& panel)
{
    // Dark and sunk in the strip nearest the keys, so print is enough.
    for (int i = 0; i < 17; ++i)
    {
        auto place = Vec2 {24.f + 61.5f * static_cast<float>(i), 168.f};
        panel.canvas.fillCircle(place, 1.9f, hex(0x1c0d0d));
        panel.canvas.fillCircle(place, 1.3f, hex(0x55494a));
        panel.canvas.fillCircle(place, 0.6f, hex(0x120a0a));
    }

    for (auto x: {186.f, 850.f})
        panel.lamp({x, 168.f}, amberGlow, true);
}

// What the audience sees: a black plate with large pale letters and sockets.
void addRear(StageBuilder& builder, NodeHandle parent)
{
    auto print = Canvas {3072, 156, 3.f};
    auto white = hex(0xe8e6e0);
    print.clear(hex(0x111113));
    print.drawText("octave", {30.f, 38.f}, 44.f, white, {.bold = true});
    print.drawText("SEVENTY-THREE", {556.f, 33.f}, 30.f, white, {.bold = true, .letterSpacing = 0.05f});
    print.drawText("STAGE KEYBOARD", {558.f, 46.f}, 9.f, white, {.letterSpacing = 0.5f});

    for (int i = 0; i < 2; ++i)
    {
        auto x = 268.f + 52.f * static_cast<float>(i);
        print.fillRect({x, 9.f, 46.f, 33.f}, hex(0xcfcec8));

        for (int line = 0; line < 7; ++line)
            print.fillRect({x + 3.f, 13.f + 4.f * static_cast<float>(line), line % 3 == 2 ? 24.f : 39.f, 1.4f}, hex(0x232326));
    }

    const char* sockets[] = {"LEFT", "RIGHT", "PHONES", "SUSTAIN", "PEDAL", "IN", "OUT"};

    for (int i = 0; i < 7; ++i)
        print.drawText(sockets[i], {850.f + 24.f * static_cast<float>(i), 12.f}, 4.4f, white, {.align = TextAlign::Centre, .bold = true});

    constexpr auto z = -0.1655f;
    auto rearNode = builder.group("Rear", at({0.f, -0.031f, z}, turnY(180.f)), parent);
    builder.add("Rear print",
                makePanel(1.024f, 0.052f),
                printMaterial(builder, "Rear print", print, 0.45f),
                {},
                rearNode);

    auto chrome = builder.material(Materials::nickel(builder));
    auto dark = builder.material(Materials::mattePlastic(builder));
    auto pale = builder.material(Materials::mattePlastic(builder, {0.6f, 0.6f, 0.57f}));
    auto ringMesh = builder.mesh(
        "Socket", transformed(torus(0.0052f, 0.0014f), at({}, turnX(90.f))), chrome);
    auto holeMesh =
        builder.mesh("SocketHole", transformed(disc(0.0045f), at({}, turnX(90.f))), dark);

    for (int i = 0; i < 7; ++i)
    {
        auto x = 0.850f + 0.024f * static_cast<float>(i) - 0.512f;
        builder.add("Socket", ringMesh, at({x, -0.004f, 0.001f}), rearNode);
        builder.add("SocketHole", holeMesh, at({x, -0.004f, 0.0006f}), rearNode);
    }

    builder.add("PowerSwitch", roundedBox({0.022f, 0.014f, 0.006f}, 0.0015f), pale, at({-0.114f, 0.003f, 0.001f}), rearNode);
    builder.add("PowerInlet", frame({0.030f, 0.023f}, 0.0035f, 0.007f, 0.001f), dark, at({-0.068f, -0.003f, 0.002f}), rearNode);
}

void addUnderside(StageBuilder& builder, NodeHandle parent)
{
    auto rubber = builder.material(Materials::rubber(builder));
    auto metal = builder.material(Materials::brushedAluminium(builder));
    auto screw = builder.mesh("UndersideScrew",
                              lathe({{0.f, 0.f}, {0.0034f, 0.f}, {0.0024f, 0.0016f}, {0.f, 0.0016f}},
                                    {.segments = 16, .edge = 0.0003f}),
                              builder.material(Materials::nickel(builder)));
    auto down = turnX(180.f);

    for (auto x: {-0.44f, 0.44f})
        for (auto z: {-0.13f, 0.11f})
            builder.add("Foot",
                        frustum(0.013f, 0.011f, 0.012f, {.edge = 0.0015f, .segments = 32}),
                        rubber,
                        at({x, bottom, z}, down),
                        parent);

    for (int i = 0; i < 9; ++i)
        for (auto z: {-0.150f, 0.035f, 0.138f})
            builder.add("UndersideScrew",
                        screw,
                        at({-0.49f + 0.1225f * static_cast<float>(i), bottom, z}, down),
                        parent);

    // A pressed seam across the plate, and the maker's plate.
    auto seam = builder.material(Materials::mattePlastic(builder, {0.006f, 0.006f, 0.006f}));
    builder.add("Seam", chamferedBox({1.02f, 0.0008f, 0.0016f}, 0.0002f), seam, at({0.f, bottom, 0.016f}), parent);
    builder.add("PlateBack", roundedBox({0.066f, 0.0012f, 0.030f}, 0.0005f), metal, at({-0.24f, bottom - 0.0004f, 0.085f}), parent);

    auto print = Canvas {512, 220, 8.f};
    print.clear(hex(0xb4b6b8));
    print.drawText("STAGE KEYBOARD 73", {4.f, 7.f}, 4.6f, hex(0x18181a), {.bold = true});
    print.drawText("MODEL K-73E   230V 50Hz 20W\nSERIAL 000 156 072", {4.f, 13.f}, 3.2f, hex(0x18181a));
    print.fillRect({4.f, 20.f, 40.f, 4.f}, Paint::stripes(0.7f, hex(0x18181a), hex(0xb4b6b8)));
    builder.add("PlatePrint",
                makePanel(0.062f, 0.0266f),
                printMaterial(builder, "Underside plate", print, 0.35f),
                at({-0.24f, bottom - 0.0012f, 0.085f}, turnX(90.f)),
                parent);
}

void addCase(StageBuilder& builder, NodeHandle parent)
{
    auto red = builder.material(Materials::powderCoat(builder, crimson));
    auto brightRed = builder.material(Materials::glossyPlastic(builder, {0.16f, 0.014f, 0.015f}));
    auto black = builder.material(Materials::powderCoat(builder));

    auto body = roundedOutline({{0.017f, -0.034f},
                                {0.017f, 0.015f},
                                {rear, 0.030f},
                                {rear, 0.000f},
                                {-0.150f, 0.000f},
                                {-0.150f, -0.034f}},
                               0.0048f,
                               6);
    builder.add("Body", alongKeys(body, innerWidth), red, {}, parent);

    // Flat below, a low rail in front of the keys, hollow under them.
    builder.add("Chassis",
                alongKeys({{-0.165f, bottom},
                           {0.150f, bottom},
                           {0.1765f, -0.044f},
                           {0.1765f, -0.0215f},
                           {0.1742f, -0.0215f},
                           {0.1742f, -0.0335f},
                           {0.016f, -0.0335f},
                           {0.016f, 0.008f},
                           {-0.165f, 0.008f}},
                          innerWidth),
                black,
                {},
                parent);

    auto cheek = roundedOutline({{0.180f, -0.050f},
                                 {0.180f, 0.0035f},
                                 {0.040f, 0.0065f},
                                 {0.012f, 0.0195f},
                                 {rear - 0.004f, 0.0345f},
                                 {rear - 0.004f, bottom - 0.002f},
                                 {0.150f, bottom - 0.002f}},
                                0.009f,
                                8);

    for (auto side: {-1.f, 1.f})
    {
        builder.add("Cheek",
                    alongKeys(cheek, cheekWidth, 0.0035f),
                    brightRed,
                    at({side * 0.5f * (innerWidth + cheekWidth), 0.f, 0.f}),
                    parent);

        // Between the last key and the cheek.
        constexpr auto keysWidth = 43.f * 0.0235f;
        constexpr auto width = 0.5f * (innerWidth - keysWidth) - 0.0006f;
        builder.add("KeyBlock",
                    roundedBox({width, 0.036f, 0.157f}, 0.0015f),
                    red,
                    at({side * 0.5f * (innerWidth - width), -0.0165f, 0.0955f}),
                    parent);
    }

    // Slits for the warm air in the red edge at the back.
    auto slit = builder.mesh("Slit",
                             chamferedBox({0.0022f, 0.014f, 0.0008f}, 0.0002f),
                             builder.material(Materials::mattePlastic(builder)));

    for (int i = 0; i < 12; ++i)
        builder.add("Slit",
                    slit,
                    at({-0.05f - 0.0052f * static_cast<float>(i), 0.014f, rear}),
                    parent);
}

// Two crossed pairs of square tubes on long feet, seen as an X by the audience.
NodeHandle addCrossedStand(StageBuilder& builder, float height, NodeHandle root)
{
    auto stand = builder.group("Stand", at({}, turnY(180.f)), root);
    constexpr auto tube = 0.030f;
    auto top = height - 0.5f * tube;
    auto floor = 0.5f * tube + 0.005f;

    for (auto side: {-1.f, 1.f})
    {
        for (auto layer: {-1.f, 1.f})
        {
            auto z = -0.02f + layer * 0.034f + side * 0.017f;
            addSquareTube(builder,
                          "Leg",
                          {side * 0.36f, floor + 0.02f, z},
                          {-side * 0.30f, top - 0.02f, z},
                          tube,
                          stand);
        }

        addSquareTube(builder, "StandFoot", {side * 0.36f, floor, -0.23f}, {side * 0.36f, floor, 0.21f}, tube, stand);
        addSquareTube(builder, "StandArm", {side * 0.30f, top, -0.17f}, {side * 0.30f, top, 0.14f}, tube, stand);
    }

    auto metal = builder.material(Materials::nickel(builder));
    auto plastic = builder.material(Materials::mattePlastic(builder));
    auto hub = Vec3 {0.f, floor + 0.02f + (top - floor - 0.04f) * 0.36f / 0.66f, 0.05f};
    builder.add("StandHub",
                lathe({{0.f, 0.f}, {0.045f, 0.f}, {0.045f, 0.009f}, {0.f, 0.009f}}, {.segments = 48, .edge = 0.0015f}),
                metal,
                at(hub - Vec3 {0.f, 0.f, 0.002f}, turnX(90.f)),
                stand);
    builder.add("StandKnob",
                lathe({{0.f, 0.f}, {0.012f, 0.f}, {0.012f, 0.012f}, {0.024f, 0.016f}, {0.024f, 0.034f}, {0.f, 0.036f}},
                      {.segments = 24, .edge = 0.003f}),
                plastic,
                at(hub + Vec3 {0.f, 0.f, 0.006f}, turnX(90.f)),
                stand);
    return stand;
}
} // namespace

void lightDrawbars(StagePose& pose, const RedKeyboardParts& keyboard)
{
    pose.shift(keyboard.drawbarLights, {0.f, lightsSunk, 0.f});
}

RedKeyboardParts addRedKeyboard(StageBuilder& builder,
                                const RedKeyboardOptions& options,
                                const TRS& placement,
                                NodeHandle parent)
{
    auto parts = RedKeyboardParts {};
    parts.root = builder.group("RedKeyboard", placement, parent);
    parts.instrument = builder.group("RedKeyboardInstrument",
                                     at({0.f, options.keyTopHeight, 0.f}, turnY(180.f)),
                                     parts.root);
    parts.size = {totalWidth, 0.111f, 0.359f};
    parts.playerPosition = {0.f, 0.f, -0.42f};

    addCase(builder, parts.instrument);
    addRear(builder, parts.instrument);
    addUnderside(builder, parts.instrument);
    giveKeys(builder,
             parts,
             {.lowestNote = 28, .highestNote = 100},
             {0.f, 0.f, keysBack});

    // Along the slope of the body's top.
    auto tilt = std::atan2(0.015f, 0.192f) * 180.f / std::numbers::pi_v<float>;
    auto panel = ControlPanel {builder,
                               parts,
                               "Red panel",
                               {panelWidth, panelDepth},
                               at({0.f, 0.0226f, -0.075f}, turnX(tilt))};
    panel.canvas.clear(redInk);
    addPitchAndWheel(builder, panel);
    parts.drawbarLights = addOrgan(builder, panel);
    addPiano(panel);
    parts.display = addProgramSection(panel);
    addSynth(panel);
    addParts(panel);
    addEffects(panel);
    addScrews(panel);
    panel.canvas.addGrain({.speckle = 0.07f, .blotches = 0.03f, .size = 0.35f});
    panel.finish(Materials::powderCoat(builder));

    if (options.stand)
    {
        parts.stand = addCrossedStand(
            builder, options.keyTopHeight + bottom - 0.012f, parts.root);

        auto floor = -options.keyTopHeight;
        addLead(builder, "PowerLead", {0.068f, -0.034f, -0.167f}, {0.16f, floor, -0.42f}, parts.instrument);
        addLead(builder, "AudioLead", {-0.338f, -0.035f, -0.167f}, {-0.26f, floor, -0.40f}, parts.instrument);
        addLead(builder, "PedalLead", {-0.410f, -0.035f, -0.167f}, {-0.44f, floor, -0.36f}, parts.instrument);
    }

    return parts;
}
} // namespace Avenger::Props
