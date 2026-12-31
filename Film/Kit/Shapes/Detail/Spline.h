#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

namespace Avenger::Shapes::Detail
{
// Through the points' xyz, carrying w along smoothly.
Vector<Vec4> spline(const Vector<Vec4>& points, int samples, bool closed);
} // namespace Avenger::Shapes::Detail
