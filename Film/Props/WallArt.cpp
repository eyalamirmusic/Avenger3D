#include "Film/Props/WallArt.h"

#include "Film/Kit/Canvas/CanvasSurface.h"
#include "Film/Kit/Materials/Materials.h"
#include "Film/Kit/Shapes/Shapes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <numbers>
#include <string_view>
#include <vector>

namespace Avenger::Props
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

// Broken letters written with a broad pen held at a slant. Strokes are in pen
// widths: x to the right, y up from the line; small letters are 5 high.
struct Letter
{
    float width = 0.f;
    std::vector<Points> strokes;
};

const std::map<char, Letter>& brokenLetters()
{
    // A stem with its diamond head and foot.
    auto stem = [](float x, float top = 5.f) -> Points
    { return {{x - 0.45f, top - 0.55f}, {x, top - 1.f}, {x, 1.f}, {x + 0.5f, 0.45f}}; };

    static const auto letters = std::map<char, Letter> {
        {'a', {3.7f, {{{0.6f, 4.2f}, {1.3f, 4.7f}, {2.4f, 4.f}, {2.4f, 1.f}, {2.9f, 0.45f}}, {{2.3f, 2.9f}, {0.7f, 2.3f}, {0.7f, 1.f}, {1.3f, 0.45f}, {2.3f, 1.2f}}}}},
        {'d', {3.8f, {{{0.2f, 6.9f}, {1.1f, 6.3f}, {2.6f, 4.6f}, {2.6f, 1.2f}, {1.6f, 0.4f}, {0.7f, 1.1f}, {0.7f, 3.8f}, {1.6f, 4.6f}, {2.5f, 3.9f}}}}},
        {'e', {3.3f, {{{0.7f, 2.3f}, {2.3f, 3.2f}, {2.3f, 4.1f}, {1.6f, 4.6f}, {0.7f, 3.9f}, {0.7f, 1.1f}, {1.4f, 0.4f}, {2.5f, 1.1f}}}}},
        {'g', {3.8f, {{{2.6f, 4.f}, {1.6f, 4.6f}, {0.7f, 3.9f}, {0.7f, 1.4f}, {1.5f, 0.7f}, {2.6f, 1.6f}}, {{2.3f, 4.7f}, {2.6f, 4.1f}, {2.6f, -0.9f}, {1.6f, -1.7f}, {0.4f, -1.1f}}}}},
        {'h', {4.f, {{{0.4f, 7.3f}, {0.8f, 6.8f}, {0.8f, 1.f}, {1.3f, 0.45f}}, {{0.9f, 3.9f}, {1.9f, 4.7f}, {2.7f, 4.f}, {2.7f, 0.9f}, {2.f, -0.6f}}}}},
        {'i', {1.9f, {stem(0.8f), {{0.6f, 6.9f}, {1.1f, 6.4f}}}}},
        {'m', {5.9f, {stem(0.8f), {{0.9f, 3.9f}, {1.9f, 4.6f}, {2.7f, 4.f}, {2.7f, 1.f}, {3.2f, 0.45f}}, {{2.8f, 3.9f}, {3.8f, 4.6f}, {4.6f, 4.f}, {4.6f, 1.f}, {5.1f, 0.45f}}}}},
        {'n', {4.f, {stem(0.8f), {{0.9f, 3.9f}, {1.9f, 4.6f}, {2.7f, 4.f}, {2.7f, 1.f}, {3.2f, 0.45f}}}}},
        {'o', {3.6f, {{{1.6f, 4.6f}, {0.7f, 3.9f}, {0.7f, 1.1f}, {1.6f, 0.4f}, {2.5f, 1.1f}, {2.5f, 3.9f}, {1.6f, 4.6f}}}}},
        {'r', {3.f, {stem(0.8f), {{0.9f, 3.8f}, {1.6f, 4.5f}, {2.4f, 4.f}}}}},
        {'s', {3.4f, {{{2.5f, 4.1f}, {1.6f, 4.6f}, {0.7f, 3.9f}, {0.8f, 3.1f}, {2.4f, 2.1f}, {2.5f, 1.2f}, {1.6f, 0.4f}, {0.5f, 1.f}}}}},
        {'t', {2.8f, {{{0.5f, 6.1f}, {0.9f, 5.6f}, {0.9f, 1.1f}, {1.5f, 0.45f}, {2.2f, 0.9f}}, {{0.2f, 4.4f}, {2.1f, 4.4f}}}}},
        {'v', {3.8f, {{{0.2f, 5.f}, {0.8f, 4.3f}, {0.8f, 1.5f}, {1.8f, 0.4f}, {2.7f, 1.4f}, {2.7f, 3.9f}, {2.f, 4.7f}}}}},
    };
    return letters;
}

float brokenTextWidth(std::string_view text)
{
    auto width = 0.f;

    for (auto character: text)
    {
        auto found = brokenLetters().find(character);
        width += found == brokenLetters().end() ? 2.2f : found->second.width;
    }

    return width;
}

// Writes the text centred on `middle`, as wide as `width`, the line at its y.
void writeBroken(Canvas& canvas,
                 std::string_view text,
                 Vec2 middle,
                 float width,
                 const Paint& paint)
{
    auto pen = width / brokenTextWidth(text);
    auto x = middle.x - 0.5f * width;

    // The nib's two corners.
    auto nib = Vec2 {0.5f * pen, -0.42f * pen};

    for (auto character: text)
    {
        auto found = brokenLetters().find(character);

        if (found == brokenLetters().end())
        {
            x += 2.2f * pen;
            continue;
        }

        for (const auto& stroke: found->second.strokes)
            for (std::size_t i = 0; i + 1 < stroke.size(); ++i)
            {
                auto from = Vec2 {x + stroke[i].x * pen, middle.y - stroke[i].y * pen};
                auto to = Vec2 {x + stroke[i + 1].x * pen, middle.y - stroke[i + 1].y * pen};
                canvas.fillPolygon({from - nib, from + nib, to + nib, to - nib}, paint);
                canvas.drawLine(from - nib, from + nib, 0.12f * pen, paint);
                canvas.drawLine(to - nib, to + nib, 0.12f * pen, paint);
                canvas.drawLine(from - nib, to - nib, 0.12f * pen, paint);
                canvas.drawLine(from + nib, to + nib, 0.12f * pen, paint);
            }

        x += found->second.width * pen;
    }
}

float noiseAt(int x, int y)
{
    auto n = static_cast<std::uint32_t>(x) * 374761393u
             + static_cast<std::uint32_t>(y) * 668265263u;
    n = (n ^ (n >> 13u)) * 1274126177u;
    return static_cast<float>((n ^ (n >> 16u)) % 10000u) / 10000.f;
}

// Slow bumps between 0 and 1.
float softNoise(float x, float y)
{
    auto cellX = static_cast<int>(std::floor(x));
    auto cellY = static_cast<int>(std::floor(y));
    auto ease = [](float t) { return t * t * (3.f - 2.f * t); };
    auto u = ease(x - std::floor(x));
    auto v = ease(y - std::floor(y));
    auto low = std::lerp(noiseAt(cellX, cellY), noiseAt(cellX + 1, cellY), u);
    auto high = std::lerp(noiseAt(cellX, cellY + 1), noiseAt(cellX + 1, cellY + 1), u);
    return std::lerp(low, high, v);
}
} // namespace

Canvas drawBanner(float aspect)
{
    auto canvas = Canvas {2000, static_cast<int>(std::lround(2000.f / aspect)), 2.f};
    auto width = canvas.getWidth();
    auto height = canvas.getHeight();
    auto unit = std::min(width, height / 0.9f);
    canvas.clear(hex(0x141c2c));

    auto yellow = hex(0xe8c866);
    auto red = hex(0xa8262e);
    auto middle = 0.5f * width;
    writeBroken(canvas, "avenger", {middle, 0.42f * height}, 0.86f * unit, yellow);
    writeBroken(canvas, "ride the storm", {middle, 0.70f * height}, 0.84f * unit, red);

    auto line = std::string_view {"LIVE ROOM SESSIONS"};
    auto options = TextOptions {.align = TextAlign::Centre, .bold = true, .letterSpacing = 0.1f};
    canvas.drawText(line,
                    {middle, 0.9f * height},
                    textSizeForWidth(line, 0.8f * unit, options),
                    yellow,
                    options);
    canvas.addGrain({.speckle = 0.05f, .blotches = 0.1f, .size = 1.f, .seed = 9});
    return canvas;
}

Canvas drawSkyline(float aspect)
{
    auto canvas = Canvas {1500, static_cast<int>(std::lround(1500.f / aspect))};
    auto width = canvas.getWidth();
    auto height = canvas.getHeight();
    auto shore = 0.68f * height;
    canvas.fillRect(canvas.getBounds(),
                    Paint::linear({0, 0},
                                  {0, shore},
                                  {{0.f, hex(0x0a1030)},
                                   {0.55f, hex(0x2c2c66)},
                                   {0.85f, hex(0x9a4c6c)},
                                   {1.f, hex(0xf0a060)}}));

    auto moon = Vec2 {0.8f * width, 0.2f * height};
    canvas.fillCircle(moon, 190, Paint::radial(moon, 190, hex(0xfff0d0, 0.4f), hex(0xfff0d0, 0.f)));
    canvas.fillCircle(moon, 38, hex(0xfff4dc));

    for (int i = 0; i < 130; ++i)
        canvas.fillCircle({noiseAt(i, 1) * width, noiseAt(i, 2) * 0.45f * height},
                          0.6f + 1.2f * noiseAt(i, 3),
                          hex(0xffffff, 0.3f + 0.6f * noiseAt(i, 4)));

    // Two rows of towers; the nearer is darker and has the lit windows.
    for (int row = 0; row < 2; ++row)
    {
        auto isNear = row == 1;
        auto x = -20.f;

        for (int i = 0; x < width; ++i)
        {
            auto chance = [&](int salt) { return noiseAt(i + 97 * row, salt + 10); };
            auto across = (isNear ? 46.f : 38.f) + 70.f * chance(1);
            auto bulge = std::exp(-std::pow((x / width - 0.42f) * 3.2f, 2.f));
            auto tall = (0.1f + 0.2f * chance(2) + (isNear ? 0.2f : 0.3f) * bulge * (0.4f + chance(3)))
                        * height;
            auto top = shore - tall;
            auto wall = isNear ? hex(0x0d0f24) : hex(0x35305c);
            canvas.fillRect({x, top, across, tall}, wall);

            if (chance(4) > 0.55f)
                canvas.fillRect({x + 0.2f * across, top - 0.06f * height, 0.6f * across, 0.07f * height}, wall);
            if (chance(5) > 0.6f)
                canvas.drawLine({x + 0.5f * across, top}, {x + 0.5f * across, top - 0.14f * height}, 3, wall);
            if (chance(6) > 0.72f)
                canvas.fillPolygon({{x, top + 1}, {x + 0.5f * across, top - 0.09f * height}, {x + across, top + 1}}, wall);

            auto cell = isNear ? 9.f : 8.f;

            for (int c = 0; static_cast<float>(c + 1) * cell < across - 5.f; ++c)
                for (int r = 0; static_cast<float>(r + 1) * 12.f < tall - 5.f; ++r)
                {
                    auto lit = noiseAt(c + 31 * i, r + 57 * row);

                    if (lit < (isNear ? 0.55f : 0.72f))
                        continue;

                    auto colour = lit > 0.93f ? hex(0xbfe0ff) : hex(0xffd27a);
                    canvas.fillRect({x + 5.f + static_cast<float>(c) * cell,
                                     top + 7.f + static_cast<float>(r) * 12.f,
                                     4.6f,
                                     6.4f},
                                    colour.withAlpha((isNear ? 0.9f : 0.5f) * (0.5f + 0.5f * lit)));
                }

            x += across + 5.f * chance(7);
        }
    }

    // The river holds the city upside down, broken by ripples.
    canvas.fillRect({0, shore, width, height - shore},
                    Paint::linear({0, shore}, {0, height}, hex(0x54304e), hex(0x060a1e)));

    for (int i = 0; i < 420; ++i)
    {
        auto x = noiseAt(i, 40) * width;
        auto depth = noiseAt(i, 41);
        auto y = shore + 6.f + depth * depth * (height - shore);
        auto reach = 8.f + 44.f * noiseAt(i, 42) * (0.4f + depth);
        auto colour = noiseAt(i, 43) > 0.7f ? hex(0xbfd8ff) : hex(0xffc06a);
        canvas.drawLine({x - 0.5f * reach, y},
                        {x + 0.5f * reach, y},
                        1.f + 2.2f * depth,
                        colour.withAlpha(0.15f + 0.45f * noiseAt(i, 44) * (1.f - 0.6f * depth)));
    }

    canvas.fillRect({0, shore - 3, width, 7}, hex(0x05060f));
    canvas.addGrain({.speckle = 0.04f, .blotches = 0.03f, .size = 1.2f, .seed = 4});
    return canvas;
}

BannerParts addBanner(StageBuilder& builder, const BannerOptions& options)
{
    using namespace Shapes;
    auto parts = BannerParts {};
    auto size = options.size;
    parts.root = builder.group("Banner", options.placement, options.parent);

    // Kept folded in a box: sharp lines in a grid, alternately in and out. Hung
    // by its corners: it sags between them and falls in soft drapes.
    auto fold = [](float distance, float width)
    { return std::max(0.f, 1.f - std::abs(distance) / width); };

    auto depth = [=](float x, float z)
    {
        auto u = x / size.x + 0.5f;
        auto v = 0.5f - z / size.y;
        auto height = 0.f;

        for (int i = 1; i < 4; ++i)
        {
            auto wobble = 0.004f * std::sin(9.f * v + static_cast<float>(i));
            auto line = static_cast<float>(i) / 4.f * size.x - 0.5f * size.x;
            height += (i % 2 == 0 ? -1.f : 1.f) * 0.0028f * fold(x - line - wobble, 0.028f);
        }

        for (int i = 1; i < 3; ++i)
        {
            auto line = 0.5f * size.y - static_cast<float>(i) / 3.f * size.y;
            height += (i % 2 == 0 ? 1.f : -1.f) * 0.0026f
                      * fold(z - line + 0.003f * std::sin(11.f * u), 0.026f);
        }

        // Crumples of two sizes, and drapes that run down from the eyelets.
        height += 0.007f * (softNoise(7.f * u, 5.f * v + 3.f) - 0.5f);
        height += 0.0024f * (softNoise(21.f * u + 5.f, 13.f * v) - 0.5f);
        auto free = std::sin(pi * u);
        height += 0.009f * free * std::sin(2.f * pi * (2.1f * u + 0.35f * v)) * (0.35f + 0.65f * v);
        return std::max(0.002f, 0.02f + 1.9f * options.creases * height);
    };

    auto cloth = sheet(size.x, size.y, depth, {.columns = 150, .rows = 130, .thickness = 0.0006f});

    // The weave comes from the cloth's own material, the lettering over it.
    auto weave = Materials::wovenFabric(
        builder, {.colour = {0.8f, 0.8f, 0.8f}, .threadPitch = 0.0008f, .unevenness = 0.2f});
    weave.name = "BannerCloth";
    weave.baseColourFactor = {1.f, 1.f, 1.f, 1.f};
    weave.sheen = {};
    weave.roughnessFactor = 0.86f;
    weave.baseColourTexture =
        canvasTexture(builder, drawBanner(size.x / size.y), "BannerPrint");
    weave.baseColourTexture.transform = {.offset = {0.5f, 0.5f},
                                         .scale = {1.f / size.x, -1.f / size.y}};
    parts.cloth = builder.add("Cloth",
                              transformed(std::move(cloth), at({}, turnX(90.f))),
                              builder.material(weave),
                              {},
                              parts.root);

    // Brass eyelets in the corners and halfway along the top, each on a nail.
    auto brassFinish = Materials::nickel(builder, 0.3f);
    brassFinish.name = "Brass";
    brassFinish.baseColourFactor = {0.78f, 0.55f, 0.24f, 1.f};
    auto brass = builder.material(brassFinish);
    auto steel = builder.material(Materials::nickel(builder));
    auto eyelets = Primitive {};
    auto nails = Primitive {};

    auto addEyelet = [&](float x, float y)
    {
        auto z = depth(x, -y);
        append(eyelets,
               transformed(torus(0.0082f, 0.0026f, {.segments = 36, .around = 12}),
                           at({x, y, z + 0.0006f}, turnX(90.f))));
        append(nails,
               transformed(frustum(0.0062f, 0.0045f, 0.0045f, {.edge = 0.001f, .segments = 24}),
                           at({x, y, z + 0.0006f}, turnX(90.f))));
    };

    for (auto side: {-1.f, 1.f})
        for (auto level: {-1.f, 1.f})
            addEyelet(side * (0.5f * size.x - 0.024f), level * (0.5f * size.y - 0.024f));

    addEyelet(0.f, 0.5f * size.y - 0.024f);
    builder.add("Eyelets", std::move(eyelets), brass, {}, parts.root);
    builder.add("Nails", std::move(nails), steel, {}, parts.root);

    // A sewn hem all around.
    auto hem = Primitive {};
    auto thread = [&](Vec2 from, Vec2 to)
    {
        auto path = Vector<Vec3> {};

        for (int i = 0; i <= 60; ++i)
        {
            auto t = static_cast<float>(i) / 60.f;
            auto x = std::lerp(from.x, to.x, t);
            auto y = std::lerp(from.y, to.y, t);
            path.add({x, y, depth(x, -y) + 0.0001f});
        }

        append(hem, sweep(path, 0.0005f, {.smooth = false, .around = 6}));
    };

    auto x = 0.5f * size.x - 0.012f;
    auto y = 0.5f * size.y - 0.012f;
    thread({-x, -y}, {x, -y});
    thread({x, -y}, {x, y});
    thread({x, y}, {-x, y});
    thread({-x, y}, {-x, -y});
    builder.add("Hem",
                std::move(hem),
                builder.material("HemThread", {0.03f, 0.04f, 0.065f}, 0.9f),
                {},
                parts.root);
    return parts;
}

FramedPictureParts addFramedSkyline(StageBuilder& builder, const FramedPictureOptions& options)
{
    using namespace Shapes;
    auto parts = FramedPictureParts {};
    auto size = options.size;
    parts.root = builder.group("FramedSkyline", options.placement, options.parent);

    auto wood = Materials::wood(
        builder, {.tone = Materials::WoodTone::Walnut, .roughness = 0.4f});
    wood.baseColourFactor = {0.28f, 0.24f, 0.22f, 1.f};
    auto moulding = merged({transformed(frame(size, options.border, 0.022f, 0.003f),
                                        at({0.f, 0.f, 0.011f})),
                            transformed(frame({size.x - 2.f * options.border + 0.004f,
                                               size.y - 2.f * options.border + 0.004f},
                                              0.006f,
                                              0.014f,
                                              0.0015f),
                                        at({0.f, 0.f, 0.009f}))});
    builder.add("Frame", std::move(moulding), builder.material(wood), {}, parts.root);

    auto inner = Vec2 {size.x - 2.f * options.border, size.y - 2.f * options.border};
    auto mount = 0.13f * std::min(inner.x, inner.y);
    auto opening = Vec2 {inner.x - 2.f * mount, inner.y - 2.f * mount};
    builder.add("Mount",
                frame({inner.x + 0.002f, inner.y + 0.002f}, mount + 0.001f, 0.0024f, 0.0006f),
                builder.material("MountCard", {0.72f, 0.69f, 0.62f}, 0.9f),
                at({0.f, 0.f, 0.0062f}),
                parts.root);

    // Behind glass, so the print itself is glossy.
    auto print = printMaterial(builder, "Skyline", drawSkyline(opening.x / opening.y), 0.12f);
    builder.add("Print",
                makePanel(opening.x + 0.004f, opening.y + 0.004f),
                print,
                at({0.f, 0.f, 0.0055f}),
                parts.root);
    builder.add("Back",
                roundedBox({size.x - 0.01f, size.y - 0.01f, 0.003f}, 0.0005f, 1),
                builder.material("BackBoard", {0.2f, 0.13f, 0.07f}, 0.9f),
                at({0.f, 0.f, 0.0016f}),
                parts.root);
    return parts;
}
} // namespace Avenger::Props
