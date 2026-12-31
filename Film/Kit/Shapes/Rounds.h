#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

// Round solids about +Y. `segments` is a full turn's.
namespace Avenger::Shapes
{
// A limb: one end's centre at the origin, the other's `length` above it, so
// both are joints. topRadius below 0 is the same as radius.
Primitive capsule(float radius,
                  float length,
                  float topRadius = -1.f,
                  int segments = 32);

struct RoundSettings
{
    // The rims' rounding, in metres.
    float edge = 0.f;

    // Without its two flat ends, and one-sided.
    bool open = false;
    int segments = 48;
};

// These stand on the origin.
Primitive cone(float radius, float height, const RoundSettings& settings = {});
Primitive frustum(float radius,
                  float topRadius,
                  float height,
                  const RoundSettings& settings = {});

// A pipe or drum shell with a wall inwards of `radius`.
Primitive tube(float radius,
               float wall,
               float height,
               const RoundSettings& settings = {});

// Flat, one-sided and facing up, with planar texture coordinates.
Primitive disc(float radius, int segments = 48);
Primitive ring(float radius, float innerRadius, int segments = 48);

struct TorusSettings
{
    // Less than 360 is a bend, with flat ends, from startDegrees (0 is the
    // front) towards +X.
    float sweepDegrees = 360.f;
    float startDegrees = 180.f;
    int segments = 64;
    int around = 20;
};

// Lies flat around the origin; `radius` is to the middle of the tube.
Primitive torus(float radius, float tubeRadius, const TorusSettings& settings = {});
} // namespace Avenger::Shapes
