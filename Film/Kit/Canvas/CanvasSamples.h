#pragma once

#include "Film/Kit/Canvas/Canvas.h"

// Pictures to judge the canvas by, and to copy from.
namespace Avenger
{
// Every shape, fill and effect, 1024x1024.
Canvas drawTestCard();

// The typeface in its weights at five sizes, 2048x2048.
Canvas drawTypeSpecimen();

// A music app with a touch keyboard, designed at 1280x720.
Canvas drawMockApp(float pixelsPerUnit = 1.2f);
} // namespace Avenger
