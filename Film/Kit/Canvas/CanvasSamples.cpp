#include "Film/Kit/Canvas/CanvasSamples.h"

#include <cmath>
#include <numbers>
#include <string>
#include <utility>

namespace Avenger
{
namespace
{
Points star(Vec2 centre, float radius)
{
    auto points = Points {};

    for (int i = 0; i < 10; ++i)
    {
        auto reach = i % 2 == 0 ? radius : radius * 0.42f;
        auto angle = std::numbers::pi_v<float> * (static_cast<float>(i) / 5.f - 0.5f);
        points.push_back(
            {centre.x + reach * std::cos(angle), centre.y + reach * std::sin(angle)});
    }

    return points;
}

void caption(Canvas& canvas, const std::string& text, Vec2 position)
{
    canvas.drawText(
        text, position, 22.f, hex(0x333333), {.align = TextAlign::Centre});
}
} // namespace

Canvas drawTestCard()
{
    auto canvas = Canvas {1024, 1024};
    auto ink = hex(0x1d2b45);
    auto red = hex(0xd8433b);
    auto blue = hex(0x3a7bff);
    canvas.clear(hex(0xf2efe6));

    auto border = Paint::checkerboard(16.f, ink, hex(0xffffff));
    canvas.fillRect({0.f, 0.f, 1024.f, 32.f}, border);
    canvas.fillRect({0.f, 992.f, 1024.f, 32.f}, border);

    canvas.fillRect({60.f, 70.f, 180.f, 120.f}, red);
    canvas.strokeRect({80.f, 90.f, 140.f, 80.f}, 6.f, hex(0xffffff));
    caption(canvas, "Rectangle", {150.f, 222.f});

    canvas.fillRoundedRect({300.f, 70.f, 180.f, 120.f}, 32.f, blue);
    canvas.strokeRoundedRect({312.f, 82.f, 156.f, 96.f}, 22.f, 4.f, hex(0xffffff));
    caption(canvas, "Rounded", {390.f, 222.f});

    canvas.fillCircle({630.f, 130.f}, 60.f, hex(0x2f9e6b));
    canvas.strokeCircle({630.f, 130.f}, 48.f, 1.5f, hex(0xffffff));
    caption(canvas, "Circle", {630.f, 222.f});

    canvas.fillEllipse({770.f, 85.f, 190.f, 90.f}, hex(0xf0a830));
    canvas.strokeEllipse({770.f, 85.f, 190.f, 90.f}, 5.f, ink);
    caption(canvas, "Ellipse", {865.f, 222.f});

    canvas.drawLine({70.f, 270.f}, {230.f, 390.f}, 18.f, ink);
    canvas.drawLine({70.f, 390.f}, {230.f, 270.f}, 1.f, ink);
    canvas.drawPolyline(
        {{310.f, 380.f}, {350.f, 280.f}, {390.f, 380.f}, {430.f, 280.f}, {470.f, 380.f}},
        14.f,
        red);
    caption(canvas, "Lines", {270.f, 422.f});

    canvas.fillPolygon(star({630.f, 335.f}, 75.f), hex(0x8c4fd0));
    caption(canvas, "Polygon", {630.f, 422.f});

    auto blob = Points {{780.f, 340.f}, {830.f, 270.f}, {900.f, 310.f}, {960.f, 290.f}, {940.f, 380.f}, {850.f, 370.f}};
    canvas.fillCurve(blob, hex(0x5cc0c9));
    canvas.drawCurve(blob, 5.f, ink, true);
    caption(canvas, "Curve", {865.f, 422.f});

    canvas.fillRect({60.f, 460.f, 180.f, 130.f},
                    Paint::linear({60.f, 0.f}, {240.f, 0.f}, hex(0x0a1a50), hex(0xff8a3c)));
    caption(canvas, "Linear", {150.f, 622.f});
    canvas.fillRect({300.f, 460.f, 180.f, 130.f},
                    Paint::radial({390.f, 525.f}, 95.f, hex(0xfff3b0), hex(0xb0206a)));
    caption(canvas, "Radial", {390.f, 622.f});
    canvas.fillRect({540.f, 460.f, 180.f, 130.f},
                    Paint::checkerboard(18.f, ink, hex(0xffffff), {540.f, 460.f}));
    caption(canvas, "Checkerboard", {630.f, 622.f});
    canvas.fillRect({775.f, 460.f, 180.f, 130.f},
                    Paint::stripes(12.f, red, hex(0xffffff), 30.f));
    caption(canvas, "Stripes", {865.f, 622.f});

    canvas.drawBoxShadow({80.f, 670.f, 140.f, 100.f}, 18.f, hex(0x000000, 0.55f), 24.f, {0.f, 10.f});
    canvas.fillRoundedRect({80.f, 670.f, 140.f, 100.f}, 18.f, hex(0xffffff));
    caption(canvas, "Shadow", {150.f, 822.f});

    canvas.fillRect({300.f, 660.f, 180.f, 130.f}, hex(0x101018));
    auto layer = canvas.makeLayer();
    layer.drawText("Glow", {390.f, 725.f}, 58.f, hex(0xffffff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    canvas.drawShadow(layer, hex(0x39b6ff), 22.f);
    canvas.drawShadow(layer, hex(0x39b6ff), 8.f);
    canvas.drawCanvas(layer, canvas.getBounds());
    caption(canvas, "Glow", {390.f, 822.f});

    auto picture = Canvas {180, 130};
    picture.clear(ink);
    picture.fillPolygon(star({90.f, 68.f}, 55.f), hex(0xffd34d));
    auto soft = picture;
    soft.blur(10.f);
    canvas.drawCanvas(soft, {540.f, 660.f, 180.f, 130.f});
    caption(canvas, "Blur", {630.f, 822.f});
    canvas.drawCanvas(picture, {790.f, 668.f, 150.f, 108.f}, {.rotation = -14.f, .tint = {1.f, 0.7f, 0.7f, 1.f}});
    caption(canvas, "Picture", {865.f, 822.f});

    canvas.drawText("OUTLINE", {60.f, 945.f}, 76.f, hex(0xffd34d), {.bold = true, .outline = 4.f, .outlineColour = ink});
    canvas.drawText("HOLLOW", {470.f, 945.f}, 76.f, ink, {.bold = true, .outline = 2.f, .outlineColour = red, .hollow = true});

    auto print = Canvas {140, 100};
    print.clear(hex(0x222222));
    print.addGrain({.speckle = 0.5f, .blotches = 0.6f});
    canvas.drawCanvas(print, {830.f, 860.f, 140.f, 100.f});
    canvas.drawText("Grain", {900.f, 910.f}, 26.f, hex(0xffffff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle});
    return canvas;
}

Canvas drawTypeSpecimen()
{
    auto canvas = Canvas {2048, 2048};
    auto ink = hex(0x141414);
    auto regular = TextOptions {};
    auto bold = TextOptions {.bold = true};
    auto italic = TextOptions {.italic = true};
    canvas.clear(hex(0xffffff));

    canvas.drawText("Rag&238", {40.f, 190.f}, 210.f, ink, regular);
    canvas.drawText("Rag&238", {1040.f, 190.f}, 210.f, ink, bold);
    canvas.drawText("Rag&238", {40.f, 400.f}, 210.f, ink, italic);
    canvas.drawText("Bestfjy69", {1040.f, 400.f}, 210.f, ink, bold);

    auto y = 520.f;

    for (const auto& options: {regular, bold, italic})
    {
        canvas.drawText("ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789", {40.f, y}, 78.f, ink, options);
        canvas.drawText("abcdefghijklmnopqrstuvwxyz .,:;!?&@#%$ AVATo", {40.f, y + 96.f}, 78.f, ink, options);
        y += 212.f;
    }

    auto signs = std::string {"(a) [b] {c} <d> 'e' \"f\" \u2018g\u2019 \u201ch\u201d + - = \u00d7 / \\ | * ^ ~ _ \u2013 \u2014 \u2026 \u2022 \u00b7 \u00b0 \u00a9 \u20ac \u00a3 \u2190 \u2192"};

    for (const auto& options: {regular, bold, italic})
    {
        canvas.drawText(signs, {40.f, y}, 48.f, ink, options);
        y += 66.f;
        canvas.drawText("The quick brown fox jumps over the lazy dog. SPHINX OF BLACK QUARTZ, JUDGE MY VOW 1234567890",
                        {40.f, y},
                        36.f,
                        ink,
                        options);
        y += 66.f;
    }

    for (const auto size: {20.f, 11.2f})
        for (const auto& options: {regular, bold, italic})
        {
            canvas.drawText("The quick brown fox jumps over the lazy dog. SPHINX OF BLACK QUARTZ, JUDGE MY VOW. 1234567890 VOLUME  ATTACK  DECAY  SUSTAIN  RELEASE",
                            {40.f, y},
                            size,
                            ink,
                            options);
            y += size * 1.6f;
        }

    canvas.drawText("easGkt4521@", {40.f, y + 210.f}, 280.f, ink, bold);
    canvas.fillRect({1450.f, 1962.f, 560.f, 78.f}, hex(0x101010));
    canvas.drawText("THE AVENGER", {1730.f, 2001.f}, 56.f, hex(0xffffff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true, .letterSpacing = 0.04f});
    return canvas;
}

Canvas drawMockApp(float pixelsPerUnit)
{
    auto pixels = [&](float units)
    { return static_cast<int>(std::lround(units * pixelsPerUnit)); };

    auto canvas = Canvas {pixels(1280.f), pixels(720.f), pixelsPerUnit};
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0.f, 0.f}, {0.f, 720.f}, hex(0x161a24), hex(0x090b10)));

    canvas.drawText("Dream Pad", {48.f, 74.f}, 44.f, hex(0xffffff), {.bold = true});
    canvas.drawText("Preset 12  \u00b7  Warm Strings", {48.f, 112.f}, 22.f, hex(0x8f9bb3));

    auto button = [&](const Box2& box, const std::string& label, const Rgba& colour)
    {
        canvas.drawBoxShadow(box, 14.f, colour.withAlpha(0.5f), 18.f);
        canvas.fillRoundedRect(box, 14.f, Paint::linear({0.f, box.y}, {0.f, box.y + box.height}, mix(colour, hex(0xffffff), 0.18f), colour));
        canvas.drawText(label, box.centre(), 26.f, hex(0xffffff), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true});
    };

    button({860.f, 44.f, 170.f, 64.f}, "Record", hex(0xc4304a));
    button({1062.f, 44.f, 170.f, 64.f}, "Settings", hex(0x2d5fd0));

    const char* names[] = {"C", "D", "E", "F", "G", "A", "B", "C"};
    auto width = 1184.f / 8.f;

    for (int i = 0; i < 8; ++i)
    {
        auto key = Box2 {48.f + static_cast<float>(i) * width, 170.f, width - 10.f, 500.f};
        auto pressed = i == 4;
        auto low = pressed ? hex(0x7fc4ff) : hex(0x1c49b8);
        auto high = pressed ? hex(0xc4e6ff) : hex(0x3f86f5);

        if (pressed)
            canvas.drawBoxShadow(key, 16.f, hex(0x5fb4ff, 0.8f), 40.f);

        canvas.fillRoundedRect(key, 16.f, Paint::linear({0.f, key.y}, {0.f, key.y + key.height}, high, low));
        canvas.strokeRoundedRect(key.inset(2.f), 14.f, 3.f, hex(0x9fd0ff, 0.85f));
        canvas.drawText(names[i],
                        {key.centre().x, key.y + key.height - 34.f},
                        34.f,
                        pressed ? hex(0x10306a) : hex(0xffffff, 0.9f),
                        {.align = TextAlign::Centre, .bold = true});
    }

    return canvas;
}
} // namespace Avenger
