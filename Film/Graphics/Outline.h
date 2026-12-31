#pragma once

#include "Film/Kit/Canvas/Canvas.h"

#include <string_view>
#include <vector>

namespace Avenger
{
// Loops from a small part of the SVG path language, in whole numbers of `unit`:
// "Mx y" starts a loop, "l" draws a line and "c" a cubic curve, both relative
// to where they start.
Outlines parseOutlines(std::string_view path, float unit);

// One loop that covers what these cover together, holes included: they hang
// together by lines there and back, which cover nothing. It is filled in one
// go, so that a see-through paint has no seams.
Points joinedLoops(const Outlines& loops);

// Above 0 when the loop runs clockwise on the screen.
float signedArea(const Points& loop);

struct Key
{
    double time = 0.0;
    float value = 0.f;
};

using Keys = std::vector<Key>;

// The value at a time, in straight lines from key to key.
float linearAt(const Keys& keys, double time);

// The same in a smooth curve that never overshoots a key.
float smoothAt(const Keys& keys, double time);
} // namespace Avenger
