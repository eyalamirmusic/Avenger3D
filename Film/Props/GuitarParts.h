#pragma once

#include "Film/Kit/Shapes/Shapes.h"

#include <functional>

// What both guitars are put together from. For Guitars.cpp; everyone else wants
// Guitars.h.
namespace Avenger::Props::GuitarKit
{
using Shapes::Primitive;
using Shapes::Vector;

// The point of a closed outline nearest to another point.
struct NearestPoint
{
    Vec2 position;

    // Away from the shape, turning smoothly from one side to the next.
    Vec2 outwards;

    // From the outline, positive inside it.
    float depth = 0.f;
};

class OutlineField
{
public:
    explicit OutlineField(Vector<Vec2> outlineToUse);

    NearestPoint nearestTo(const Vec2& point) const;
    const Vector<Vec2>& getOutline() const { return outline; }

private:
    Vector<Vec2> outline, normals;
};

// A smoothed height over a plan, sampled on a grid.
class HeightGrid
{
public:
    // Gets a point and how deep it is inside the outline.
    using Height = std::function<float(const Vec2&, float)>;

    HeightGrid(const OutlineField& field, float cellToUse, const Height& height, int blurs);

    float heightAt(const Vec2& point) const;
    float depthAt(const Vec2& point) const;

    // Of the upper side.
    Vec3 normalAt(const Vec2& point) const;

    Vec2 pointAt(int column, int row) const;
    float depthAt(int column, int row) const;

    int getColumns() const { return columns; }
    int getRows() const { return rows; }

private:
    float sample(const Vector<float>& values, const Vec2& point) const;
    int indexOf(int column, int row) const { return row * columns + column; }

    Vec2 low;
    float cell = 0.f;
    int columns = 0;
    int rows = 0;
    Vector<float> heights, depths, slopesX, slopesY;
};

// A line around the rim of a slab: how far it is inside the outline and below
// the face, how far the surface has turned there from facing front (0) to
// facing outwards (90), and which mesh the band that ends here belongs to.
struct RimRing
{
    float inset = 0.f;
    float down = 0.f;
    float turn = 0.f;
    int part = 0;
};

struct SlabSettings
{
    float cell = 0.004f;

    // z of the front and of the back.
    HeightGrid::Height front, back;
    int blurs = 0;

    // From the face outwards. Both start with the same inset and end at inset 0,
    // facing outwards; the wall between them is part 0.
    Vector<RimRing> frontRim, backRim;
};

struct Slab
{
    // By part. Texture coordinates are x and y, plus on the wall the depth.
    Vector<Primitive> parts;
    HeightGrid front, back;
};

// A board cut to an outline in the XY plane, its front and back sculpted: bodies
// and headstocks.
Slab makeSlab(const Vector<Vec2>& outline, const SlabSettings& settings);

// Rings for a quarter round of this radius.
Vector<RimRing> roundRim(float radius, int segments = 5);

// The same sort of closed section at several places along a line, joined, with
// flat ends. u runs along the line and v around, in metres, from the first point.
Primitive loft(const Vector<Vector<Vec3>>& sections, float creaseDegrees = 35.f);

// Meshes gathered by material, so that small parts are drawn together.
class Batch
{
public:
    void add(MaterialHandle material, Primitive mesh, const TRS& placement = {});
    void addTo(StageBuilder& builder, const std::string& name, NodeHandle parent);

private:
    struct Entry
    {
        MaterialHandle material;
        Primitive mesh;
    };

    Vector<Entry> entries;
};

// Turns what stands on the origin along +Y to stand along `direction`.
Quat standingAlong(const Vec3& direction);

// Standing along +Y.
void addScrew(Batch& batch,
              MaterialHandle metal,
              MaterialHandle slot,
              const TRS& placement,
              float radius = 0.0027f);

// A half round bar bent over a fretboard, lying along Y at the origin's x.
// `surface` is the board's z at a y.
Primitive fretWire(float halfWidth,
                   float height,
                   const std::function<float(float)>& surface);
} // namespace Avenger::Props::GuitarKit
