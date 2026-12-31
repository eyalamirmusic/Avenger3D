#pragma once

#include "Film/Kit/Shapes/Curves.h"

namespace Avenger::Shapes::Detail
{
struct ContourPoint
{
    Vec2 position;
    Corner corner = Corner::Auto;

    // The radius that rounds this corner off.
    float round = 0.f;
};

struct ContourVertex
{
    Vec2 position, normal;

    // Moving by -inset * d moves the lines beside this point inwards by d.
    Vec2 inset;

    float distance = 0.f;
};

// A line in the plane made ready to become a surface. Going along it, outside
// is on the right, so a closed one runs counter-clockwise.
struct Contour
{
    // Segment i runs from vertices[segments[i]] to the vertex after it. Sharp
    // corners have two vertices, one for each side.
    Vector<ContourVertex> vertices;
    Vector<int> segments;

    // Every point once, in order.
    Vector<Vec2> outline;
    Vector<Vec2> outlineInsets;

    float length = 0.f;
};

Contour makeContour(const Vector<ContourPoint>& points,
                    bool closed,
                    float creaseDegrees,
                    int roundSegments);

// How far a closed contour's sides can all move inwards before the first one has
// shrunk to nothing.
float largestInset(const Contour& contour);

// Shortens the insets where the line curves too tightly to move in by `depth`,
// and a little less so beside there, so that it does not cross itself.
void limitInsets(Contour& contour, float depth);

Vector<ContourPoint> contourPointsFrom(const Vector<Vec2>& points);

// Twice the area inside, negative for a clockwise outline.
float signedAreaTwice(const Vector<Vec2>& outline);

using Triangle2D = EACPModels::Array<int, 3>;

// Fills any outline that does not cross itself, counter-clockwise or not, with
// counter-clockwise triangles of indices into it.
Vector<Triangle2D> triangulate(const Vector<Vec2>& outline);
} // namespace Avenger::Shapes::Detail
