#include "Film/Compose/PanelLayout.h"
#include "Film/Timeline/TheAvenger.h"

#include <NanoTest/NanoTest.h>

#include <cmath>
#include <string>

using namespace nano;
using namespace Avenger;
using EACPModels::Vec2;

namespace
{
constexpr auto fullHd = PixelRect {0, 0, 1920, 1080};

bool isNear(float a, float b, float tolerance = 1e-2f)
{
    return std::abs(a - b) < tolerance;
}

bool isNear(const Vec2& a, const Vec2& b)
{
    return isNear(a.x, b.x) && isNear(a.y, b.y);
}

ActivePanel panelOf(const Panel& source)
{
    return {.rect = source.rect.normalised(),
            .take = source.take,
            .quarterTurns = source.quarterTurns,
            .mirror = source.mirror,
            .crop = cropWindow(source)};
}

// A quarter of the way down and right of the middle, zoomed in.
ActivePanel offCentrePanel(int quarterTurns, bool mirror)
{
    return panelOf({.rect = {100.f, 40.f, 400.f, 200.f},
                    .quarterTurns = quarterTurns,
                    .mirror = mirror,
                    .zoom = 2.f,
                    .panX = 0.15f,
                    .panY = 0.1f});
}

// Where a point of the native frame, 0 to 1, lands on the canvas: through the
// target, which is a centred frame, and the window of it that the quad shows.
Vec2 landsAt(const ActivePanel& panel, const PixelRect& canvas, const Vec2& point)
{
    auto rect = panelRect(panel, canvas);
    auto target = panelTarget(panel, rect);
    auto quad = panelQuad(rect, panel.quarterTurns, panel.mirror);
    auto drawn = cropTargetFor(panel.crop);

    auto inTarget = Vec2 {
        0.5f + (point.x - 0.5f) / (panel.crop.width * drawn.scale.x),
        0.5f + (point.y - 0.5f) / (panel.crop.height * drawn.scale.y)};
    auto u = (inTarget.x - target.window.centreX) / target.window.width + 0.5f;
    auto v = (inTarget.y - target.window.centreY) / target.window.height + 0.5f;
    return quad.origin + quad.edgeX * u + quad.edgeY * v;
}

Vec2 cropPoint(const CropWindow& crop, float x, float y)
{
    return {crop.centreX + (x - 0.5f) * crop.width,
            crop.centreY + (y - 0.5f) * crop.height};
}

// Within the pixel that snapping the window to the target's may cost.
void checkLandsAt(const ActivePanel& panel, float x, float y, const Vec2& expected)
{
    auto found = landsAt(panel, fullHd, cropPoint(panel.crop, x, y));
    check(isNear(found.x, expected.x, 1.f));
    check(isNear(found.y, expected.y, 1.f));
}
} // namespace

auto tCanvasFits = test("Compose/the canvas is the largest 16:9 in the middle") = []
{
    check(canvasIn({1920, 1080}) == fullHd);
    check(canvasIn({1000, 1080}) == PixelRect {0, 258, 1000, 563});
    check(canvasIn({2000, 900}) == PixelRect {200, 0, 1600, 900});
};

auto tRectScales = test("Compose/panel rectangles scale with the canvas") = []
{
    auto panel = panelOf({.rect = {816.f, 5.f, 389.f, 390.f}});
    check(panelRect(panel, {0, 0, 1280, 720}) == PixelRect {816, 5, 389, 390});
    check(panelRect(panel, fullHd) == PixelRect {1224, 8, 584, 585});
    check(panelRect(panel, {10, 20, 1280, 720}) == PixelRect {826, 25, 389, 390});
};

auto tTouching = test("Compose/panels that touch still touch at any size") = []
{
    auto left = panelOf({.rect = {0.f, 0.f, 333.f, 720.f}});
    auto right = panelOf({.rect = {333.f, 0.f, 947.f, 720.f}});

    for (int width: {960, 1000, 1366, 1920, 2560})
    {
        auto canvas = canvasIn({width, width});
        auto first = panelRect(left, canvas);
        check(first.x + first.width == panelRect(right, canvas).x);
    }
};

auto tCentredTarget = test("Compose/a centred crop's target is the panel") = []
{
    auto panel = panelOf({.rect = {8.f, 8.f, 400.f, 200.f}});
    auto target = panelTarget(panel, panelRect(panel, fullHd));
    check(target.size == PixelSize {600, 300});
    check(isNear(target.window.width, 1.f, 1e-5f));
    check(isNear(target.window.centreX, 0.5f, 1e-5f));

    panel = panelOf({.rect = {8.f, 8.f, 400.f, 200.f}, .quarterTurns = 1});
    target = panelTarget(panel, panelRect(panel, fullHd));
    check(target.size == PixelSize {300, 600});
};

auto tWholePixels = test("Compose/an off-centre window is on whole pixels") = []
{
    for (int turns = 0; turns < 4; ++turns)
    {
        auto panel = offCentrePanel(turns, false);
        auto rect = panelRect(panel, fullHd);
        auto [size, window] = panelTarget(panel, rect);
        auto left = (window.centreX - window.width * 0.5f) * float(size.width);
        auto top = (window.centreY - window.height * 0.5f) * float(size.height);
        auto isOdd = turns % 2 != 0;

        check(size.width > (isOdd ? rect.height : rect.width));
        check(isNear(left, std::round(left)));
        check(isNear(top, std::round(top)));
        check(isNear(window.width * float(size.width),
                     float(isOdd ? rect.height : rect.width)));
    }
};

auto tClamped = test("Compose/a target is never larger than the limit") = []
{
    auto panel = panelOf({.rect = {0.f, 0.f, 1280.f, 720.f},
                          .zoom = 5.f,
                          .panX = 0.4f,
                          .panY = -0.4f});
    auto rect = panelRect(panel, fullHd);
    auto target = panelTarget(panel, rect);
    check(target.size == PixelSize {4096, 2304});
    check(isNear(target.window.width, cropTargetFor(panel.crop).window.width, 1e-5f));
};

// The crop's top left, top right and bottom left corners on the canvas, whose
// rectangle here is 150, 60 to 750, 360.
auto tTurns = test("Compose/each turn puts the crop's corners in place") = []
{
    auto topLeft = Vec2 {150.f, 60.f};
    auto topRight = Vec2 {750.f, 60.f};
    auto bottomLeft = Vec2 {150.f, 360.f};
    auto bottomRight = Vec2 {750.f, 360.f};

    struct Expected
    {
        int turns;
        Vec2 topLeft;
        Vec2 topRight;
        Vec2 bottomLeft;
    };

    for (const auto& expected: {Expected {0, topLeft, topRight, bottomLeft},
                                Expected {1, topRight, bottomRight, topLeft},
                                Expected {2, bottomRight, bottomLeft, topRight},
                                Expected {3, bottomLeft, topLeft, bottomRight}})
    {
        auto panel = offCentrePanel(expected.turns, false);
        checkLandsAt(panel, 0.f, 0.f, expected.topLeft);
        checkLandsAt(panel, 1.f, 0.f, expected.topRight);
        checkLandsAt(panel, 0.f, 1.f, expected.bottomLeft);

        // Mirrored first, so the picture's left and right change places.
        auto mirrored = offCentrePanel(expected.turns, true);
        checkLandsAt(mirrored, 0.f, 0.f, expected.topRight);
        checkLandsAt(mirrored, 1.f, 0.f, expected.topLeft);
        checkLandsAt(mirrored, 1.f, 1.f, expected.bottomLeft);
    }
};

auto tGraphics = test("Compose/graphics are drawn as finely as they show") = []
{
    auto whole = panelOf({.rect = {0.f, 0.f, 1280.f, 720.f}});
    check(graphicTarget(whole, fullHd).size == PixelSize {1920, 1080});

    // Half the design across a panel of 960 pixels, then the same on its side.
    auto part = panelOf({.rect = {0.f, 0.f, 640.f, 360.f}, .zoom = 2.f});
    auto drawn = graphicTarget(part, panelRect(part, fullHd));
    check(drawn.size == PixelSize {1920, 1080});
    check(isNear(drawn.window.width, 0.5f));

    auto turned = panelOf({.rect = {0.f, 0.f, 360.f, 640.f}, .quarterTurns = 1});
    check(graphicTarget(turned, panelRect(turned, fullHd)).size
          == PixelSize {960, 540});

    auto tiny = panelOf({.rect = {0.f, 0.f, 1280.f, 720.f}, .zoom = 10.f});
    check(graphicTarget(tiny, fullHd).size.width == longestTargetSide);
};

auto tQuads = test("Compose/quads fill the rectangle") = []
{
    auto rect = PixelRect {10, 20, 30, 40};

    for (int turns = -4; turns < 8; ++turns)
        for (auto mirror: {false, true})
        {
            auto quad = panelQuad(rect, turns, mirror);
            auto middle = quad.origin + (quad.edgeX + quad.edgeY) * 0.5f;
            check(isNear(middle, {25.f, 40.f}));
            check(isNear(std::abs(quad.edgeX.x + quad.edgeY.x), 30.f));
            check(isNear(std::abs(quad.edgeX.y + quad.edgeY.y), 40.f));
        }
};

auto tWholeFilm = test("Compose/every panel of the film has a sound target") = []
{
    for (const auto& shot: theAvenger().shots())
        for (const auto& panel: theAvenger().activePanels(shot.start))
        {
            auto rect = panelRect(panel, fullHd);
            auto target = panelTarget(panel, rect);
            check(rect.width > 1 && rect.height > 1);
            check(target.size.width > 1 && target.size.height > 1);
            check(target.window.isInsideFrame());
        }
};
