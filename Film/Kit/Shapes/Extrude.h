#pragma once

#include "Film/Kit/Shapes/Curves.h"

namespace Avenger::Shapes
{
struct ExtrudeSettings
{
    // How far the front and back edges are rounded off (edgeSegments 1: cut at
    // 45 degrees). Narrows by itself around curves tighter than this.
    float edge = 0.f;
    int edgeSegments = 3;

    // Off leaves the back's edge square, for what lies against something.
    bool backEdge = true;

    // Corners of the outline that turn by more are sharp.
    float creaseDegrees = 30.f;
};

// A flat shape cut from a board: guitar bodies, headstocks, pickguards, piano
// cheeks. The outline lies in the XY plane, in either direction, and may be
// concave but not cross itself; the thickness is centred on z = 0, the front
// facing +Z. No holes: lay a dark disc or an inlay on top, or use frame().
// smoothOutline() makes an outline from a few points, roundedOutline() rounds
// one's corners.
Primitive extrude(const Vector<Vec2>& outline,
                  float thickness,
                  const ExtrudeSettings& settings = {});

// Only the front, at z = 0 and one-sided: decals, inlays, soles.
Primitive flatShape(const Vector<Vec2>& outline);
} // namespace Avenger::Shapes
