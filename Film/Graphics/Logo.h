#pragma once

#include "Film/Graphics/LogoMark.h"

namespace Avenger
{
// Where the logo is at a film time: it grows on black, rests, flies off to the
// upper left and stays there on the end card. Its size is 0 before it comes.
LogoPlacement logoPlacementAt(double filmTime);

// The logo there, blurred along its way while it is fast.
void drawMovingLogo(double filmTime, Canvas& canvas);

// When it stands still for good.
inline constexpr auto logoLandsAt = 172.72;
} // namespace Avenger
