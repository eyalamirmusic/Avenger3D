#include "Film/Characters/CastPrints.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace Avenger::Characters::CastPrints
{
namespace
{
constexpr auto pi = 3.14159265f;

float radians(float degrees)
{
    return degrees * pi / 180.f;
}

// The same numbers every time.
class Dice
{
public:
    explicit Dice(std::uint32_t seed)
        : state(seed)
    {
    }

    float between(float low, float high)
    {
        state = state * 1664525u + 1013904223u;
        return low + (high - low) * static_cast<float>(state >> 8) / 16777216.f;
    }

private:
    std::uint32_t state;
};

struct Arc
{
    // Of the baseline's highest point.
    Vec2 top;
    float radius = 1000.f;

    // Between letters, in text sizes.
    float spacing = 0.f;

    // Cuts every letter in two, as a stencil's bridges do.
    float bridge = 0.f;
    Rgba bridgeColour;
};

void drawArched(Canvas& canvas,
                const std::string& text,
                const Arc& arc,
                float width,
                const Paint& paint)
{
    auto options = TextOptions {.align = TextAlign::Centre, .bold = true};
    auto size = 100.f;
    auto widthOf = [&](char letter)
    {
        return (letter == ' ' ? 0.32f * size
                              : measureText(std::string(1, letter), size, options).width)
               + arc.spacing * size;
    };
    auto totalWidth = [&]
    {
        auto total = 0.f;

        for (auto letter: text)
            total += widthOf(letter);

        return total;
    };

    size *= width / totalWidth();
    auto along = -0.5f * width;

    for (auto letter: text)
    {
        auto step = widthOf(letter);
        auto angle = (along + 0.5f * step) / arc.radius;
        auto up = Vec2 {std::sin(angle), -std::cos(angle)};
        auto place = Vec2 {arc.top.x + arc.radius * up.x,
                           arc.top.y + arc.radius * (1.f + up.y)};
        along += step;

        if (letter == ' ')
            continue;

        options.rotation = angle * 180.f / pi;
        canvas.drawText(std::string(1, letter), place, size, paint, options);

        if (arc.bridge > 0.f)
            canvas.drawLine({place.x - 0.1f * size * up.x, place.y - 0.1f * size * up.y},
                            {place.x + 0.8f * size * up.x, place.y + 0.8f * size * up.y},
                            arc.bridge,
                            arc.bridgeColour);
    }
}

// Draws in a box, with (0, 0) at its top left and (1, 1) at its bottom right.
struct Pen
{
    Vec2 at(float x, float y) const
    {
        return {box.x + (isMirrored ? 1.f - x : x) * box.width, box.y + y * box.height};
    }

    Points all(const Points& points) const
    {
        auto placed = Points {};

        for (const auto& point: points)
            placed.push_back(at(point.x, point.y));

        return placed;
    }

    void curve(const Points& points, const Paint& paint) const
    {
        canvas.fillCurve(all(points), paint);
    }

    void polygon(const Points& points, const Paint& paint) const
    {
        canvas.fillPolygon(all(points), paint);
    }

    // Its width is a share of the box's.
    void line(const Points& points, float width, const Paint& paint) const
    {
        canvas.drawCurve(all(points), width * box.width, paint);
    }

    Canvas& canvas;
    Box2 box;
    bool isMirrored = false;
};

enum class Fringe
{
    Straight,
    Swept,
    Curly,
    Parted
};

// Black, white and one grey, as a photograph copied too often.
void drawPortrait(const Pen& pen, Fringe fringe, bool hasShades, bool hasMoustache)
{
    auto ink = hex(0x141318);
    auto paper = hex(0xe9e4da);
    auto shade = hex(0x8d8883);

    pen.curve({{0.04f, 1.f}, {0.12f, 0.9f}, {0.36f, 0.84f}, {0.64f, 0.84f}, {0.88f, 0.9f}, {0.96f, 1.f}},
              ink);
    pen.curve({{0.5f, 0.07f}, {0.78f, 0.17f}, {0.87f, 0.45f}, {0.8f, 0.7f}, {0.5f, 0.74f}, {0.2f, 0.7f}, {0.13f, 0.45f}, {0.22f, 0.17f}},
              ink);

    if (fringe == Fringe::Curly)
        for (int i = 0; i < 17; ++i)
        {
            auto angle = radians(150.f + 15.f * static_cast<float>(i));
            auto middle = pen.at(0.5f + 0.37f * std::cos(angle), 0.42f + 0.33f * std::sin(angle));
            pen.canvas.fillCircle(middle, 0.085f * pen.box.width, ink);
        }

    pen.curve({{0.25f, 0.38f}, {0.27f, 0.64f}, {0.38f, 0.83f}, {0.5f, 0.88f}, {0.62f, 0.83f}, {0.73f, 0.64f}, {0.75f, 0.38f}, {0.5f, 0.24f}},
              paper);
    pen.curve({{0.6f, 0.4f}, {0.75f, 0.38f}, {0.73f, 0.64f}, {0.62f, 0.83f}, {0.52f, 0.875f}, {0.6f, 0.74f}, {0.64f, 0.6f}},
              shade);

    if (fringe == Fringe::Straight)
        pen.polygon({{0.2f, 0.52f}, {0.2f, 0.2f}, {0.8f, 0.2f}, {0.8f, 0.52f}, {0.73f, 0.47f}, {0.67f, 0.5f}, {0.6f, 0.46f}, {0.53f, 0.5f}, {0.45f, 0.46f}, {0.38f, 0.5f}, {0.31f, 0.46f}, {0.26f, 0.5f}},
                    ink);

    if (fringe == Fringe::Swept)
        pen.polygon({{0.19f, 0.6f}, {0.2f, 0.2f}, {0.8f, 0.2f}, {0.82f, 0.56f}, {0.75f, 0.5f}, {0.72f, 0.4f}, {0.6f, 0.35f}, {0.52f, 0.44f}, {0.47f, 0.4f}, {0.38f, 0.5f}, {0.36f, 0.45f}, {0.26f, 0.57f}},
                    ink);

    if (fringe == Fringe::Curly)
        for (int i = 0; i < 6; ++i)
            pen.canvas.fillCircle(pen.at(0.24f + 0.104f * static_cast<float>(i), i % 2 == 0 ? 0.33f : 0.36f),
                                  0.085f * pen.box.width,
                                  ink);

    if (fringe == Fringe::Parted)
        pen.polygon({{0.19f, 0.64f}, {0.2f, 0.18f}, {0.8f, 0.18f}, {0.81f, 0.64f}, {0.74f, 0.55f}, {0.68f, 0.42f}, {0.5f, 0.27f}, {0.32f, 0.42f}, {0.26f, 0.55f}},
                    ink);

    for (auto x: {0.385f, 0.615f})
    {
        if (hasShades)
        {
            pen.curve({{x - 0.105f, 0.51f}, {x, 0.485f}, {x + 0.105f, 0.51f}, {x + 0.08f, 0.61f}, {x, 0.635f}, {x - 0.08f, 0.61f}},
                      ink);
            pen.line({{x - 0.05f, 0.54f}, {x - 0.02f, 0.525f}}, 0.018f, paper);
            continue;
        }

        pen.line({{x - 0.075f, 0.525f}, {x, 0.5f}, {x + 0.075f, 0.525f}}, 0.028f, ink);
        pen.curve({{x - 0.07f, 0.57f}, {x, 0.54f}, {x + 0.07f, 0.57f}, {x, 0.595f}}, ink);
        pen.canvas.fillCircle(pen.at(x - 0.015f, 0.562f), 0.012f * pen.box.width, paper);
    }

    if (hasShades)
        pen.line({{0.46f, 0.52f}, {0.54f, 0.52f}}, 0.025f, ink);

    pen.line({{0.53f, 0.57f}, {0.555f, 0.67f}, {0.5f, 0.69f}, {0.46f, 0.68f}}, 0.022f, ink);

    if (hasMoustache)
        pen.curve({{0.36f, 0.755f}, {0.43f, 0.71f}, {0.5f, 0.72f}, {0.57f, 0.71f}, {0.64f, 0.755f}, {0.5f, 0.75f}},
                  ink);

    pen.curve({{0.4f, 0.77f}, {0.46f, 0.752f}, {0.5f, 0.76f}, {0.54f, 0.752f}, {0.6f, 0.77f}, {0.5f, 0.797f}},
              ink);
}

void drawTwig(Canvas& canvas, Dice& dice, Vec2 from, float angle, float length, float width, int depth)
{
    auto ink = hex(0x1d1613);
    auto through = Points {from};
    auto point = from;

    for (int i = 0; i < 4; ++i)
    {
        angle += dice.between(-24.f, 24.f);
        point.x += 0.25f * length * std::cos(radians(angle));
        point.y += 0.25f * length * std::sin(radians(angle));
        through.push_back(point);

        if (depth > 0 && i > 0)
        {
            auto side = i % 2 == 0 ? 1.f : -1.f;
            // Drawn one by one: compilers disagree on the order of a call's arguments.
            auto twigAngle = angle + side * dice.between(35.f, 70.f);
            auto twigLength = length * dice.between(0.45f, 0.62f);
            drawTwig(canvas, dice, point, twigAngle, twigLength, width * 0.6f, depth - 1);
        }
    }

    canvas.drawCurve(through, width, ink);

    if (depth == 0)
    {
        auto along = Vec2 {std::cos(radians(angle)), std::sin(radians(angle))};
        auto across = Vec2 {-along.y, along.x};
        auto size = dice.between(9.f, 19.f);
        canvas.fillCurve({{point.x, point.y},
                          {point.x + size * (along.x + 0.5f * across.x), point.y + size * (along.y + 0.5f * across.y)},
                          {point.x + 2.2f * size * along.x, point.y + 2.2f * size * along.y},
                          {point.x + size * (along.x - 0.5f * across.x), point.y + size * (along.y - 0.5f * across.y)}},
                         ink);
    }
}

// A letter stretched to a box, its capitals filling it.
void drawStretched(Canvas& canvas, char letter, const Box2& box, const Rgba& colour)
{
    constexpr auto size = 300.f;
    auto text = std::string(1, letter);
    auto options = TextOptions {.bold = true};
    auto width = measureText(text, size, options).width;
    auto picture = Canvas {static_cast<int>(width) + 8, static_cast<int>(0.716f * size) + 8};
    picture.clear(colour.withAlpha(0.f));
    picture.drawText(text, {4.f, picture.getHeight() - 4.f}, size, colour, options);
    canvas.drawCanvas(picture, box);
}

void drawCapedFigure(const Pen& pen, const Rgba& suit, const Rgba& cape, const Rgba& skin)
{
    auto ink = hex(0x111015);
    pen.curve({{0.5f, 0.2f}, {0.75f, 0.32f}, {1.f, 0.7f}, {0.86f, 0.86f}, {0.72f, 0.8f}, {0.55f, 0.9f}, {0.36f, 0.72f}}, ink);
    pen.curve({{0.5f, 0.23f}, {0.73f, 0.35f}, {0.95f, 0.69f}, {0.85f, 0.81f}, {0.72f, 0.75f}, {0.56f, 0.84f}, {0.4f, 0.7f}}, cape);

    // Legs in a leap, the body, and a fist held up.
    pen.line({{0.42f, 0.62f}, {0.3f, 0.78f}, {0.36f, 0.97f}}, 0.17f, ink);
    pen.line({{0.5f, 0.62f}, {0.62f, 0.76f}, {0.84f, 0.88f}}, 0.17f, ink);
    pen.line({{0.42f, 0.62f}, {0.3f, 0.78f}, {0.36f, 0.95f}}, 0.12f, suit);
    pen.line({{0.5f, 0.62f}, {0.62f, 0.76f}, {0.82f, 0.87f}}, 0.12f, suit);
    pen.line({{0.36f, 0.34f}, {0.16f, 0.26f}, {0.12f, 0.06f}}, 0.15f, ink);
    pen.line({{0.36f, 0.34f}, {0.16f, 0.26f}, {0.12f, 0.08f}}, 0.1f, suit);
    pen.curve({{0.28f, 0.3f}, {0.48f, 0.25f}, {0.66f, 0.32f}, {0.58f, 0.64f}, {0.38f, 0.66f}}, ink);
    pen.curve({{0.32f, 0.33f}, {0.48f, 0.28f}, {0.62f, 0.34f}, {0.55f, 0.61f}, {0.4f, 0.63f}}, suit);
    pen.canvas.fillCircle(pen.at(0.12f, 0.05f), 0.09f * pen.box.width, skin);
    pen.canvas.fillCircle(pen.at(0.46f, 0.16f), 0.15f * pen.box.width, ink);
    pen.canvas.fillCircle(pen.at(0.46f, 0.165f), 0.12f * pen.box.width, skin);
    pen.curve({{0.33f, 0.15f}, {0.46f, 0.05f}, {0.59f, 0.15f}, {0.46f, 0.13f}}, cape);
    pen.line({{0.36f, 0.16f}, {0.55f, 0.16f}}, 0.05f, ink);
}

enum class GlassShape
{
    // On a stem, wide with a waist, narrow on a foot, and nearly straight.
    Stemmed,
    Waisted,
    Slim,
    Straight
};

// Half of how wide the glass is at a share of its height from the top, in shares
// of the box's width.
float glassWidthAt(GlassShape shape, float y)
{
    auto profile = Points {};

    if (shape == GlassShape::Stemmed)
        profile = {{0.44f, 0.f}, {0.48f, 0.12f}, {0.44f, 0.45f}, {0.3f, 0.76f}, {0.08f, 0.83f}, {0.07f, 0.93f}, {0.36f, 1.f}};
    if (shape == GlassShape::Waisted)
        profile = {{0.46f, 0.f}, {0.49f, 0.14f}, {0.42f, 0.4f}, {0.31f, 0.72f}, {0.3f, 0.92f}, {0.35f, 1.f}};
    if (shape == GlassShape::Slim)
        profile = {{0.48f, 0.f}, {0.49f, 0.2f}, {0.44f, 0.55f}, {0.31f, 0.84f}, {0.26f, 0.92f}, {0.4f, 1.f}};
    if (shape == GlassShape::Straight)
        profile = {{0.49f, 0.f}, {0.48f, 0.16f}, {0.42f, 0.5f}, {0.37f, 0.9f}, {0.4f, 1.f}};

    for (std::size_t i = 1; i < profile.size(); ++i)
        if (y <= profile[i].y)
        {
            auto share = (y - profile[i - 1].y) / (profile[i].y - profile[i - 1].y);
            auto eased = share * share * (3.f - 2.f * share);
            return profile[i - 1].x + eased * (profile[i].x - profile[i - 1].x);
        }

    return profile.back().x;
}

// A tall glass of pale beer under a deep head of froth.
void drawBeer(const Pen& pen, GlassShape shape, const Rgba& light, const Rgba& dark, const Rgba& badge)
{
    auto foam = hex(0xaaa384);
    auto shade = hex(0x7d7658);
    auto glass = hex(0x8f917c);
    constexpr auto froth = 0.16f;

    auto between = [&](float top, float bottom, float inset)
    {
        auto outline = Points {};
        constexpr auto steps = 32;

        for (auto side: {1.f, -1.f})
            for (int i = 0; i <= steps; ++i)
            {
                auto share = static_cast<float>(side > 0.f ? i : steps - i) / steps;
                auto y = top + (bottom - top) * share;
                outline.push_back({0.5f + side * std::max(glassWidthAt(shape, y) - inset, 0.01f), y});
            }

        return outline;
    };

    // The thick glass of the foot, the beer down to it, and the froth, whose top
    // bulges over the brim.
    auto beerEnds = shape == GlassShape::Stemmed ? 0.8f : 0.93f;
    pen.polygon(between(0.f, 1.f, 0.f), Paint::linear(pen.at(0.f, 0.f), pen.at(1.f, 0.f), glass, shade));
    pen.polygon(between(froth, beerEnds, 0.03f), Paint::linear(pen.at(0.1f, 0.f), pen.at(0.9f, 0.f), light, dark));
    pen.polygon(between(0.01f, froth, 0.02f), Paint::linear(pen.at(0.2f, 0.f), pen.at(1.f, 0.f), foam, shade));
    auto brim = pen.at(0.5f, 0.012f);
    auto reach = glassWidthAt(shape, 0.f) * pen.box.width;
    pen.canvas.fillEllipse({brim.x - reach, brim.y - 0.14f * reach, 2.f * reach, 0.28f * reach}, foam);

    // Bubbles where the froth meets the beer, and the light down one side.
    for (int i = 0; i < 9; ++i)
    {
        auto across = 0.5f + (static_cast<float>(i) - 4.f) * 0.095f;
        pen.canvas.fillCircle(pen.at(across, froth + (i % 2 == 0 ? 0.004f : -0.003f)), 0.05f * pen.box.width, mix(foam, shade, 0.1f * static_cast<float>(i)));
    }

    pen.line({{0.25f, 0.27f}, {0.29f, 0.48f}, {0.34f, 0.7f}}, 0.05f, mix(light, foam, 0.7f));

    // A badge without a name.
    auto middle = pen.at(0.5f, 0.25f);
    auto size = 0.23f * pen.box.width;
    auto box = Box2 {middle.x - size, middle.y - 0.6f * size, 2.f * size, 1.2f * size};
    pen.canvas.fillEllipse(box, badge);
    pen.canvas.strokeEllipse(box, 0.12f * size, foam);

    for (auto grain: {-1.f, 0.f, 1.f})
        pen.canvas.fillCircle({middle.x + 0.42f * size * grain, middle.y + (grain == 0.f ? -0.14f : 0.1f) * size}, 0.15f * size, foam);
}

Canvas cleared(int width, int height, std::uint32_t colour)
{
    auto canvas = Canvas {width, height};
    canvas.clear(hex(colour, 0.f));
    return canvas;
}
} // namespace

ShirtPrint slogan()
{
    auto white = hex(0xe8e6e0);
    auto canvas = cleared(1024, 440, 0xe8e6e0);
    drawArched(canvas,
               "COUNT ME IN",
               {.top = {512.f, 190.f}, .radius = 1500.f, .spacing = 0.03f, .bridge = 8.f, .bridgeColour = hex(0x1a1a1c)},
               980.f,
               white);

    auto y = 340.f;
    auto triangle = [&](float x, float direction)
    {
        canvas.fillPolygon({{x - 34.f * direction, y - 40.f}, {x + 34.f * direction, y}, {x - 34.f * direction, y + 40.f}}, white);
    };

    triangle(232.f, -1.f);
    triangle(292.f, -1.f);
    canvas.fillCircle({412.f, y}, 38.f, white);
    triangle(526.f, 1.f);
    canvas.fillRect({610.f, y - 38.f, 24.f, 76.f}, white);
    canvas.fillRect({652.f, y - 38.f, 24.f, 76.f}, white);
    canvas.fillRect({752.f, y - 36.f, 72.f, 72.f}, white);
    return {std::move(canvas), {0.27f, 0.116f}, 0.085f};
}

ShirtPrint fourFaces()
{
    auto canvas = cleared(1024, 1260, 0x15172b);
    drawArched(canvas,
               "THE LOUD NEIGHBOURS",
               {.top = {512.f, 128.f}, .radius = 1300.f, .spacing = 0.02f},
               960.f,
               hex(0x12142a));

    constexpr auto left = 62.f;
    constexpr auto top = 240.f;
    constexpr auto side = 444.f;
    constexpr auto gap = 12.f;
    canvas.fillRect({left - gap, top - gap, 2.f * side + 3.f * gap, 2.f * side + 3.f * gap}, hex(0x17171f));

    const Rgba colours[] = {hex(0xc42a3e), hex(0xe4e0d6), hex(0xe2c022), hex(0xa8203a)};
    const Fringe fringes[] = {Fringe::Swept, Fringe::Straight, Fringe::Curly, Fringe::Parted};

    for (int i = 0; i < 4; ++i)
    {
        auto column = static_cast<float>(i % 2);
        auto row = static_cast<float>(i / 2);
        auto box = Box2 {left + column * (side + gap), top + row * (side + gap), side, side};
        canvas.fillRect(box, colours[i]);
        drawPortrait({canvas, box, i == 1}, fringes[i], i == 2, i == 3);
    }

    return {std::move(canvas), {0.265f, 0.326f}, 0.075f};
}

ShirtPrint twigs()
{
    auto canvas = cleared(1024, 1024, 0x1d1613);
    auto dice = Dice {17};

    // From the wearer's left shoulder, which is on the picture's right.
    drawTwig(canvas, dice, {900.f, 30.f}, 130.f, 640.f, 24.f, 3);
    drawTwig(canvas, dice, {920.f, 120.f}, 118.f, 560.f, 19.f, 3);
    drawTwig(canvas, dice, {780.f, 30.f}, 142.f, 560.f, 17.f, 3);

    // Blots where the ink is thickest, at the shoulder.
    for (int i = 0; i < 26; ++i)
    {
        auto middle = Vec2 {dice.between(620.f, 930.f), dice.between(50.f, 330.f)};
        auto blot = Points {};

        for (int j = 0; j < 9; ++j)
        {
            auto angle = radians(40.f * static_cast<float>(j));
            auto reach = dice.between(8.f, 34.f);
            blot.push_back({middle.x + reach * std::cos(angle), middle.y + reach * std::sin(angle)});
        }

        canvas.fillCurve(blot, hex(0x1d1613));
    }

    auto red = hex(0xa5262a);
    canvas.drawCurve({{318.f, 470.f}, {300.f, 520.f}, {322.f, 590.f}}, 17.f, red);
    canvas.drawCurve({{372.f, 462.f}, {362.f, 530.f}, {380.f, 584.f}}, 17.f, red);
    canvas.drawCurve({{296.f, 540.f}, {340.f, 516.f}, {396.f, 520.f}}, 13.f, red);
    return {std::move(canvas), {0.33f, 0.33f}, 0.035f, 0.035f};
}

ShirtPrint handwriting()
{
    auto ink = hex(0x1d1613);
    auto canvas = cleared(1024, 420, 0x1d1613);
    canvas.drawText("wander on", {500.f, 250.f}, 210.f, ink, {.align = TextAlign::Centre, .italic = true, .letterSpacing = -0.03f, .rotation = -5.f});
    canvas.drawCurve({{130.f, 330.f}, {360.f, 350.f}, {700.f, 290.f}, {930.f, 240.f}, {880.f, 300.f}, {760.f, 340.f}}, 11.f, ink);
    return {std::move(canvas), {0.27f, 0.11f}, 0.09f};
}

ShirtPrint lensEmblem()
{
    auto white = hex(0xd9dad6);
    auto black = hex(0x141416);
    auto canvas = cleared(1024, 620, 0xd9dad6);
    constexpr auto middle = Vec2 {512.f, 310.f};

    // A lens: how far its edge is from the middle line at this distance.
    auto edge = [](float x)
    { return 285.f * std::pow(std::max(1.f - std::pow(std::abs(x) / 500.f, 2.6f), 0.f), 0.6f); };

    auto outline = Points {};

    for (auto direction: {1.f, -1.f})
        for (int i = 0; i <= 50; ++i)
        {
            auto x = direction * (-500.f + 20.f * static_cast<float>(i));
            outline.push_back({middle.x + x, middle.y - direction * edge(x)});
        }

    canvas.fillPolygon(outline, black);
    canvas.drawPolyline(outline, 9.f, white, true);

    for (int i = -8; i <= 8; ++i)
    {
        // Lines that swell apart in the middle, as over a ball.
        auto share = static_cast<float>(i) / 9.f;
        auto line = Points {};

        for (int j = -24; j <= 24; ++j)
        {
            auto x = 20.f * static_cast<float>(j);
            line.push_back({middle.x + x, middle.y + share * edge(x)});
        }

        canvas.drawPolyline(line, 7.5f, white);
    }

    // The letters are holes with a white rim.
    struct Letter
    {
        char letter;
        Box2 box;
    };

    for (const auto& [letter, box]: {Letter {'h', {150.f, 130.f, 200.f, 350.f}},
                                     Letter {'U', {376.f, 90.f, 260.f, 440.f}},
                                     Letter {'M', {662.f, 150.f, 220.f, 320.f}}})
    {
        for (int i = 0; i < 12; ++i)
        {
            auto angle = radians(30.f * static_cast<float>(i));
            drawStretched(canvas, letter, {box.x + 15.f * std::cos(angle), box.y + 15.f * std::sin(angle), box.width, box.height}, white);
        }

        drawStretched(canvas, letter, box, black);
    }

    return {std::move(canvas), {0.205f, 0.124f}, 0.105f};
}

ShirtPrint inkedFace()
{
    auto ink = hex(0x131416);
    auto paper = hex(0xe6e5df);
    auto grey = hex(0xa7a8a5);
    auto canvas = cleared(1024, 1160, 0x1c6b48);
    auto bounds = canvas.getBounds();
    canvas.fillRect(bounds, hex(0x1c6b48));

    for (int row = 0; row < 40; ++row)
        for (int column = 0; column < 36; ++column)
        {
            auto x = 30.f * static_cast<float>(column) + (row % 2 == 0 ? 0.f : 15.f);
            auto y = 30.f * static_cast<float>(row);
            canvas.fillCircle({x, y}, 4.f + 5.f * y / bounds.height, hex(0x124a33));
        }

    auto pen = Pen {canvas, {240.f, 70.f, 784.f, 1090.f}};

    // Shoulders, hair behind, neck and face.
    pen.curve({{0.02f, 1.f}, {0.12f, 0.9f}, {0.4f, 0.84f}, {0.7f, 0.84f}, {0.98f, 0.92f}, {1.f, 1.f}}, paper);
    pen.curve({{0.5f, 0.f}, {0.82f, 0.07f}, {0.98f, 0.3f}, {0.95f, 0.6f}, {0.84f, 0.8f}, {0.7f, 0.72f}, {0.3f, 0.72f}, {0.14f, 0.78f}, {0.04f, 0.55f}, {0.05f, 0.25f}, {0.22f, 0.06f}}, ink);
    pen.polygon({{0.38f, 0.66f}, {0.68f, 0.66f}, {0.72f, 0.9f}, {0.52f, 0.96f}, {0.34f, 0.9f}}, grey);
    pen.curve({{0.2f, 0.3f}, {0.2f, 0.5f}, {0.28f, 0.66f}, {0.42f, 0.78f}, {0.52f, 0.8f}, {0.64f, 0.75f}, {0.78f, 0.62f}, {0.83f, 0.46f}, {0.82f, 0.28f}, {0.5f, 0.14f}}, paper);

    // Locks across the forehead, with white strands in the black.
    pen.polygon({{0.12f, 0.46f}, {0.14f, 0.16f}, {0.5f, 0.06f}, {0.86f, 0.16f}, {0.9f, 0.5f}, {0.8f, 0.36f}, {0.7f, 0.28f}, {0.62f, 0.32f}, {0.56f, 0.24f}, {0.42f, 0.35f}, {0.4f, 0.28f}, {0.24f, 0.4f}, {0.22f, 0.34f}}, ink);

    for (int i = 0; i < 7; ++i)
    {
        auto x = 0.1f + 0.05f * static_cast<float>(i);
        pen.line({{0.5f, 0.03f + 0.012f * static_cast<float>(i)}, {x + 0.12f, 0.14f}, {x, 0.34f - 0.02f * static_cast<float>(i)}}, 0.007f, paper);
        pen.line({{0.54f, 0.03f + 0.012f * static_cast<float>(i)}, {0.9f - x, 0.13f}, {1.f - 0.8f * x, 0.4f - 0.03f * static_cast<float>(i)}}, 0.007f, paper);
    }

    for (auto side: {-1.f, 1.f})
    {
        auto x = 0.51f + side * 0.15f;
        pen.line({{x - side * 0.09f, 0.4f}, {x, 0.365f}, {x + side * 0.11f, 0.39f}}, 0.022f, ink);
        pen.curve({{x - 0.1f, 0.47f}, {x, 0.43f}, {x + 0.1f, 0.47f}, {x, 0.505f}}, hex(0xf6f5f0));
        pen.canvas.fillCircle(pen.at(x, 0.465f), 0.043f * pen.box.width, ink);
        pen.canvas.fillCircle(pen.at(x - 0.015f, 0.455f), 0.013f * pen.box.width, paper);
        pen.line({{x - side * 0.1f, 0.472f}, {x, 0.43f}, {x + side * 0.13f, 0.455f}}, 0.024f, ink);
        pen.line({{x + side * 0.05f, 0.512f}, {x + side * 0.1f, 0.49f}}, 0.008f, ink);
    }

    pen.line({{0.54f, 0.5f}, {0.565f, 0.585f}, {0.51f, 0.6f}, {0.47f, 0.59f}}, 0.011f, ink);
    pen.curve({{0.4f, 0.675f}, {0.47f, 0.65f}, {0.51f, 0.662f}, {0.55f, 0.65f}, {0.63f, 0.675f}, {0.52f, 0.72f}}, ink);
    pen.line({{0.42f, 0.676f}, {0.52f, 0.684f}, {0.61f, 0.676f}}, 0.008f, paper);

    for (int i = 0; i < 9; ++i)
    {
        auto y = 0.52f + 0.022f * static_cast<float>(i);
        pen.line({{0.79f - 0.016f * static_cast<float>(i), y}, {0.7f - 0.014f * static_cast<float>(i), y + 0.035f}}, 0.008f, ink);
    }

    // The burst, on the wearer's right.
    constexpr auto middle = Vec2 {258.f, 430.f};

    for (auto grown: {16.f, 0.f})
    {
        auto star = Points {};

        for (int i = 0; i < 28; ++i)
        {
            auto angle = radians(360.f * static_cast<float>(i) / 28.f);
            auto reach = i % 2 == 0 ? 1.f + 0.1f * std::sin(5.f * angle) : 0.76f;
            star.push_back({middle.x + (232.f * reach + grown) * std::cos(angle), middle.y + (170.f * reach + grown) * std::sin(angle)});
        }

        canvas.fillPolygon(star, grown > 0.f ? ink : hex(0xe4e6c4));
    }

    canvas.drawText("SLAP!", {middle.x, middle.y + 4.f}, 128.f, hex(0xb9cc2c), {.align = TextAlign::Centre, .anchor = TextAnchor::Middle, .bold = true, .italic = true, .rotation = -9.f, .outline = 9.f, .outlineColour = ink});
    return {std::move(canvas), {0.29f, 0.328f}, 0.07f, -0.005f};
}

ShirtPrint pennant()
{
    auto white = hex(0xc9cbca);
    auto canvas = cleared(1024, 800, 0xc9cbca);
    canvas.drawPolyline({{300.f, 70.f}, {800.f, 40.f}, {760.f, 430.f}, {250.f, 450.f}}, 9.f, white, true);
    canvas.drawCurve({{262.f, 360.f}, {420.f, 300.f}, {560.f, 330.f}, {700.f, 180.f}, {796.f, 60.f}}, 9.f, white);
    canvas.drawCurve({{258.f, 400.f}, {440.f, 350.f}, {600.f, 370.f}, {774.f, 300.f}}, 7.f, white);
    auto options = TextOptions {.align = TextAlign::Centre, .bold = true, .letterSpacing = 0.04f, .outline = 8.f, .outlineColour = white, .hollow = true};
    canvas.drawText("LEEWARD", {512.f, 700.f}, textSizeForWidth("LEEWARD", 960.f, options), white, options);
    return {std::move(canvas), {0.33f, 0.258f}, 0.09f};
}

ShirtPrint comicCover()
{
    auto ink = hex(0x121117);
    auto paper = hex(0xe8e6da);
    auto skin = hex(0xe0a878);
    auto canvas = cleared(1024, 1390, 0x121117);
    canvas.fillRect(canvas.getBounds(), ink);
    canvas.fillRect({0.f, 0.f, 1024.f, 96.f}, Paint::checkerboard(48.f, paper, ink));

    // A moth's wings behind the title.
    auto magenta = hex(0xc4357f);
    auto wings = Points {{512.f, 150.f}, {600.f, 215.f}, {760.f, 130.f}, {1000.f, 190.f}, {960.f, 430.f}, {830.f, 560.f}, {860.f, 760.f}, {680.f, 730.f}, {512.f, 860.f}};

    for (int i = 7; i > 0; --i)
        wings.push_back({1024.f - wings[static_cast<std::size_t>(i)].x, wings[static_cast<std::size_t>(i)].y});

    canvas.fillPolygon(wings, magenta);

    canvas.fillCircle({560.f, 780.f}, 265.f, hex(0xe3b52a));
    canvas.fillCircle({560.f, 780.f}, 215.f, hex(0xefd36a));
    drawCapedFigure({canvas, {40.f, 560.f, 330.f, 520.f}}, hex(0x8a93a0), hex(0x3a4a86), skin);
    drawCapedFigure({canvas, {690.f, 640.f, 300.f, 450.f}, true}, hex(0x4f8a4a), hex(0xd8782c), skin);
    drawCapedFigure({canvas, {330.f, 480.f, 460.f, 660.f}}, hex(0x3f74b8), hex(0x7a8794), skin);

    auto options = TextOptions {.align = TextAlign::Centre, .bold = true, .letterSpacing = 0.01f, .outline = 16.f, .outlineColour = ink};
    canvas.drawText("LOUDMAN", {512.f, 440.f}, textSizeForWidth("LOUDMAN", 930.f, options), Paint::linear({0.f, 270.f}, {0.f, 440.f}, hex(0xf6dc3a), hex(0xeeb21e)), options);
    canvas.drawText("SINGS TO THE BACK ROW", {512.f, 205.f}, 52.f, paper, {.align = TextAlign::Centre, .bold = true, .letterSpacing = 0.06f});

    // Three small panels with a drawing in each.
    for (int i = 0; i < 3; ++i)
    {
        auto x = 60.f + 312.f * static_cast<float>(i);
        auto box = Box2 {x, 1150.f, 280.f, 200.f};
        canvas.fillRect(box, paper);
        canvas.fillRect(box.inset(12.f), i == 1 ? hex(0x9db6c8) : hex(0xd9d3c0));
        canvas.fillEllipse({x + 40.f, 1190.f, 90.f, 110.f}, ink);
        canvas.fillEllipse({x + 52.f, 1210.f, 66.f, 80.f}, skin);
        canvas.fillEllipse({x + 150.f, 1180.f, 105.f, 62.f}, paper);
        canvas.fillPolygon({{x + 30.f, 1338.f}, {x + 60.f, 1290.f}, {x + 115.f, 1290.f}, {x + 150.f, 1338.f}}, i == 2 ? hex(0xb03a34) : hex(0x3a4a86));

        for (int line = 0; line < 2; ++line)
            canvas.drawLine({x + 172.f, 1202.f + 18.f * static_cast<float>(line)}, {x + 234.f, 1202.f + 18.f * static_cast<float>(line)}, 6.f, ink);
    }

    return {std::move(canvas), {0.265f, 0.36f}, 0.055f};
}

ShirtPrint fourGlasses()
{
    auto canvas = cleared(1280, 1180, 0xe6e6e0);
    auto centred = TextOptions {.align = TextAlign::Centre, .bold = true};
    canvas.drawText("Tough Decision", {640.f, 150.f}, textSizeForWidth("Tough Decision", 1060.f, centred), hex(0xd6d23a), centred);
    canvas.drawText("which of these gets to be mine?", {640.f, 250.f}, 62.f, hex(0xe6e6e0), {.align = TextAlign::Centre, .letterSpacing = 0.09f});

    drawBeer({canvas, {40.f, 345.f, 215.f, 800.f}}, GlassShape::Stemmed, hex(0xbfae48), hex(0x978022), hex(0x7d5a1c));
    drawBeer({canvas, {310.f, 365.f, 310.f, 790.f}}, GlassShape::Waisted, hex(0xc8b05c), hex(0x9f802e), hex(0x3a4258));
    drawBeer({canvas, {690.f, 350.f, 235.f, 800.f}}, GlassShape::Slim, hex(0xc4ae50), hex(0x9b8028), hex(0x5e2a24));
    drawBeer({canvas, {975.f, 370.f, 285.f, 785.f}}, GlassShape::Straight, hex(0xc6b658), hex(0xa08a30), hex(0x2f4f3c));
    return {std::move(canvas), {0.37f, 0.341f}, 0.075f};
}

ShirtPrint smallMark()
{
    auto white = hex(0xe8e4e0);
    auto canvas = cleared(256, 256, 0xe8e4e0);
    canvas.fillCurve({{30.f, 150.f}, {110.f, 90.f}, {226.f, 110.f}, {130.f, 170.f}}, white);
    return {std::move(canvas), {0.026f, 0.026f}, 0.1f, 0.075f};
}
} // namespace Avenger::Characters::CastPrints
