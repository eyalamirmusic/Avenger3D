#pragma once

#include "Film/Kit/Canvas/Canvas.h"

namespace Avenger
{
// The end card's background: rows of dark blue-grey acoustic foam, lit in the
// middle and black towards the left, the bottom and the corners. Painted once
// for every canvas size in turn, then copied.
void drawFoam(Canvas& canvas, float opacity);
} // namespace Avenger
