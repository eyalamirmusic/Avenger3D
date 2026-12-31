#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

// Points for lathe, sweep and extrude: a few of your own in, many out.
namespace Avenger::Shapes
{
// How a surface passes over a point of the line it is made from. Auto is sharp
// where the line turns by more than the crease angle.
enum class Corner
{
    Auto,
    Smooth,
    Sharp
};

// Through every point (centripetal Catmull-Rom).
Vector<Vec3> smoothCurve(const Vector<Vec3>& points,
                         int samplesPerSpan = 12,
                         bool closed = false);

Vector<Vec2> smoothCurve(const Vector<Vec2>& points,
                         int samplesPerSpan = 12,
                         bool closed = false);

// Closed: the outline of a guitar's body from a dozen points around it.
Vector<Vec2> smoothOutline(const Vector<Vec2>& points, int samplesPerSpan = 12);

// From a to d, leaving towards b and arriving from c.
Vector<Vec3> bezier(const Vec3& a,
                    const Vec3& b,
                    const Vec3& c,
                    const Vec3& d,
                    int samples = 24);

// Straight runs with their corners rounded off, for bent pipes and cables along
// a wall. Sweep it with smooth = false.
Vector<Vec3>
    roundedPath(const Vector<Vec3>& points, float radius, int segments = 8);

// A cable hung between two points, its middle `sag` metres below them.
Vector<Vec3>
    hangingCable(const Vec3& from, const Vec3& to, float sag, int samples = 24);

// Closed outlines around the origin, counter-clockwise.
Vector<Vec2> circleOutline(float radius, int segments = 48);
Vector<Vec2>
    rectangleOutline(const Vec2& size, float cornerRadius = 0.f, int segments = 6);

// The corners of a closed outline rounded off.
Vector<Vec2>
    roundedOutline(const Vector<Vec2>& points, float radius, int segments = 6);
} // namespace Avenger::Shapes
