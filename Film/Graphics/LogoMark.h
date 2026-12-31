#pragma once

#include "Film/Kit/Canvas/Canvas.h"

#include <vector>

namespace Avenger
{
// Where the band's logo is. As it is here it fills the canvas the way it does
// when the film holds it still: 813 by 377 units.
struct LogoPlacement
{
    Vec2 centre {660.5f, 341.5f};
    float scale = 1.f;

    // Clockwise, in degrees.
    float rotation = 0.f;
    float opacity = 1.f;
};

struct LogoGlow
{
    // How far it reaches, in the canvas's units, and how strong it is.
    float radius = 0.f;
    float opacity = 0.f;
};

// The band's logo in white: "project", a microphone, "RnL" and the cable.
void drawLogoMark(Canvas& canvas,
                  const LogoPlacement& placement,
                  const LogoGlow& glow = {});

// The same moving through these places while the shutter is open: the average
// of a picture of each.
void drawLogoMark(Canvas& canvas, const std::vector<LogoPlacement>& exposures);
} // namespace Avenger
