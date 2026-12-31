#pragma once

#include <EACPModels/Model/Mesh.h>

// The plainest solids, in metres. EACPModels has more to build from:
// Procedural/Quads.h (appendQuad, appendParallelogram) and Procedural/Sphere.h.
namespace Avenger
{
// Centred on the origin.
EACPModels::Primitive makeBox(const EACPModels::Vec3& size);
EACPModels::Primitive makeSphere(float radius, int segments = 64);

// Lies on the ground around the origin, facing up: x by z.
EACPModels::Primitive makeFloor(float width, float depth);

// Stands on the origin along +Y, closed at both ends. A topRadius below 0 is
// the same as the radius at the foot.
EACPModels::Primitive makeCylinder(float radius,
                                   float height,
                                   int segments = 48,
                                   float topRadius = -1.f);
} // namespace Avenger
