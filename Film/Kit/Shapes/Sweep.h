#pragma once

#include "Film/Kit/Shapes/Curves.h"

namespace Avenger::Shapes
{
enum class Cap
{
    // Bulges past the path's end by the section's own half thickness.
    Round,

    // Ends where the path ends.
    Flat,

    // A hole: only where it is hidden inside something.
    Open
};

struct SweepSettings
{
    // The thickness at each path point, as a factor. Any other number of
    // values is spread evenly along the points.
    Vector<float> scales {};

    // Curves through the path points; off, runs straight between them (for
    // points that are already a curve, as from bezier or roundedPath).
    bool smooth = true;
    int samplesPerSpan = 12;

    // Joins the end to the start: straps, rings.
    bool closed = false;

    Cap startCap = Cap::Round;
    Cap endCap = Cap::Round;

    // Rounds off the rims of flat ends.
    float capEdge = 0.f;
    int capSegments = 6;

    // Sides of the round section.
    int around = 16;

    // Where the section's +Y leans at the start; it is carried along from there
    // without twisting. Zero picks the world's up, or +Z for an upright path.
    Vec3 up {};
    float twistDegrees = 0.f;

    float creaseDegrees = 30.f;
};

// A round section along a path: cables, stands, strings, headphone bands, and
// with scales arms and fingers. u goes around the section and v along the path,
// in metres.
Primitive sweep(const Vector<Vec3>& path,
                float radius,
                const SweepSettings& settings = {});

// Any closed section around the origin. Looking back along the path, x is right
// and y up.
Primitive sweepSection(const Vector<Vec3>& path,
                       const Vector<Vec2>& section,
                       const SweepSettings& settings = {});

// A flat band, `width` across and `thickness` along `up`: guitar straps, belts,
// music stands' lips.
Primitive strap(const Vector<Vec3>& path,
                float width,
                float thickness,
                const SweepSettings& settings = {});
} // namespace Avenger::Shapes
