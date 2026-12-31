#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

// Acoustic foam. A panel is centred in the XY plane, its back at z = 0 and its
// points towards +Z; the cells are stretched a little to fit a whole number.
// Lay a wall from tiles of one mesh() with a small gap and a quarter turn here
// and there, or cover it with a single panel.
namespace Avenger::Shapes
{
struct FoamSettings
{
    float cell = 0.05f;

    // The points' height above the solid part, and that part's thickness.
    float depth = 0.04f;
    float base = 0.015f;

    // Width of the flat top as a share of the cell. 0 is a true point, at 4
    // triangles a pyramid instead of 10.
    float tip = 0.f;

    // Off leaves out the sides and the back, for a panel that fills a wall.
    bool closed = true;
};

Primitive pyramidFoam(const Vec2& size, const FoamSettings& settings = {});

// Ridges that run up and down: a tenth of the triangles.
Primitive wedgeFoam(const Vec2& size, const FoamSettings& settings = {});
} // namespace Avenger::Shapes
