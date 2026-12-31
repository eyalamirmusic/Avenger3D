#include "Film/Graphics/LogoMark.h"

#include "Film/Graphics/LogoArtwork.h"
#include "Film/Graphics/Outline.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
namespace
{
constexpr auto white = Rgba {1.f, 1.f, 1.f, 1.f};

// The microphone's and the letters' outer loops run this way round, and so
// must whatever is added to them.
Points turnedLike(Points loop, float direction)
{
    if (signedArea(loop) * direction < 0.f)
        std::reverse(loop.begin(), loop.end());

    return loop;
}

Points cableOutline()
{
    constexpr auto count = std::size(LogoArtwork::cable);
    auto left = Points {};
    auto right = Points {};

    for (auto i = std::size_t {0}; i < count; ++i)
    {
        const auto& knot = LogoArtwork::cable[i];
        const auto& before = LogoArtwork::cable[i == 0 ? 0 : i - 1];
        const auto& after = LogoArtwork::cable[std::min(i + 1, count - 1)];
        auto along = Vec2 {after.x - before.x, after.y - before.y};
        auto half = knot.width * 0.5f / std::hypot(along.x, along.y);
        auto across = Vec2 {-along.y * half, along.x * half};
        left.push_back(Vec2 {knot.x, knot.y} + across);
        right.push_back(Vec2 {knot.x, knot.y} - across);
    }

    std::reverse(right.begin(), right.end());
    auto outline = smoothCurve(left, false);
    auto back = smoothCurve(right, false);
    outline.insert(outline.end(), back.begin(), back.end());
    return outline;
}

void addMesh(Outlines& loops, float direction)
{
    using namespace LogoArtwork;
    auto y = meshTop;

    for (auto row: mesh)
    {
        auto x = meshLeft;

        for (auto knot: row)
        {
            if (knot != '.' && x < meshRight)
            {
                // The wires bend with the cap above, and less further down.
                auto side = (x - 616.f) / 38.f;
                auto sag = 7.f * side * side * (1.f - (y - meshTop) / 76.f);
                auto random = std::sin(x * 12.9898f + y * 78.233f) * 43758.55f;
                auto uneven = 0.2f * (random - std::floor(random)) - 0.12f;
                auto half = (knot == '#' ? 0.8f : 0.6f) + uneven;
                auto middle = Vec2 {x + meshPitch * 0.5f, y + meshPitch * 0.5f + sag};
                loops.push_back(turnedLike({{middle.x - half, middle.y - half},
                                            {middle.x + half, middle.y - half},
                                            {middle.x + half, middle.y + half},
                                            {middle.x - half, middle.y + half}},
                                           direction));
            }

            x += meshPitch;
        }

        y += meshPitch;
    }
}

void addLine(Outlines& loops, Vec2 from, Vec2 to, float width, float direction)
{
    auto along = to - from;
    auto half = width * 0.5f / std::hypot(along.x, along.y);
    auto across = Vec2 {-along.y * half, along.x * half};
    loops.push_back(turnedLike(
        {from + across, to + across, to - across, from - across}, direction));
}

void addWires(Outlines& loops, float direction)
{
    using namespace LogoArtwork;

    for (const auto& line: hairlines)
        addLine(loops, {line.x0, line.y0}, {line.x1, line.y1}, line.width, direction);

    for (auto centre: rings)
        for (int step = 0; step < 8; ++step)
        {
            auto at = [&](int index)
            {
                auto angle = static_cast<float>(index) * 0.55f - 2.6f;
                return centre
                       + Vec2 {std::cos(angle), std::sin(angle)} * ringRadius;
            };

            // Open at the lower right.
            if (step != 5)
                addLine(loops, at(step), at(step + 1), 1.f, direction);
        }
}

Points buildArtwork()
{
    auto loops = parseOutlines(LogoArtwork::lettering, LogoArtwork::unit);
    auto direction = signedArea(loops.front());

    for (auto& loop: parseOutlines(LogoArtwork::microphone, LogoArtwork::unit))
        loops.push_back(std::move(loop));

    loops.push_back(
        turnedLike(parseOutlines(LogoArtwork::lip, LogoArtwork::unit)[0], direction));
    addWires(loops, direction);
    addMesh(loops, direction);
    loops.push_back(turnedLike(cableOutline(), direction));

    auto artwork = joinedLoops(loops);

    for (auto& point: artwork)
        point = point - LogoPlacement {}.centre;

    return artwork;
}

// The logo around the origin.
const Points& artwork()
{
    static const auto points = buildArtwork();
    return points;
}

Points placed(const LogoPlacement& placement)
{
    auto angle = placement.rotation * 3.14159265f / 180.f;
    auto cosine = std::cos(angle) * placement.scale;
    auto sine = std::sin(angle) * placement.scale;
    auto points = artwork();

    for (auto& point: points)
        point = {placement.centre.x + point.x * cosine - point.y * sine,
                 placement.centre.y + point.x * sine + point.y * cosine};

    return points;
}

// Whole pixels of the canvas that hold every one of the places.
Box2 surroundings(const Canvas& canvas, const std::vector<LogoPlacement>& places)
{
    auto low = Vec2 {canvas.getWidth(), canvas.getHeight()};
    auto high = Vec2 {};

    for (const auto& place: places)
    {
        auto reach = Vec2 {425.f, 270.f} * place.scale;
        low = {std::min(low.x, place.centre.x - reach.x),
               std::min(low.y, place.centre.y - reach.y)};
        high = {std::max(high.x, place.centre.x + reach.x),
                std::max(high.y, place.centre.y + reach.y)};
    }

    auto pixels = canvas.getPixelsPerUnit();
    auto snapped = [pixels](float value, float limit)
    { return std::clamp(std::round(value * pixels), 0.f, limit) / pixels; };
    auto width = static_cast<float>(canvas.getPixelWidth());
    auto height = static_cast<float>(canvas.getPixelHeight());
    auto left = snapped(low.x, width);
    auto top = snapped(low.y, height);

    return {left,
            top,
            snapped(high.x, width) - left,
            snapped(high.y, height) - top};
}
} // namespace

void drawLogoMark(Canvas& canvas,
                  const LogoPlacement& placement,
                  const LogoGlow& glow)
{
    if (placement.opacity <= 0.f || placement.scale <= 0.f)
        return;

    auto outline = placed(placement);

    if (glow.radius > 0.f && glow.opacity > 0.f)
    {
        auto layer = canvas.makeLayer();
        layer.fillPolygon(outline, white);
        canvas.drawShadow(
            layer, white.withAlpha(glow.opacity * placement.opacity), glow.radius);
    }

    canvas.fillPolygon(outline, white.withAlpha(placement.opacity));
}

void drawLogoMark(Canvas& canvas, const std::vector<LogoPlacement>& exposures)
{
    if (exposures.empty())
        return;

    if (exposures.size() == 1)
    {
        drawLogoMark(canvas, exposures.front());
        return;
    }

    auto box = surroundings(canvas, exposures);
    auto pixels = canvas.getPixelsPerUnit();
    auto pixelWidth = static_cast<int>(std::lround(box.width * pixels));
    auto pixelHeight = static_cast<int>(std::lround(box.height * pixels));

    if (pixelWidth <= 0 || pixelHeight <= 0)
        return;

    auto behind = Canvas {pixelWidth, pixelHeight, pixels};
    behind.drawCanvas(canvas, {-box.x, -box.y, canvas.getWidth(), canvas.getHeight()});
    auto average = behind;
    auto count = 0;

    for (auto exposure: exposures)
    {
        exposure.centre = exposure.centre - Vec2 {box.x, box.y};
        auto picture = behind;
        drawLogoMark(picture, exposure);
        ++count;
        average.drawCanvas(picture,
                           picture.getBounds(),
                           {.tint = white.withAlpha(1.f / static_cast<float>(count))});
    }

    canvas.drawCanvas(average, box);
}
} // namespace Avenger
