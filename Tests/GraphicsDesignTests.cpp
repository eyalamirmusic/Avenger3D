#include "Film/Graphics/EndCard.h"
#include "Film/Graphics/Graphic.h"
#include "Film/Graphics/Logo.h"
#include "Film/Graphics/Outline.h"
#include "Film/Graphics/Serif.h"

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string_view>

using namespace nano;
using namespace Avenger;

namespace
{
constexpr auto cut = 172.76;

bool isNear(float value, float expected, float tolerance)
{
    return std::abs(value - expected) <= tolerance;
}

bool isLogoAt(double time, Vec2 centre, float scale, float tolerance)
{
    auto logo = logoPlacementAt(time);
    return isNear(logo.centre.x, centre.x, tolerance)
           && isNear(logo.centre.y, centre.y, tolerance)
           && isNear(logo.scale, scale, 0.005f);
}

Canvas paintedAt(std::string_view id, double time)
{
    auto page = GraphicPage {*findGraphic(id)};
    page.update(time, 1280, 720);
    return page.getCanvas();
}

// The box of everything at least this bright inside `within`.
Box2 brightBox(const Canvas& canvas, const Box2& within, float level = 0.5f)
{
    auto left = within.x + within.width;
    auto top = within.y + within.height;
    auto right = within.x;
    auto bottom = within.y;

    for (float y = within.y; y < within.y + within.height; y += 1.f)
        for (float x = within.x; x < within.x + within.width; x += 1.f)
            if (canvas.getPixel(static_cast<int>(x), static_cast<int>(y)).g >= level)
            {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x + 1.f);
                bottom = std::max(bottom, y + 1.f);
            }

    return {left, top, right - left, bottom - top};
}

bool isBox(const Box2& box, float left, float right, float top, float bottom)
{
    auto good = isNear(box.x, left, 2.5f) && isNear(box.x + box.width, right, 2.5f)
                && isNear(box.y, top, 2.5f) && isNear(box.y + box.height, bottom, 2.5f);

    if (!good)
        std::cout << "box " << box.x << " to " << box.x + box.width << ", " << box.y
                  << " to " << box.y + box.height << "\n";

    return good;
}
} // namespace

auto designIds = test("GraphicsDesign/bothAreRegisteredOnce") = []
{
    auto ids = graphicIds();

    for (const auto* id: {"graphic/logo", "graphic/end-card"})
        check(std::count(ids.begin(), ids.end(), id) == 1);

    check(std::abs(graphicStart("graphic/end-card") - cut) < 1e-6);
};

auto outlineParsing = test("GraphicsDesign/outlinesAreReadAndJoined") = []
{
    auto loops = parseOutlines("M0 0l100 0l0 100l-100 0\nM20 20l0 60l60 0l0 -60", 0.1f);
    check(loops.size() == 2 && loops[0].size() == 4);
    check(isNear(std::abs(signedArea(loops[0])), 100.f, 0.001f));

    // The second runs the other way round and is a hole.
    auto canvas = Canvas {10, 10};
    canvas.fillPolygon(joinedLoops(loops), hex(0xffffff));
    check(isNear(canvas.getPixel(0, 5).a, 1.f, 0.001f));
    check(isNear(canvas.getPixel(5, 5).a, 0.f, 0.001f));

    auto curve = parseOutlines("M0 0c10 0 20 10 20 20", 1.f)[0];
    check(isNear(curve.back().x, 20.f, 0.001f) && isNear(curve.back().y, 20.f, 0.001f));
};

auto keyCurves = test("GraphicsDesign/keysAreMetWithoutOvershoot") = []
{
    auto keys = Keys {{0.0, 1.f}, {1.0, 3.f}, {2.0, 3.f}, {4.0, 0.f}};

    for (const auto& key: keys)
    {
        check(isNear(linearAt(keys, key.time), key.value, 1e-5f));
        check(isNear(smoothAt(keys, key.time), key.value, 1e-5f));
    }

    for (double time = -1.0; time < 5.0; time += 0.05)
        check(smoothAt(keys, time) >= 0.f && smoothAt(keys, time) <= 3.0001f);

    check(isNear(linearAt(keys, 0.5), 2.f, 1e-5f));
};

auto logoKeys = test("GraphicsDesign/theLogoFollowsItsKeyframes") = []
{
    constexpr auto middle = Vec2 {660.5f, 341.5f};
    check(isLogoAt(171.12, middle, 0.915f, 0.1f));
    check(isLogoAt(171.32, middle, 1.037f, 0.1f));
    check(isLogoAt(171.68, middle, 0.997f, 0.1f));
    check(isLogoAt(172.16, middle, 1.016f, 0.1f));
    check(isLogoAt(172.40, {636.f, 256.f}, 0.412f, 1.f));
    check(isLogoAt(logoLandsAt, {231.5f, 200.5f}, 0.391f, 0.1f));
    check(isLogoAt(190.0, {231.5f, 200.5f}, 0.391f, 0.1f));

    check(logoPlacementAt(170.8).opacity == 0.f);
    check(logoPlacementAt(171.2).opacity == 1.f);
    check(logoPlacementAt(172.52).opacity < 0.25f);
    check(isNear(logoPlacementAt(180.0).rotation, -7.9f, 0.01f));
};

auto logoBoxes = test("GraphicsDesign/theLogoFillsItsMeasuredBox") = []
{
    auto still = paintedAt("graphic/logo", 171.68);
    check(isBox(brightBox(still, still.getBounds()), 255.f, 1066.f, 153.f, 529.f));
    check(isBox(brightBox(still, {720.f, 200.f, 330.f, 125.f}), 730.f, 1034.f, 212.f, 317.f));

    // The dot in the microphone is a hole.
    check(still.getPixel(618, 288).g < 0.05f && still.getPixel(600, 300).g > 0.95f);
};

auto cutIsSeamless = test("GraphicsDesign/theGraphicsAgreeAtTheCut") = []
{
    auto before = paintedAt("graphic/logo", cut);
    auto after = paintedAt("graphic/end-card", cut);
    auto difference = 0.f;

    // Left of the names and above the call to action, which are cut in, and
    // without the first button, whose fade has just begun.
    for (int y = 0; y < 580; ++y)
        for (int x = 0; x < 400; ++x)
            if (y < 445 || y > 540)
                difference = std::max(
                    difference,
                    std::abs(before.getPixel(x, y).g - after.getPixel(x, y).g));

    check(difference == 0.f);

    // And the logo stands still by then.
    check(isLogoAt(cut - 0.04, logoPlacementAt(cut).centre, logoPlacementAt(cut).scale, 0.01f));
};

auto cardStamps = test("GraphicsDesign/theCardIsStampedOnlyWhileItMoves") = []
{
    const auto& stamp = findGraphic("graphic/end-card")->stamp;
    check(static_cast<bool>(stamp));

    for (double time = cut; time < 173.5; time += 0.04)
        check(stamp(time) != stamp(time + 0.04));

    check(stamp(173.6) == stamp(174.5));
    check(stamp(174.5) != stamp(174.8));
    check(stamp(174.8) != stamp(174.84));
    check(stamp(endCardRestsAt) == stamp(180.0));
    check(stamp(180.0) == stamp(196.7));
};

auto cardLayout = test("GraphicsDesign/theCardsElementsAreWhereTheyWere") = []
{
    auto card = paintedAt("graphic/end-card", 185.0);

    check(isBox(brightBox(card, {500.f, 40.f, 640.f, 135.f}), 526.f, 1102.f, 55.f, 164.f));
    check(isBox(brightBox(card, {402.f, 190.f, 878.f, 125.f}), 411.f, 1255.f, 201.f, 302.f));
    check(isBox(brightBox(card, {20.f, 385.f, 600.f, 45.f}), 37.f, 570.f, 395.f, 420.f));
    check(isBox(brightBox(card, {50.f, 460.f, 220.f, 70.f}), 59.f, 245.f, 467.f, 518.f));
    check(isBox(brightBox(card, {300.f, 460.f, 270.f, 70.f}), 326.f, 549.f, 467.f, 518.f));
    check(isBox(brightBox(card, {60.f, 580.f, 560.f, 60.f}), 76.f, 571.f, 592.f, 626.f));
    check(isBox(brightBox(card, {60.f, 645.f, 560.f, 70.f}), 74.f, 549.f, 659.f, 704.f));
    check(isBox(brightBox(card, {690.f, 351.f, 50.f, 25.f}, 0.4f), 705.f, 726.f, 352.f, 365.f));

    check(isNear(dividerEndAt(cut), 379.f, 0.1f) && dividerEndAt(180.0) == 1258.f);
};

auto serifLetters = test("GraphicsDesign/theSerifHasEveryLetterOfTheCard") = []
{
    for (auto letter: std::string_view {"JordanRudessClickthewizforanothervideobyRnL&Rudess!"})
        check(hasSerif(letter));

    check(!hasSerif('q'));
};
