#include "Film/Graphics/EndCard.h"

#include "Film/Graphics/DigitTitle.h"
#include "Film/Graphics/Foam.h"
#include "Film/Graphics/Graphic.h"
#include "Film/Graphics/Logo.h"
#include "Film/Graphics/Outline.h"
#include "Film/Graphics/Serif.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
// The card stands still between these, too: the buttons are there and the
// triangles have not begun.
constexpr auto firstRestFrom = 173.56;
constexpr auto firstRestTo = 174.6;

constexpr auto dividerLeft = 4.f;
constexpr auto dividerRight = 1258.f;

const auto offWhite = hex(0xe6e6e6);

float backgroundOpacity(double filmTime)
{
    static const auto keys = Keys {{172.24, 0.f},
                                   {172.44, 0.3f},
                                   {172.72, 0.53f},
                                   {172.84, 0.7f},
                                   {173.0, 0.84f},
                                   {173.2, 0.96f},
                                   {173.36, 1.f}};
    return linearAt(keys, filmTime);
}

float glowOpacity(double filmTime)
{
    static const auto keys = Keys {{172.52, 0.f},
                                   {172.6, 0.13f},
                                   {172.68, 0.11f},
                                   {172.76, 0.075f},
                                   {173.0, 0.055f},
                                   {firstRestTo, 0.055f},
                                   {endCardRestsAt, 0.f}};
    return linearAt(keys, filmTime);
}

float addressOpacity(double filmTime)
{
    static const auto keys = Keys {{172.6, 0.f},
                                   {172.68, 0.14f},
                                   {172.76, 0.24f},
                                   {172.84, 0.38f},
                                   {172.92, 0.52f},
                                   {173.0, 0.6f},
                                   {173.08, 0.73f},
                                   {173.16, 0.87f},
                                   {173.26, 1.f}};
    return linearAt(keys, filmTime);
}

float subscribeOpacity(double filmTime)
{
    static const auto keys = Keys {{172.74, 0.f},
                                   {172.8, 0.07f},
                                   {172.88, 0.24f},
                                   {172.96, 0.45f},
                                   {173.04, 0.68f},
                                   {173.12, 0.88f},
                                   {173.22, 1.f}};
    return linearAt(keys, filmTime);
}

float visitOpacity(double filmTime)
{
    static const auto keys = Keys {{172.92, 0.f},
                                   {173.04, 0.1f},
                                   {173.12, 0.23f},
                                   {173.2, 0.41f},
                                   {173.28, 0.6f},
                                   {173.36, 0.78f},
                                   {173.44, 0.91f},
                                   {firstRestFrom, 1.f}};
    return linearAt(keys, filmTime);
}

float firstTriangleSize(double filmTime)
{
    static const auto keys = Keys {{174.62, 0.f},
                                   {174.68, 0.38f},
                                   {174.72, 0.65f},
                                   {174.76, 0.85f},
                                   {174.8, 0.95f},
                                   {174.84, 1.f}};
    return linearAt(keys, filmTime);
}

float secondTriangleSize(double filmTime)
{
    static const auto keys = Keys {{174.74, 0.f},
                                   {174.8, 0.35f},
                                   {174.84, 0.6f},
                                   {174.88, 0.78f},
                                   {174.94, 1.f}};
    return linearAt(keys, filmTime);
}

void drawGlow(Canvas& canvas, double filmTime)
{
    auto opacity = glowOpacity(filmTime);

    if (opacity <= 0.f)
        return;

    // Tight around the logo as it flies in, then spreading.
    static const auto spread =
        Keys {{172.6, 135.f}, {172.68, 160.f}, {172.8, 215.f}};
    auto radius = smoothAt(spread, filmTime);
    auto centre = logoPlacementAt(filmTime).centre + Vec2 {-31.f, -30.f};
    auto light = [&](float share)
    { return Rgba {1.f, 1.f, 1.f, opacity * share}; };

    canvas.fillCircle(centre,
                      radius,
                      Paint::radial(centre,
                                    radius,
                                    {{0.f, light(1.f)},
                                     {0.25f, light(0.86f)},
                                     {0.5f, light(0.5f)},
                                     {0.75f, light(0.15f)},
                                     {1.f, light(0.f)}}));
}

// The line's greys along the card, the fade at its growing end included.
Paint dividerPaint(float end, float opacity)
{
    struct Grey
    {
        float x = 0.f;
        float level = 0.f;
        float alpha = 1.f;
    };

    constexpr Grey greys[] = {{dividerLeft, 0.16f, 0.f},
                              {8.f, 0.17f, 1.f},
                              {20.f, 0.2f, 1.f},
                              {100.f, 0.265f, 1.f},
                              {400.f, 0.305f, 1.f},
                              {640.f, 0.31f, 1.f},
                              {900.f, 0.288f, 1.f},
                              {1200.f, 0.276f, 1.f},
                              {1250.f, 0.21f, 1.f},
                              {dividerRight, 0.15f, 0.2f}};

    auto fade = 60.f * std::clamp((dividerRight - end) / 120.f, 0.f, 1.f);
    auto greyAt = [&](float x)
    {
        auto next = std::find_if(std::begin(greys) + 1,
                                 std::end(greys) - 1,
                                 [x](const Grey& grey) { return grey.x >= x; });
        auto previous = next - 1;
        auto share = std::clamp((x - previous->x) / (next->x - previous->x), 0.f, 1.f);
        auto level = previous->level + (next->level - previous->level) * share;
        auto alpha = previous->alpha + (next->alpha - previous->alpha) * share;

        if (fade > 0.f)
            alpha *= std::clamp((end - x) / fade, 0.f, 1.f);

        return Rgba {level, level, level, alpha * opacity};
    };

    auto places = std::vector<float> {end - fade, end};

    for (const auto& grey: greys)
        places.push_back(grey.x);

    std::sort(places.begin(), places.end());
    auto stops = GradientStops {};

    for (auto x: places)
        if (x >= dividerLeft)
            stops.push_back(
                {(x - dividerLeft) / (dividerRight - dividerLeft), greyAt(x)});

    return Paint::linear({dividerLeft, 0.f}, {dividerRight, 0.f}, std::move(stops));
}

void drawDivider(Canvas& canvas, double filmTime)
{
    auto end = dividerEndAt(filmTime);
    auto width = end - dividerLeft;

    if (width <= 0.f)
        return;

    canvas.fillRect({dividerLeft, 348.f, width, 2.f}, dividerPaint(end, 1.f));
    canvas.fillRect({dividerLeft, 350.f, width, 1.f}, dividerPaint(end, 0.36f));
}

// The letter spacing at which the text is this wide.
float spacingForWidth(std::string_view text, float size, float width)
{
    auto widthAt = [&](float spacing)
    { return measureText(text, size, {.letterSpacing = spacing}).width; };
    auto tight = widthAt(0.f);
    auto wide = widthAt(0.1f);
    return 0.1f * (width - tight) / (wide - tight);
}

void drawAddress(Canvas& canvas, double filmTime)
{
    constexpr auto text = std::string_view {"www.youtube.com / ProjectRNL"};
    constexpr auto size = 26.5f;
    static const auto spacing = spacingForWidth(text, size, 535.f);

    if (auto opacity = addressOpacity(filmTime); opacity > 0.f)
        canvas.drawText(text,
                        {36.f, 415.f},
                        size,
                        hex(0xf0f0f0, opacity),
                        {.letterSpacing = spacing,
                         .outline = 0.15f,
                         .outlineColour = hex(0xf0f0f0, opacity)});
}

// A button's label: squeezed to the width it has in the film, whose typeface is
// narrower than the kit's, and a little heavier.
void drawLabel(Canvas& canvas, std::string_view text, float middle, float width)
{
    constexpr auto baseline = 502.f;
    constexpr auto size = 26.5f;
    constexpr auto extraWeight = 0.7f;
    const auto black = hex(0x060606);
    auto squeeze = (width - extraWeight) / measureText(text, size).width;
    auto outlines =
        layOutText(text, {0.f, 0.f}, size, {.align = TextAlign::Centre}, 1.f);

    for (auto& outline: outlines)
    {
        for (auto& point: outline)
            point = {middle + point.x * squeeze, baseline + point.y};

        canvas.drawPolyline(outline, extraWeight, black, true);
    }

    canvas.fillPolygon(joinedLoops(outlines), black);
}

struct ButtonLook
{
    Box2 box;
    std::string_view label;
    float labelWidth = 0.f;
    Rgba glow;
    Rgba topRim;
    Rgba bottomRim;
    GradientStops body;
};

void drawButton(Canvas& canvas, const ButtonLook& look)
{
    constexpr auto radius = 5.f;
    const auto& box = look.box;
    auto down = [&](GradientStops stops)
    { return Paint::linear({0.f, box.y}, {0.f, box.y + box.height}, std::move(stops)); };
    auto body = Box2 {box.x + 1.5f, box.y + 1.5f, box.width - 4.f, box.height - 4.5f};

    canvas.drawBoxShadow(box, radius, look.glow.withAlpha(0.24f), 12.f);
    canvas.fillRoundedRect(box.inset(-1.2f), radius + 1.2f, hex(0x020406));
    canvas.fillRoundedRect(
        box,
        radius,
        down({{0.f, look.topRim}, {0.25f, mix(look.body.front().colour, look.bottomRim, 0.6f)},
              {1.f, look.bottomRim}}));
    canvas.fillRoundedRect(body, radius - 1.f, down(look.body));

    drawLabel(canvas, look.label, box.centre().x, look.labelWidth);
}

void drawSubscribe(Canvas& canvas)
{
    drawButton(canvas,
               {.box = {58.f, 467.f, 187.f, 51.f},
                .label = "Subscribe",
                .labelWidth = 122.f,
                .glow = hex(0xf5d21e),
                .topRim = hex(0xfffaca),
                .bottomRim = hex(0xdcae16),
                .body = {{0.04f, hex(0xfff8c6)},
                         {0.14f, hex(0xfff4b3)},
                         {0.29f, hex(0xffed94)},
                         {0.45f, hex(0xffe679)},
                         {0.61f, hex(0xffdf58)},
                         {0.77f, hex(0xffd839)},
                         {0.9f, hex(0xffd226)}}});
}

void drawVisit(Canvas& canvas)
{
    drawButton(canvas,
               {.box = {326.f, 467.f, 223.f, 51.f},
                .label = "Visit our channel",
                .labelWidth = 184.f,
                .glow = hex(0x1e96f0),
                .topRim = hex(0xbfe6ff),
                .bottomRim = hex(0x1482cc),
                .body = {{0.04f, hex(0xb8e2fb)},
                         {0.14f, hex(0xa3d5f0)},
                         {0.29f, hex(0x8acbf1)},
                         {0.45f, hex(0x71c0f2)},
                         {0.61f, hex(0x4ab2ef)},
                         {0.77f, hex(0x2da8f0)},
                         {0.9f, hex(0x209ef0)}}});
}

// Something of overlapping parts, see-through as a whole.
void drawFaded(Canvas& canvas, float opacity, void (*draw)(Canvas&))
{
    if (opacity <= 0.f)
        return;

    if (opacity >= 1.f)
    {
        draw(canvas);
        return;
    }

    auto layer = canvas.makeLayer();
    draw(layer);
    canvas.drawCanvas(layer, canvas.getBounds(), {.tint = {1.f, 1.f, 1.f, opacity}});
}

// Hanging from the divider, growing out of the middle of its upper side.
void drawTriangle(Canvas& canvas, float middle, float size)
{
    constexpr auto top = 351.5f;

    if (size <= 0.f)
        return;

    auto triangle = [&](float halfWidth, float height)
    {
        return Points {{middle - halfWidth * size, top},
                       {middle + halfWidth * size, top},
                       {middle, top + height * size}};
    };

    canvas.fillPolygon(triangle(13.f, 17.f), hex(0x000000, 0.75f));
    canvas.fillPolygon(triangle(10.6f, 14.f), hex(0x808080));
}

void drawNames(Canvas& canvas)
{
    drawDigitTitle(canvas);

    drawSerif(canvas,
              {.letters = "JordanRudess",
               .lefts = {410.2f, 459.8f, 534.3f, 589.4f, 666.7f, 729.7f, 849.7f, 940.f,
                         1019.f, 1096.2f, 1158.7f, 1211.8f},
               .baseline = 283.f,
               .size = SerifSize::Title},
              offWhite);
}

void drawCallToAction(Canvas& canvas)
{
    drawSerif(canvas,
              {.letters = "Clickthewizforanother",
               .lefts = {76.4f,  108.6f, 122.f,  135.2f, 154.8f, 192.5f, 207.4f,
                         234.2f, 266.6f, 301.2f, 314.4f, 348.f,  362.8f, 387.8f,
                         419.2f, 440.6f, 467.3f, 492.f,  506.8f, 533.7f, 554.3f},
               .baseline = 625.f},
              offWhite);
    drawSerif(canvas,
              {.letters = "videobyRnL&Rudess!",
               .lefts = {74.3f,  98.6f,  111.8f, 137.7f, 158.4f, 195.2f,
                         219.8f, 257.2f, 287.1f, 314.3f, 354.7f, 401.8f,
                         432.2f, 458.6f, 484.4f, 505.3f, 523.1f, 542.8f},
               .baseline = 692.f},
              offWhite);
}

void paintEndCard(double filmTime, Canvas& canvas)
{
    paintCardOpening(filmTime, canvas);
    drawNames(canvas);
    drawFaded(canvas, subscribeOpacity(filmTime), drawSubscribe);
    drawFaded(canvas, visitOpacity(filmTime), drawVisit);
    drawCallToAction(canvas);
    drawTriangle(canvas, 715.3f, firstTriangleSize(filmTime));
    drawTriangle(canvas, 1032.2f, secondTriangleSize(filmTime));
}

// The time in microseconds, but one and the same while the card stands still.
std::int64_t endCardStamp(double filmTime)
{
    auto time = std::min(filmTime, endCardRestsAt);

    if (time > firstRestFrom && time < firstRestTo)
        time = firstRestFrom;

    return std::llround(time * 1e6);
}
} // namespace

float dividerEndAt(double filmTime)
{
    static const auto keys = Keys {{172.48, dividerLeft},
                                   {172.52, 54.f},
                                   {172.6, 127.f},
                                   {172.68, 244.f},
                                   {172.76, 379.f},
                                   {172.84, 532.f},
                                   {172.92, 694.f},
                                   {173.0, 860.f},
                                   {173.08, 1010.f},
                                   {173.16, 1135.f},
                                   {173.24, 1232.f},
                                   {173.32, dividerRight}};
    return smoothAt(keys, filmTime);
}

void paintCardOpening(double filmTime, Canvas& canvas)
{
    drawFoam(canvas, backgroundOpacity(filmTime));
    drawGlow(canvas, filmTime);
    drawMovingLogo(filmTime, canvas);
    drawDivider(canvas, filmTime);
    drawAddress(canvas, filmTime);
}

AVENGER_GRAPHIC("graphic/end-card", paintEndCard, endCardStamp)
} // namespace Avenger
