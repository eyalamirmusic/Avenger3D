#pragma once

#include "Film/Kit/Canvas/Canvas.h"

namespace Avenger
{
// What moves on across the cut from the logo to the end card, and is therefore
// in both graphics: the background and the logo's glow fading in, the logo, the
// divider and the web address.
void paintCardOpening(double filmTime, Canvas& canvas);

// How far right the divider has been drawn, in the canvas's units.
float dividerEndAt(double filmTime);

// Nothing on the end card moves any more from here on.
inline constexpr auto endCardRestsAt = 175.2;
} // namespace Avenger
