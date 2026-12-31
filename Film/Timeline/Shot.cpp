#include "Film/Timeline/Shot.h"

#include <algorithm>
#include <cmath>

namespace Avenger
{
NormalisedRect PanelRect::normalised() const
{
    return {
        x / canvasWidth, y / canvasHeight, w / canvasWidth, h / canvasHeight};
}

bool PanelRect::isInsideCanvas() const
{
    return x >= 0.f && y >= 0.f && x + w <= canvasWidth && y + h <= canvasHeight;
}

bool PanelRect::isCloseTo(const PanelRect& other, float pixels) const
{
    auto close = [pixels](float a, float b) { return std::abs(a - b) <= pixels; };

    return close(x, other.x) && close(y, other.y) && close(w, other.w)
           && close(h, other.h);
}

float Shot::fadeAt(double time) const
{
    auto level = 1.0;

    if (fadeIn > 0.0)
        level = std::min(level, (time - start - fadeInDelay) / fadeIn);

    if (fadeOut > 0.0)
        level = std::min(level, (end + fadeOutOverrun - time) / fadeOut);

    return static_cast<float>(std::max(level, 0.0));
}
} // namespace Avenger
