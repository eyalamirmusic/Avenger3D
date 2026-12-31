#pragma once

#include "Film/Timeline/Shot.h"

#include <array>

namespace Avenger
{
// Takes a point p of a panel, in canvas pixels from its top left corner, to the
// mask's own space: x[0] * p.x + x[1] * p.y + x[2], and the same for y. The
// mask's outline is at length 1 there. An ellipse becomes the unit circle; a
// cap has 0 at its edge of the panel, and y is 0 everywhere.
struct MaskRows
{
    std::array<float, 3> x {};
    std::array<float, 3> y {};
};

MaskRows maskRows(const Mask& mask, const PanelRect& panel);
} // namespace Avenger
