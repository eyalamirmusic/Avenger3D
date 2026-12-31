#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

#include <functional>

namespace Avenger::Shapes
{
struct SheetSettings
{
    int columns = 32;
    int rows = 32;

    // 0 is one-sided, facing up. Otherwise closed, this much below the top;
    // flatBack makes the underside level at y = -thickness instead.
    float thickness = 0.f;
    bool flatBack = false;
};

// Height in metres at x and z, both from the middle.
using HeightFunction = std::function<float(float, float)>;

// Lies on the ground around the origin, facing up: `width` along x, `depth`
// along z. Cloth, rugs, dished or crumpled surfaces.
Primitive sheet(float width,
                float depth,
                const HeightFunction& height,
                const SheetSettings& settings = {});

struct TuftSettings
{
    // Between buttons along x and z.
    Vec2 spacing {0.16f, 0.14f};

    // How far the buttons are pulled in, and the padding left below them.
    float depth = 0.035f;
    float base = 0.02f;

    // Buttons in staggered rows with diamond folds; off is a square grid.
    bool diamonds = true;

    // Over which the padding rounds down at the borders.
    float edgeRoll = 0.04f;

    // 0 has none.
    float buttonRadius = 0.011f;
    int cellsPerTuft = 14;
};

// Chesterfield padding, lying down with its flat back at y = 0: turnX(90)
// stands it up facing +Z.
Primitive tuftedPanel(float width, float depth, const TuftSettings& settings = {});
} // namespace Avenger::Shapes
