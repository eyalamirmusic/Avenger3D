#include "Film/Kit/Canvas/Canvas.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>

namespace Avenger
{
namespace
{
constexpr auto pi = std::numbers::pi_v<float>;

// A blur's radius is where its Gaussian has nearly faded.
constexpr auto blurToSigma = 0.5f;

void blendOver(Rgba& below, const Rgba& colour, float cover)
{
    auto alpha = colour.a * cover;

    if (alpha <= 0.f)
        return;

    if (alpha >= 1.f)
    {
        below = colour.withAlpha(1.f);
        return;
    }

    auto kept = below.a * (1.f - alpha);
    auto total = alpha + kept;
    auto share = alpha / total;
    below = {below.r + (colour.r - below.r) * share,
             below.g + (colour.g - below.g) * share,
             below.b + (colour.b - below.b) * share,
             total};
}

// Enough corners that an arc strays less than a twentieth of a pixel.
int stepsFor(float radius)
{
    return std::clamp(static_cast<int>(std::ceil(std::sqrt(radius) * 2.6f)), 4, 256);
}

void addArc(Points& points, Vec2 centre, Vec2 radius, float from, float to)
{
    auto turn = std::abs(to - from) / (pi * 0.5f);
    auto steps = std::max(
        1,
        static_cast<int>(std::ceil(
            turn * static_cast<float>(stepsFor(std::max(radius.x, radius.y))))));

    for (int i = 0; i <= steps; ++i)
    {
        auto angle = from + (to - from) * static_cast<float>(i) / static_cast<float>(steps);
        points.push_back({centre.x + radius.x * std::cos(angle),
                          centre.y + radius.y * std::sin(angle)});
    }
}

// Shapes in pixels.
Points rectangle(const Box2& box)
{
    return {{box.x, box.y},
            {box.x + box.width, box.y},
            {box.x + box.width, box.y + box.height},
            {box.x, box.y + box.height}};
}

Points roundedRectangle(const Box2& box, float radius)
{
    radius = std::min(radius, 0.5f * std::min(box.width, box.height));

    if (radius <= 0.f)
        return rectangle(box);

    auto points = Points {};
    auto both = Vec2 {radius, radius};
    auto left = box.x + radius;
    auto top = box.y + radius;
    auto right = box.x + box.width - radius;
    auto bottom = box.y + box.height - radius;
    addArc(points, {right, top}, both, -0.5f * pi, 0.f);
    addArc(points, {right, bottom}, both, 0.f, 0.5f * pi);
    addArc(points, {left, bottom}, both, 0.5f * pi, pi);
    addArc(points, {left, top}, both, pi, 1.5f * pi);
    return points;
}

Points ellipse(Vec2 centre, Vec2 radius)
{
    auto points = Points {};
    addArc(points, centre, radius, 0.f, 2.f * pi);
    points.pop_back();
    return points;
}

Points reversed(Points points)
{
    std::reverse(points.begin(), points.end());
    return points;
}

std::uint32_t hashOf(int x, int y, std::uint32_t seed)
{
    auto h = static_cast<std::uint32_t>(x) * 0x8da6b343u
             + static_cast<std::uint32_t>(y) * 0xd8163841u + seed * 0xcb1ab31fu;
    h = (h ^ (h >> 15)) * 0x2c1b3c6du;
    h = (h ^ (h >> 12)) * 0x297a2d39u;
    return h ^ (h >> 15);
}

// Smooth noise from -1 to 1, a cell a unit wide.
float noiseAt(float x, float y, std::uint32_t seed)
{
    auto cellX = std::floor(x);
    auto cellY = std::floor(y);
    auto ease = [](float t) { return t * t * (3.f - 2.f * t); };
    auto u = ease(x - cellX);
    auto v = ease(y - cellY);
    auto corner = [&](int dx, int dy)
    {
        auto hash = hashOf(static_cast<int>(cellX) + dx, static_cast<int>(cellY) + dy, seed);
        return static_cast<float>(hash & 0xffffu) / 32767.5f - 1.f;
    };

    return std::lerp(std::lerp(corner(0, 0), corner(1, 0), u),
                     std::lerp(corner(0, 1), corner(1, 1), u),
                     v);
}
} // namespace

Points smoothCurve(const Points& through, bool closed)
{
    constexpr auto steps = 24;
    auto count = static_cast<int>(through.size());

    if (count < 3)
        return through;

    auto pointAt = [&](int index)
    {
        auto wrapped = closed ? (index + count) % count : std::clamp(index, 0, count - 1);
        return through[static_cast<std::size_t>(wrapped)];
    };

    auto curve = Points {};

    for (int i = 0; i < (closed ? count : count - 1); ++i)
    {
        auto a = pointAt(i - 1);
        auto b = pointAt(i);
        auto c = pointAt(i + 1);
        auto d = pointAt(i + 2);

        for (int step = 0; step < steps; ++step)
        {
            auto t = static_cast<float>(step) / steps;
            auto along = [t](float p0, float p1, float p2, float p3)
            {
                return p1
                       + 0.5f * t
                             * (p2 - p0
                                + t
                                      * (2.f * p0 - 5.f * p1 + 4.f * p2 - p3
                                         + t * (3.f * (p1 - p2) + p3 - p0)));
            };
            curve.push_back({along(a.x, b.x, c.x, d.x), along(a.y, b.y, c.y, d.y)});
        }
    }

    if (!closed)
        curve.push_back(through.back());

    return curve;
}

Canvas::Canvas(int pixelWidthToUse, int pixelHeightToUse, float pixelsPerUnit)
    : pixelWidth(pixelWidthToUse)
    , pixelHeight(pixelHeightToUse)
    , scale(pixelsPerUnit)
{
    if (pixelWidth <= 0 || pixelHeight <= 0 || scale <= 0.f)
        throw std::invalid_argument("a canvas needs a size and a scale above 0");

    pixels.resize(static_cast<std::size_t>(pixelWidth)
                      * static_cast<std::size_t>(pixelHeight),
                  Rgba {0.f, 0.f, 0.f, 0.f});
}

float Canvas::getWidth() const
{
    return static_cast<float>(pixelWidth) / scale;
}

float Canvas::getHeight() const
{
    return static_cast<float>(pixelHeight) / scale;
}

Rgba* Canvas::row(int y)
{
    return pixels.data()
           + static_cast<std::size_t>(y) * static_cast<std::size_t>(pixelWidth);
}

const Rgba* Canvas::row(int y) const
{
    return pixels.data()
           + static_cast<std::size_t>(y) * static_cast<std::size_t>(pixelWidth);
}

Points Canvas::inPixels(const Points& points) const
{
    auto scaled = points;

    for (auto& point: scaled)
        point = {point.x * scale, point.y * scale};

    return scaled;
}

void Canvas::paintThrough(const CoverageMask& mask, const Paint& paint)
{
    auto pixelSize = 1.f / scale;
    auto plain = paint.at({}, pixelSize);

    for (int y = 0; y < mask.height; ++y)
    {
        const auto* cover = mask.row(y);
        auto* target = row(mask.top + y) + mask.left;
        auto unitY = (static_cast<float>(mask.top + y) + 0.5f) * pixelSize;

        for (int x = 0; x < mask.width; ++x)
        {
            if (cover[x] <= 0.f)
                continue;

            if (paint.isPlain())
            {
                blendOver(target[x], plain, cover[x]);
                continue;
            }

            auto unitX = (static_cast<float>(mask.left + x) + 0.5f) * pixelSize;
            blendOver(target[x], paint.at({unitX, unitY}, pixelSize), cover[x]);
        }
    }
}

void Canvas::fill(const Outlines& outlines, const Paint& paint)
{
    auto mask = CoverageMask::around(outlines, 0.f, pixelWidth, pixelHeight);
    mask.addFill(outlines);
    paintThrough(mask, paint);
}

void Canvas::stroke(const Points& points,
                    float lineWidth,
                    const Paint& paint,
                    bool closed)
{
    auto width = lineWidth * scale;
    auto mask = CoverageMask::around({points}, width * 0.5f + 1.f, pixelWidth, pixelHeight);
    mask.addStroke(points, width, closed);
    paintThrough(mask, paint);
}

void Canvas::clear(const Rgba& colour)
{
    std::fill(pixels.begin(), pixels.end(), colour);
}

void Canvas::fillRect(const Box2& box, const Paint& paint)
{
    fill({inPixels(rectangle(box))}, paint);
}

void Canvas::fillRoundedRect(const Box2& box, float radius, const Paint& paint)
{
    auto scaled = Box2 {
        box.x * scale, box.y * scale, box.width * scale, box.height * scale};
    fill({roundedRectangle(scaled, radius * scale)}, paint);
}

void Canvas::fillCircle(Vec2 centre, float radius, const Paint& paint)
{
    fillEllipse({centre.x - radius, centre.y - radius, 2.f * radius, 2.f * radius},
                paint);
}

void Canvas::fillEllipse(const Box2& box, const Paint& paint)
{
    auto centre = box.centre();
    fill({ellipse({centre.x * scale, centre.y * scale},
                  {box.width * 0.5f * scale, box.height * 0.5f * scale})},
         paint);
}

void Canvas::fillPolygon(const Points& points, const Paint& paint)
{
    fill({inPixels(points)}, paint);
}

void Canvas::fillCurve(const Points& through, const Paint& paint)
{
    fillPolygon(smoothCurve(through, true), paint);
}

void Canvas::strokeRect(const Box2& box, float lineWidth, const Paint& paint)
{
    strokeRoundedRect(box, 0.f, lineWidth, paint);
}

void Canvas::strokeRoundedRect(const Box2& box,
                               float radius,
                               float lineWidth,
                               const Paint& paint)
{
    auto half = lineWidth * 0.5f;
    auto edge = [&](float grow)
    {
        auto grown = box.inset(-grow);
        return roundedRectangle({grown.x * scale,
                                 grown.y * scale,
                                 grown.width * scale,
                                 grown.height * scale},
                                radius > 0.f ? (radius + grow) * scale : 0.f);
    };

    auto outlines = Outlines {edge(half)};

    if (box.width > lineWidth && box.height > lineWidth)
        outlines.push_back(reversed(edge(-half)));

    fill(outlines, paint);
}

void Canvas::strokeCircle(Vec2 centre, float radius, float lineWidth, const Paint& paint)
{
    strokeEllipse({centre.x - radius, centre.y - radius, 2.f * radius, 2.f * radius},
                  lineWidth,
                  paint);
}

void Canvas::strokeEllipse(const Box2& box, float lineWidth, const Paint& paint)
{
    auto centre = box.centre();
    auto rim = ellipse({centre.x * scale, centre.y * scale},
                       {box.width * 0.5f * scale, box.height * 0.5f * scale});
    stroke(rim, lineWidth, paint, true);
}

void Canvas::drawLine(Vec2 from, Vec2 to, float lineWidth, const Paint& paint)
{
    drawPolyline({from, to}, lineWidth, paint);
}

void Canvas::drawPolyline(const Points& points,
                          float lineWidth,
                          const Paint& paint,
                          bool closed)
{
    stroke(inPixels(points), lineWidth, paint, closed);
}

void Canvas::drawCurve(const Points& through,
                       float lineWidth,
                       const Paint& paint,
                       bool closed)
{
    drawPolyline(smoothCurve(through, closed), lineWidth, paint, closed);
}

void Canvas::drawText(std::string_view text,
                      Vec2 position,
                      float size,
                      const Paint& paint,
                      const TextOptions& options)
{
    auto outlines = layOutText(text, position, size, options, scale);

    if (options.outline > 0.f)
    {
        auto reach = options.outline * scale;
        auto around =
            CoverageMask::around(outlines, reach + 1.f, pixelWidth, pixelHeight);
        auto letters = around;
        letters.addPieces(outlines);
        around = letters;

        for (const auto& outline: outlines)
            around.addStroke(outline, 2.f * reach, true);

        if (options.hollow)
            around.cutOut(letters);

        paintThrough(around, options.outlineColour);
    }

    if (options.hollow)
        return;

    auto mask = CoverageMask::around(outlines, 0.f, pixelWidth, pixelHeight);
    mask.addPieces(outlines);
    paintThrough(mask, paint);
}

Canvas Canvas::halved() const
{
    auto half = Canvas {std::max(1, (pixelWidth + 1) / 2),
                        std::max(1, (pixelHeight + 1) / 2),
                        scale};

    for (int y = 0; y < half.pixelHeight; ++y)
        for (int x = 0; x < half.pixelWidth; ++x)
        {
            auto sum = Rgba {0.f, 0.f, 0.f, 0.f};
            auto plain = Rgba {0.f, 0.f, 0.f, 0.f};

            for (int i = 0; i < 4; ++i)
            {
                auto pixel = getPixel(std::min(2 * x + i % 2, pixelWidth - 1),
                                      std::min(2 * y + i / 2, pixelHeight - 1));
                sum = {sum.r + pixel.r * pixel.a,
                       sum.g + pixel.g * pixel.a,
                       sum.b + pixel.b * pixel.a,
                       sum.a + pixel.a};
                plain = {plain.r + pixel.r, plain.g + pixel.g, plain.b + pixel.b, 0.f};
            }

            half.row(y)[x] = sum.a > 0.f
                                 ? Rgba {sum.r / sum.a, sum.g / sum.a, sum.b / sum.a, sum.a / 4.f}
                                 : Rgba {plain.r / 4.f, plain.g / 4.f, plain.b / 4.f, 0.f};
        }

    return half;
}

void Canvas::drawCanvas(const Canvas& picture,
                        const Box2& box,
                        const PlaceOptions& options)
{
    if (box.width <= 0.f || box.height <= 0.f)
        return;

    // Shrinking by more than half would skip pixels: go through halves.
    if ((box.width * scale < 0.5f * static_cast<float>(picture.pixelWidth)
         && picture.pixelWidth > 1)
        || (box.height * scale < 0.5f * static_cast<float>(picture.pixelHeight)
            && picture.pixelHeight > 1))
    {
        drawCanvas(picture.halved(), box, options);
        return;
    }

    auto angle = options.rotation * pi / 180.f;
    auto cosine = options.rotation == 0.f ? 1.f : std::cos(angle);
    auto sine = options.rotation == 0.f ? 0.f : std::sin(angle);
    auto centre = box.centre();
    auto corners = rectangle(box);

    for (auto& corner: corners)
    {
        auto offset = corner - centre;
        corner = {(centre.x + offset.x * cosine - offset.y * sine) * scale,
                  (centre.y + offset.x * sine + offset.y * cosine) * scale};
    }

    auto mask = CoverageMask::around({corners}, 0.f, pixelWidth, pixelHeight);
    mask.addFill({corners});

    auto sample = [&](float px, float py)
    {
        auto x0 = static_cast<int>(std::floor(px));
        auto y0 = static_cast<int>(std::floor(py));
        auto u = px - static_cast<float>(x0);
        auto v = py - static_cast<float>(y0);
        auto sum = Rgba {0.f, 0.f, 0.f, 0.f};

        for (int i = 0; i < 4; ++i)
        {
            auto weight = (i % 2 == 0 ? 1.f - u : u) * (i / 2 == 0 ? 1.f - v : v);
            auto pixel = picture.getPixel(std::clamp(x0 + i % 2, 0, picture.pixelWidth - 1),
                                          std::clamp(y0 + i / 2, 0, picture.pixelHeight - 1));
            auto alpha = pixel.a * weight;
            sum = {sum.r + pixel.r * alpha,
                   sum.g + pixel.g * alpha,
                   sum.b + pixel.b * alpha,
                   sum.a + alpha};
        }

        if (sum.a > 0.f)
            sum = {sum.r / sum.a, sum.g / sum.a, sum.b / sum.a, sum.a};

        return sum;
    };

    for (int y = 0; y < mask.height; ++y)
        for (int x = 0; x < mask.width; ++x)
        {
            auto cover = mask.row(y)[x];

            if (cover <= 0.f)
                continue;

            auto dx = (static_cast<float>(mask.left + x) + 0.5f) / scale - centre.x;
            auto dy = (static_cast<float>(mask.top + y) + 0.5f) / scale - centre.y;
            auto u = (dx * cosine + dy * sine) / box.width + 0.5f;
            auto v = (dy * cosine - dx * sine) / box.height + 0.5f;
            auto colour = sample(u * static_cast<float>(picture.pixelWidth) - 0.5f,
                                 v * static_cast<float>(picture.pixelHeight) - 0.5f);
            colour = {colour.r * options.tint.r,
                      colour.g * options.tint.g,
                      colour.b * options.tint.b,
                      colour.a * options.tint.a};
            blendOver(row(mask.top + y)[mask.left + x], colour, cover);
        }
}

void Canvas::drawShadow(const Canvas& layer,
                        const Rgba& colour,
                        float blurRadius,
                        Vec2 offset)
{
    if (layer.pixelWidth != pixelWidth || layer.pixelHeight != pixelHeight)
        throw std::invalid_argument("a shadow's layer has to be the canvas's size");

    auto low = std::pair {pixelWidth, pixelHeight};
    auto high = std::pair {-1, -1};

    for (int y = 0; y < pixelHeight; ++y)
        for (int x = 0; x < pixelWidth; ++x)
            if (layer.row(y)[x].a > 0.f)
            {
                low = {std::min(low.first, x), std::min(low.second, y)};
                high = {std::max(high.first, x), std::max(high.second, y)};
            }

    if (high.first < 0)
        return;

    // Room for the blur, which may reach beyond the canvas and back.
    auto sigma = blurRadius * scale * blurToSigma;
    auto margin = static_cast<int>(std::ceil(sigma * 3.f)) + 1;
    auto shiftX = static_cast<int>(std::lround(offset.x * scale));
    auto shiftY = static_cast<int>(std::lround(offset.y * scale));
    auto mask = CoverageMask {low.first - margin,
                              low.second - margin,
                              high.first - low.first + 1 + 2 * margin,
                              high.second - low.second + 1 + 2 * margin};

    for (int y = low.second; y <= high.second; ++y)
        for (int x = low.first; x <= high.first; ++x)
            mask.row(y - mask.top)[x - mask.left] = layer.row(y)[x].a;

    mask.blur(sigma);

    for (int y = 0; y < mask.height; ++y)
        for (int x = 0; x < mask.width; ++x)
        {
            auto targetX = mask.left + x + shiftX;
            auto targetY = mask.top + y + shiftY;

            if (targetX >= 0 && targetX < pixelWidth && targetY >= 0
                && targetY < pixelHeight)
                blendOver(row(targetY)[targetX], colour, mask.row(y)[x]);
        }
}

void Canvas::drawBoxShadow(const Box2& box,
                           float radius,
                           const Rgba& colour,
                           float blurRadius,
                           Vec2 offset)
{
    auto sigma = blurRadius * scale * blurToSigma;
    auto margin = static_cast<int>(std::ceil(sigma * 3.f)) + 1;
    auto shape = roundedRectangle({(box.x + offset.x) * scale + static_cast<float>(margin),
                                   (box.y + offset.y) * scale + static_cast<float>(margin),
                                   box.width * scale,
                                   box.height * scale},
                                  radius * scale);

    // On a larger canvas, so that what is off this one still casts its shadow.
    auto mask = CoverageMask::around({shape},
                                     static_cast<float>(margin),
                                     pixelWidth + 2 * margin,
                                     pixelHeight + 2 * margin);
    mask.addFill({shape});
    mask.blur(sigma);

    for (int y = 0; y < mask.height; ++y)
        for (int x = 0; x < mask.width; ++x)
        {
            auto targetX = mask.left + x - margin;
            auto targetY = mask.top + y - margin;

            if (targetX >= 0 && targetX < pixelWidth && targetY >= 0
                && targetY < pixelHeight)
                blendOver(row(targetY)[targetX], colour, mask.row(y)[x]);
        }
}

void Canvas::blur(float radius)
{
    auto sigma = radius * scale * blurToSigma;

    if (sigma < 0.05f)
        return;

    auto blurred = [&](auto&& valueOf)
    {
        auto plane = std::vector<float>(pixels.size());

        for (auto i = std::size_t {0}; i < pixels.size(); ++i)
            plane[i] = valueOf(pixels[i]);

        gaussianBlur(plane, pixelWidth, pixelHeight, sigma, BlurEdges::Stretched);
        return plane;
    };

    auto r = blurred([](const Rgba& p) { return p.r * p.a; });
    auto g = blurred([](const Rgba& p) { return p.g * p.a; });
    auto b = blurred([](const Rgba& p) { return p.b * p.a; });
    auto a = blurred([](const Rgba& p) { return p.a; });

    for (auto i = std::size_t {0}; i < pixels.size(); ++i)
        if (a[i] > 1e-5f)
            pixels[i] = {r[i] / a[i], g[i] / a[i], b[i] / a[i], std::min(a[i], 1.f)};
        else
            pixels[i].a = 0.f;
}

void Canvas::addGrain(const GrainOptions& options)
{
    auto cell = std::max(options.size * scale, 1.f);

    for (int y = 0; y < pixelHeight; ++y)
    {
        auto* line = row(y);

        for (int x = 0; x < pixelWidth; ++x)
        {
            auto u = (static_cast<float>(x) + 0.5f) / cell;
            auto v = (static_cast<float>(y) + 0.5f) / cell;
            auto fine = noiseAt(u, v, options.seed);
            auto coarse = noiseAt(u / 24.f, v / 24.f, options.seed + 1u) * 0.65f
                          + noiseAt(u / 9.f, v / 9.f, options.seed + 2u) * 0.35f;
            auto factor =
                1.f + options.speckle * fine + options.blotches * coarse;
            auto& pixel = line[x];
            pixel = {pixel.r * factor, pixel.g * factor, pixel.b * factor, pixel.a};
        }
    }
}

Rgba Canvas::getPixel(int x, int y) const
{
    if (x < 0 || y < 0 || x >= pixelWidth || y >= pixelHeight)
        return {0.f, 0.f, 0.f, 0.f};

    return row(y)[x];
}

std::vector<std::uint8_t> Canvas::toBytes() const
{
    auto bytes = std::vector<std::uint8_t>(pixels.size() * 4);
    auto toByte = [](float value)
    { return static_cast<std::uint8_t>(std::clamp(value, 0.f, 1.f) * 255.f + 0.5f); };

    for (auto i = std::size_t {0}; i < pixels.size(); ++i)
    {
        bytes[4 * i] = toByte(pixels[i].r);
        bytes[4 * i + 1] = toByte(pixels[i].g);
        bytes[4 * i + 2] = toByte(pixels[i].b);
        bytes[4 * i + 3] = toByte(pixels[i].a);
    }

    return bytes;
}
} // namespace Avenger
