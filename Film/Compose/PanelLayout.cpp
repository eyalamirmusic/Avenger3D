#include "Film/Compose/PanelLayout.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger
{
using EACPModels::Vec2;

namespace
{
int rounded(float value)
{
    return static_cast<int>(std::lround(value));
}

int sideLength(float pixels)
{
    return std::clamp(rounded(pixels), 1, longestTargetSide);
}

// The nearest place for a span of `pixels` that starts on one of `total` pixels.
float snappedCentre(float centre, int pixels, int total)
{
    auto start = std::lround(centre * static_cast<float>(total)
                             - static_cast<float>(pixels) * 0.5f);
    auto last = static_cast<long>(std::max(0, total - pixels));
    auto middle = static_cast<float>(std::clamp(start, 0L, last))
                  + static_cast<float>(pixels) * 0.5f;
    return middle / static_cast<float>(total);
}
} // namespace

PixelRect canvasIn(const PixelSize& picture)
{
    auto width = static_cast<float>(picture.width);
    auto height = static_cast<float>(picture.height);

    auto canvas = PixelRect {};
    canvas.width = std::min(picture.width, rounded(height * nativeAspect));
    canvas.height = std::min(picture.height, rounded(width / nativeAspect));
    canvas.x = (picture.width - canvas.width) / 2;
    canvas.y = (picture.height - canvas.height) / 2;
    return canvas;
}

PixelRect panelRect(const ActivePanel& panel, const PixelRect& canvas)
{
    auto width = static_cast<float>(canvas.width);
    auto height = static_cast<float>(canvas.height);
    auto left = rounded(panel.rect.x * width);
    auto top = rounded(panel.rect.y * height);
    auto right = rounded((panel.rect.x + panel.rect.w) * width);
    auto bottom = rounded((panel.rect.y + panel.rect.h) * height);

    return {.x = canvas.x + left,
            .y = canvas.y + top,
            .width = std::max(1, right - left),
            .height = std::max(1, bottom - top)};
}

PanelTarget panelTarget(const ActivePanel& panel, const PixelRect& rect)
{
    auto shown = PixelSize {rect.width, rect.height};

    if (panel.quarterTurns % 2 != 0)
        std::swap(shown.width, shown.height);

    auto drawn = cropTargetFor(panel.crop);
    auto width = static_cast<float>(shown.width) * drawn.scale.x;
    auto height = static_cast<float>(shown.height) * drawn.scale.y;
    auto reduction =
        std::min(1.f, static_cast<float>(longestTargetSide) / std::max(width, height));

    auto target = PanelTarget {};
    target.size = {sideLength(width * reduction), sideLength(height * reduction)};
    target.window = drawn.window;

    if (reduction < 1.f)
        return target;

    auto& window = target.window;
    window.centreX = snappedCentre(window.centreX, shown.width, target.size.width);
    window.centreY = snappedCentre(window.centreY, shown.height, target.size.height);
    window.width =
        static_cast<float>(shown.width) / static_cast<float>(target.size.width);
    window.height =
        static_cast<float>(shown.height) / static_cast<float>(target.size.height);
    return target;
}

PanelTarget graphicTarget(const ActivePanel& panel, const PixelRect& rect)
{
    auto shownWidth = panel.quarterTurns % 2 != 0 ? rect.height : rect.width;
    auto width = std::min(static_cast<float>(shownWidth) / panel.crop.width,
                          static_cast<float>(longestTargetSide));

    return {.size = {sideLength(width), sideLength(width / nativeAspect)},
            .window = panel.crop};
}

PanelQuad panelQuad(const PixelRect& rect, int quarterTurns, bool mirror)
{
    auto left = static_cast<float>(rect.x);
    auto top = static_cast<float>(rect.y);
    auto width = static_cast<float>(rect.width);
    auto height = static_cast<float>(rect.height);
    auto turns = ((quarterTurns % 4) + 4) % 4;

    auto quad = PanelQuad {{left, top}, {width, 0.f}, {0.f, height}};

    if (turns == 1)
        quad = {{left + width, top}, {0.f, height}, {-width, 0.f}};
    else if (turns == 2)
        quad = {{left + width, top + height}, {-width, 0.f}, {0.f, -height}};
    else if (turns == 3)
        quad = {{left, top + height}, {0.f, -height}, {width, 0.f}};

    if (mirror)
    {
        quad.origin = quad.origin + quad.edgeX;
        quad.edgeX = quad.edgeX * -1.f;
    }

    return quad;
}
} // namespace Avenger
