#pragma once

#include "Film/Kit/Shapes/MeshOps.h"

#include <functional>

// The surfaces that bodies and clothes are made of: a stack of rounded sections
// along +Y, with folds pressed into it. A part covers a range of the stack and
// ends there in a dome around the joint. Two parts cut from one stack at a joint
// so fit without a seam, and stay closed when the joint bends.
namespace Avenger::Characters
{
using EACPModels::Primitive;
using EACPModels::Vector;

struct Section
{
    float y = 0.f;

    // Half the width and half the depth, and where the middle is.
    float halfWidth = 0.f;
    float halfDepth = 0.f;
    float x = 0.f;
    float z = 0.f;

    // 2 is an ellipse, more is boxier.
    float power = 2.f;
};

// A ridge in the cloth with a valley beside it, from one point to another.
// Angles are in degrees around the stack: 0 is the front, 90 is +X.
struct Fold
{
    float angle = 0.f;
    float y = 0.f;
    float endAngle = 0.f;
    float endY = 0.f;
    float width = 0.012f;
    float height = 0.005f;
};

struct Stack
{
    // Upwards.
    Vector<Section> sections;
    Vector<Fold> folds;

    // What is left of the folds at an angle and y, 0 to 1: under a print, whose
    // ink stiffens the cloth, there are few.
    std::function<float(float, float)> foldShare {};

    // Any more relief, outwards in metres, from the angle in degrees and y.
    std::function<float(float, float)> relief {};

    // After everything else, before the scale: a sole pressed flat.
    std::function<Vec3(const Vec3&)> deform {};

    // The mesh is (point - origin) * scale.
    Vec3 origin;
    Vec3 scale {1.f, 1.f, 1.f};
};

enum class StackEnd
{
    // Round, around the joint.
    Dome,

    // A hem: the cloth turned in, and hollow.
    Hem,

    // Nothing, where it is hidden.
    Open
};

struct StackRange
{
    float from = 0.f;
    float to = 0.f;
    StackEnd start = StackEnd::Dome;
    StackEnd end = StackEnd::Dome;

    // Of the domes, as a factor of the section's half depth.
    float domeHeight = 1.f;

    // The cloth's thickness at a hem, and how deep one can look in.
    float thickness = 0.003f;
    float hollow = 0.05f;

    int columns = 72;
    float rowHeight = 0.008f;

    // Given an angle and y: no cloth there, for another part to close.
    std::function<bool(float, float)> hole {};
};

// Texture in metres, u around and v up, the seam at the back. Valleys are
// darkened a little with the vertex colours.
Primitive cutFrom(const Stack& stack, const StackRange& range);

// A point of the mesh that cutFrom() makes, at an angle and y between its ends:
// what a part needs to know that joins it there.
struct SurfacePoint
{
    Vec3 position;
    Vec2 uv;
    float shade = 1.f;
};

SurfacePoint pointOn(const Stack& stack, float angle, float y);

struct PictureArea
{
    // Around the stack, and the picture's upper edge.
    float angle = 0.f;
    float top = 0.f;

    // In metres after the scale.
    Vec2 size;
    float lift = 0.0012f;
};

// Only what a picture on the same range covers, a little in front of it. UV 1
// is 0 to 1 with the picture's top at v = 1, UV 0 is in metres. Empty when the
// range is elsewhere.
Primitive pictureOn(const Stack& stack,
                    const StackRange& range,
                    const PictureArea& area);
} // namespace Avenger::Characters
