#include "Film/Kit/Canvas/CanvasSamples.h"
#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Canvas/Glyphs.h"

#include <NanoTest/NanoTest.h>

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <string>

using namespace nano;
using namespace Avenger;

namespace
{
const auto black = Rgba {0.f, 0.f, 0.f, 1.f};
const auto white = Rgba {1.f, 1.f, 1.f, 1.f};

bool isNear(float a, float b, float tolerance = 1e-3f)
{
    return std::abs(a - b) <= tolerance;
}

bool isNear(const Rgba& a, const Rgba& b, float tolerance = 1e-3f)
{
    return isNear(a.r, b.r, tolerance) && isNear(a.g, b.g, tolerance)
           && isNear(a.b, b.b, tolerance) && isNear(a.a, b.a, tolerance);
}

// How many pixels' worth is covered on a canvas that began transparent.
float inkOf(const Canvas& canvas)
{
    auto sum = 0.0;

    for (int y = 0; y < canvas.getPixelHeight(); ++y)
        for (int x = 0; x < canvas.getPixelWidth(); ++x)
            sum += canvas.getPixel(x, y).a;

    return static_cast<float>(sum);
}

float inkOutside(const Canvas& canvas, const Box2& box)
{
    auto sum = 0.f;

    for (int y = 0; y < canvas.getPixelHeight(); ++y)
        for (int x = 0; x < canvas.getPixelWidth(); ++x)
        {
            auto left = static_cast<float>(x);
            auto top = static_cast<float>(y);

            if (left + 1.f <= box.x || left >= box.x + box.width || top + 1.f <= box.y
                || top >= box.y + box.height)
                sum += canvas.getPixel(x, y).a;
        }

    return sum;
}

Canvas withText(std::string_view text, float size, const TextOptions& options = {})
{
    auto canvas = Canvas {600, 200};
    canvas.drawText(text, {20.f, 120.f}, size, black, options);
    return canvas;
}
} // namespace

auto canvasExactFill = test("KitCanvas/axisAlignedFillsAreExact") = []
{
    auto canvas = Canvas {20, 10};
    canvas.clear(white);
    canvas.fillRect({3.f, 2.f, 10.f, 5.f}, hex(0x336699));

    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 20; ++x)
        {
            auto inside = x >= 3 && x < 13 && y >= 2 && y < 7;
            check(canvas.getPixel(x, y) == (inside ? hex(0x336699) : white));
        }

    auto bytes = canvas.toBytes();
    check(bytes.size() == 20 * 10 * 4);
    check(bytes[(2 * 20 + 3) * 4] == 0x33);
    check(bytes[(2 * 20 + 3) * 4 + 1] == 0x66);
    check(bytes[(2 * 20 + 3) * 4 + 2] == 0x99);
    check(bytes[(2 * 20 + 3) * 4 + 3] == 0xff);
};

auto canvasHalfPixel = test("KitCanvas/halfCoveredPixelsAreHalfBlended") = []
{
    auto canvas = Canvas {8, 8};
    canvas.clear(white);
    canvas.fillRect({2.5f, 2.f, 3.f, 2.f}, black);
    check(isNear(canvas.getPixel(2, 2).r, 0.5f));
    check(isNear(canvas.getPixel(3, 2).r, 0.f));
    check(isNear(canvas.getPixel(5, 2).r, 0.5f));
    check(isNear(canvas.getPixel(6, 2).r, 1.f));
};

auto canvasBlending = test("KitCanvas/alphaBlends") = []
{
    auto canvas = Canvas {4, 4};
    canvas.clear({0.f, 0.f, 1.f, 1.f});
    canvas.fillRect({0.f, 0.f, 4.f, 4.f}, Rgba {1.f, 0.f, 0.f, 0.5f});
    check(isNear(canvas.getPixel(1, 1), {0.5f, 0.f, 0.5f, 1.f}));

    // Over nothing, the colour stays pure.
    auto empty = Canvas {4, 4};
    empty.fillRect({0.f, 0.f, 4.f, 4.f}, Rgba {1.f, 0.f, 0.f, 0.5f});
    check(isNear(empty.getPixel(1, 1), {1.f, 0.f, 0.f, 0.5f}));
};

auto canvasCircle = test("KitCanvas/circleCoversItsArea") = []
{
    auto canvas = Canvas {100, 100};
    canvas.fillCircle({50.3f, 49.8f}, 30.f, black);
    auto area = std::numbers::pi_v<float> * 900.f;
    check(isNear(inkOf(canvas), area, area * 0.002f));

    auto line = Canvas {100, 100};
    line.strokeCircle({50.f, 50.f}, 30.f, 4.f, black);
    auto ring = std::numbers::pi_v<float> * 60.f * 4.f;
    check(isNear(inkOf(line), ring, ring * 0.01f));
};

auto canvasConcave = test("KitCanvas/concavePolygonKeepsItsNotch") = []
{
    auto canvas = Canvas {10, 10};
    canvas.fillPolygon({{1.f, 1.f}, {9.f, 1.f}, {9.f, 9.f}, {6.f, 9.f}, {6.f, 4.f}, {4.f, 4.f}, {4.f, 9.f}, {1.f, 9.f}},
                       black);
    check(isNear(canvas.getPixel(5, 6).a, 0.f));
    check(isNear(canvas.getPixel(2, 6).a, 1.f));
    check(isNear(canvas.getPixel(7, 6).a, 1.f));
    check(isNear(inkOf(canvas), 54.f, 0.01f));
};

auto canvasOffEdge = test("KitCanvas/shapesMayHangOverTheEdges") = []
{
    auto canvas = Canvas {10, 10};
    canvas.fillPolygon({{-5.f, 5.f}, {5.f, -5.f}, {15.f, 5.f}, {5.f, 15.f}}, black);
    check(isNear(inkOf(canvas), 100.f, 0.05f));

    canvas.fillCircle({100.f, 100.f}, 5.f, white);
    canvas.drawLine({-50.f, 3.f}, {-20.f, 60.f}, 4.f, white);
    canvas.drawText("Far away", {500.f, 500.f}, 20.f, white, {.outline = 2.f});
    check(isNear(canvas.getPixel(5, 5), black));
};

auto canvasGradient = test("KitCanvas/gradientRunsFromEndToEnd") = []
{
    auto canvas = Canvas {101, 4};
    canvas.fillRect({0.f, 0.f, 101.f, 4.f},
                    Paint::linear({0.5f, 0.f}, {100.5f, 0.f}, hex(0xff0000), hex(0x0000ff)));
    check(isNear(canvas.getPixel(0, 1), hex(0xff0000)));
    check(isNear(canvas.getPixel(50, 1), {0.5f, 0.f, 0.5f, 1.f}));
    check(isNear(canvas.getPixel(100, 1), hex(0x0000ff)));

    auto radial = Canvas {41, 41};
    radial.fillRect(radial.getBounds(), Paint::radial({20.5f, 20.5f}, 20.f, white, black));
    check(isNear(radial.getPixel(20, 20), white));
    check(isNear(radial.getPixel(30, 20).r, 0.5f));
    check(isNear(radial.getPixel(0, 0), black));
};

auto canvasChecker = test("KitCanvas/checkerboardAlternates") = []
{
    auto canvas = Canvas {16, 16};
    canvas.fillRect(canvas.getBounds(), Paint::checkerboard(4.f, black, white));
    check(isNear(canvas.getPixel(1, 1), black));
    check(isNear(canvas.getPixel(5, 1), white));
    check(isNear(canvas.getPixel(5, 5), black));
    check(isNear(canvas.getPixel(3, 3), black));
    check(isNear(canvas.getPixel(4, 3), white));
};

auto canvasBlur = test("KitCanvas/blurSpreadsButKeepsTheAmount") = []
{
    for (auto radius: {3.f, 12.f})
    {
        auto canvas = Canvas {100, 100};
        canvas.fillRect({40.f, 40.f, 20.f, 20.f}, black);
        auto before = inkOf(canvas);
        canvas.blur(radius);
        check(isNear(inkOf(canvas), before, before * 0.01f));
        check(canvas.getPixel(39, 50).a > 0.1f);
        check(canvas.getPixel(41, 50).a < 0.95f);
    }
};

auto canvasShadow = test("KitCanvas/shadowFallsWhereItIsMoved") = []
{
    auto canvas = Canvas {100, 100};
    auto layer = canvas.makeLayer();
    layer.fillRect({20.f, 20.f, 20.f, 20.f}, white);
    canvas.drawShadow(layer, black, 6.f, {30.f, 40.f});
    check(canvas.getPixel(60, 70).a > 0.9f);
    check(isNear(canvas.getPixel(60, 70).r, 0.f));
    check(canvas.getPixel(20, 20).a < 0.01f);

    auto box = Canvas {100, 100};
    box.drawBoxShadow({20.f, 20.f, 20.f, 20.f}, 0.f, black, 6.f, {30.f, 40.f});
    check(isNear(box.getPixel(50, 60).a, canvas.getPixel(50, 60).a, 0.01f));
};

auto canvasPlaced = test("KitCanvas/canvasesDrawOntoCanvases") = []
{
    auto picture = Canvas {4, 4};
    picture.clear(hex(0x3366cc));
    picture.fillRect({0.f, 0.f, 1.f, 1.f}, white);

    auto canvas = Canvas {12, 12};
    canvas.drawCanvas(picture, {2.f, 3.f, 4.f, 4.f});
    check(isNear(canvas.getPixel(2, 3), white));
    check(isNear(canvas.getPixel(3, 3), hex(0x3366cc)));
    check(isNear(inkOf(canvas), 16.f, 0.01f));

    // A quarter turn clockwise takes the top left corner to the top right.
    canvas.clear({0.f, 0.f, 0.f, 0.f});
    canvas.drawCanvas(picture, {2.f, 3.f, 4.f, 4.f}, {.rotation = 90.f});
    check(isNear(canvas.getPixel(5, 3), white, 0.01f));

    auto speck = Canvas {8, 8};
    speck.drawCanvas(Canvas {64, 64}, {0.f, 0.f, 2.f, 2.f});
    check(isNear(inkOf(speck), 0.f));
};

auto canvasTextGrows = test("KitCanvas/measuredTextGrowsWithItsSize") = []
{
    auto one = measureText("Avenger 3D", 10.f);
    auto five = measureText("Avenger 3D", 50.f);
    check(one.width > 30.f && one.width < 80.f);
    check(isNear(five.width, 5.f * one.width, 0.01f));
    check(isNear(five.height, 5.f * one.height, 0.01f));

    auto lines = measureText("Avenger 3D\nAvenger", 10.f, {.lineHeight = 1.5f});
    check(isNear(lines.width, one.width));
    check(isNear(lines.height, one.height + 15.f));
    check(isNear(textSizeForWidth("Avenger 3D", five.width), 50.f, 0.01f));
};

auto canvasTextInBox = test("KitCanvas/inkStaysInItsMeasuredBox") = []
{
    auto text = std::string {"Qjgpy Wf|{}@$,"};

    for (auto size: {11.f, 57.f})
        for (auto bold: {false, true})
            for (auto italic: {false, true})
            {
                auto options = TextOptions {.anchor = TextAnchor::Top, .bold = bold, .italic = italic};
                auto canvas = Canvas {700, 200};
                canvas.drawText(text, {30.f, 40.f}, size, black, options);
                auto measured = measureText(text, size, options);
                check(inkOf(canvas) > 50.f);
                check(inkOutside(canvas, {30.f, 40.f, measured.width, measured.height}) < 0.01f);
            }

    auto right = Canvas {700, 200};
    right.drawText(text, {650.f, 100.f}, 40.f, black, {.align = TextAlign::Right});
    check(inkOutside(right, {0.f, 0.f, 650.f, 200.f}) < 0.01f);
};

auto canvasGlyphsDiffer = test("KitCanvas/everyLetterIsItsOwn") = []
{
    const auto& characters = glyphCharacters();

    for (auto needed: U"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
                      U" .,:;!?'\"()[]{}<>+-=/\\|*&%$#@^~_")
        check(needed == U'\0' || hasGlyph(needed));

    check(!hasGlyph(U'\u05d0'));

    auto outlines = std::vector<Outlines> {};

    for (auto character: characters)
    {
        auto glyph = makeGlyph(character, {});
        check(glyph.advance > 0.f);

        for (const auto& other: outlines)
            check(glyph.outlines.empty() || glyph.outlines != other);

        outlines.push_back(glyph.outlines);
    }

    check(!isNear(inkOf(withText("E", 80.f)), inkOf(withText("F", 80.f)), 10.f));
};

auto canvasBoldIsHeavier = test("KitCanvas/boldHasMoreInk") = []
{
    for (auto size: {11.f, 60.f})
        check(inkOf(withText("Hamburg", size, {.bold = true}))
              > 1.2f * inkOf(withText("Hamburg", size)));
};

auto canvasHollow = test("KitCanvas/hollowTextIsOnlyItsOutline") = []
{
    auto options = TextOptions {.bold = true, .outline = 1.5f, .outlineColour = white, .hollow = true};
    auto canvas = withText("I", 160.f, options);
    auto filled = withText("I", 160.f, {.bold = true});
    auto middle = 20 + static_cast<int>(measureText("I", 80.f, {.bold = true}).width);
    check(isNear(filled.getPixel(middle, 80).a, 1.f));
    check(isNear(canvas.getPixel(middle, 80).a, 0.f));
    check(inkOf(canvas) > 100.f);
};

auto canvasScales = test("KitCanvas/twiceTheScaleIsFourTimesTheInk") = []
{
    auto draw = [](float scale)
    {
        auto side = static_cast<int>(200.f * scale);
        auto canvas = Canvas {side, side, scale};
        canvas.fillCircle({50.f, 50.f}, 30.f, black);
        canvas.drawLine({20.f, 100.f}, {180.f, 110.f}, 5.f, black);
        canvas.strokeRoundedRect({100.f, 20.f, 60.f, 50.f}, 12.f, 3.f, black);
        canvas.drawText("Scale", {20.f, 180.f}, 50.f, black);
        return inkOf(canvas);
    };

    auto once = draw(1.f);
    check(isNear(draw(2.f), 4.f * once, 0.04f * once));
};

auto canvasImage = test("KitCanvas/imageAndPanelFitTheStage") = []
{
    auto canvas = Canvas {6, 3};
    canvas.fillRect({0.f, 0.f, 1.f, 1.f}, white);
    auto image = toImage(canvas, "Picture");
    check(image.width == 6 && image.height == 3);
    check(image.rgba.size() == 6 * 3 * 4);
    check(image.rgba[0] == 255 && image.rgba[3] == 255 && image.rgba[7] == 0);

    for (const auto& vertex: makePanel(2.f, 1.f).vertices)
    {
        check(isNear(vertex.uv0.x, vertex.position.x / 2.f + 0.5f));
        check(isNear(vertex.uv0.y, 0.5f - vertex.position.y));
    }
};

// With AVENGER3D_CANVAS_DUMP set to a folder, writes the sample pictures there
// and says how long they took.
auto canvasDump = test("KitCanvas/samplesDraw") = []
{
    const auto* folder = std::getenv("AVENGER3D_CANVAS_DUMP");

    auto show = [&](const std::string& name, auto&& draw)
    {
        auto start = std::chrono::steady_clock::now();
        auto canvas = draw();
        auto taken = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);
        check(canvas.getPixel(canvas.getPixelWidth() / 2, 2).a > 0.99f);

        if (folder == nullptr)
            return;

        std::cout << name << ": " << taken.count() << " ms\n";
        savePng(canvas, std::string {folder} + "/" + name + ".png");
    };

    show("test-card", [] { return drawTestCard(); });
    show("type-specimen", [] { return drawTypeSpecimen(); });
    show("mock-app", [] { return drawMockApp(1.6f); });
};
