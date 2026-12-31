#include "Film/Compose/MaskRows.h"

#include <cmath>
#include <numbers>

namespace Avenger
{
namespace
{
MaskRows ellipseRows(const Mask& mask)
{
    auto angle = mask.degrees * std::numbers::pi_v<float> / 180.f;
    auto cosine = std::cos(angle);
    auto sine = std::sin(angle);

    auto along = [&](float x, float y, float radius)
    {
        return std::array {x / radius,
                           y / radius,
                           -(x * mask.centreX + y * mask.centreY) / radius};
    };

    return {.x = along(cosine, sine, mask.radiusX),
            .y = along(-sine, cosine, mask.radiusY)};
}

MaskRows capRows(const Mask& mask, const PanelRect& panel)
{
    auto scale = 1.f / mask.depth;

    switch (mask.edge)
    {
        case PanelEdge::Bottom:
            return {.x = {0.f, -scale, panel.h * scale}};
        case PanelEdge::Left:
            return {.x = {scale, 0.f, 0.f}};
        case PanelEdge::Right:
            return {.x = {-scale, 0.f, panel.w * scale}};
        case PanelEdge::Top:
            break;
    }

    return {.x = {0.f, scale, 0.f}};
}
} // namespace

MaskRows maskRows(const Mask& mask, const PanelRect& panel)
{
    return mask.shape == MaskShape::Ellipse ? ellipseRows(mask)
                                            : capRows(mask, panel);
}
} // namespace Avenger
