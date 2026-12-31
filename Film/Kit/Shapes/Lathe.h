#pragma once

#include "Film/Kit/Shapes/Curves.h"

namespace Avenger::Shapes
{
struct ProfilePoint
{
    float radius = 0.f;
    float height = 0.f;

    // Smooth and Sharp overrule the crease angle.
    Corner corner = Corner::Auto;

    // Rounds this corner off with a radius; below 0 takes LatheSettings::edge.
    float round = -1.f;
};

struct LatheSettings
{
    // Around a full turn.
    int segments = 64;

    // Part of a turn starts at startDegrees from the front, towards +X.
    float sweepDegrees = 360.f;
    float startDegrees = 180.f;

    // Joins the last point to the first: a hoop, a shell with a wall.
    bool closed = false;

    // Fills the two cut faces of part of a turn.
    bool capEnds = true;

    // Rounds off every sharp corner that has no radius of its own.
    float edge = 0.f;
    int edgeSegments = 3;
    float creaseDegrees = 30.f;
};

// Turns a profile around +Y: drum shells, hoops, cymbals, knobs, microphones,
// stand bases, bottles, limbs.
//
// List the points going up the outside: from the axis at the bottom, out, up
// and back to the axis. A closed profile, or one with both ends on the axis,
// may run either way. Any other is a one-sided sheet, seen from the right of
// the direction it runs in. u goes around in metres at the widest point, v along
// the profile.
Primitive lathe(const Vector<ProfilePoint>& profile,
                const LatheSettings& settings = {});

// A smooth profile through a few points, for lathe(). Its ends at the axis are
// round when the curve arrives there level.
Vector<ProfilePoint> smoothProfile(const Vector<Vec2>& points,
                                   int samplesPerSpan = 8);
} // namespace Avenger::Shapes
