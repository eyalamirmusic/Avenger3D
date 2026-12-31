#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

// Furniture, cases, keys and frames. All are centred on the origin; sizes are
// outer ones, the edges included.
namespace Avenger::Shapes
{
// `edge` is the radius of every edge and corner, `segments` its steps.
Primitive roundedBox(const Vec3& size, float edge = 0.005f, int segments = 3);

// Flat 45 degree edges, the cheapest box that catches highlights: 44 triangles.
Primitive chamferedBox(const Vec3& size, float edge = 0.003f);

// As high as `size.y` at the back, down to nothing at the front.
Primitive wedge(const Vec3& size, float edge = 0.f);

// A window frame, picture frame or bezel in the XY plane facing +Z: `outer` is
// its width and height, `border` the width of its four mitred sides.
Primitive
    frame(const Vec2& outer, float border, float depth, float edge = 0.003f);

struct CushionSettings
{
    // Radius of the seams' edges, and how far top and bottom swell beyond the
    // size at their middle.
    float edge = 0.05f;
    float puff = 0.03f;
    int detail = 16;
};

// A stuffed box: seats, pillows, amp handles. Swells along Y.
Primitive cushion(const Vec3& size, const CushionSettings& settings = {});
} // namespace Avenger::Shapes
