#include "Film/Timeline/CropWindow.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Avenger
{
namespace
{
// Forgives pans that were rounded when written down by hand.
constexpr auto edgeTolerance = 1e-3f;

bool spanFits(float centre, float size)
{
    return std::abs(centre - 0.5f) + size * 0.5f <= 0.5f + edgeTolerance;
}
} // namespace

bool CropWindow::isInsideFrame() const
{
    return spanFits(centreX, width) && spanFits(centreY, height);
}

CropWindow cropWindow(const Panel& panel)
{
    auto w = panel.rect.w;
    auto h = panel.rect.h;

    if (panel.quarterTurns % 2 != 0)
        std::swap(w, h);

    // Above 1 the window is wider than the native frame, so its width limits it.
    auto relativeAspect = w / h / nativeAspect;

    return {.centreX = 0.5f + panel.panX,
            .centreY = 0.5f + panel.panY,
            .width = std::min(1.f, relativeAspect) / panel.zoom,
            .height = std::min(1.f, 1.f / relativeAspect) / panel.zoom};
}
} // namespace Avenger
