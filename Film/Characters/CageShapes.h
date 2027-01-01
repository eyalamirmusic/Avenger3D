#pragma once

#include "Film/Characters/CageFace.h"

// What the cage face can do: for each expression a table of moves of its hand-placed
// points, carried to every vertex by the cage's own subdivision. Moves add up, so
// each is a morph target of makeCageFace's mesh.
namespace Avenger::Characters
{
enum class CageShape
{
    // The lower half: zero from cageLowerTop up, which is under the whole seam.
    JawOpen, // by cageJawDegrees; shapes further up to about 1.35
    MouthWide,
    MouthRound,
    LowerLipDrop,
    TeethBared, // both rows, the jaw all but shut

    // Both halves.
    Smile,
    UpperLipRaise,

    // Both, but below the split it is MouthWide and Smile in the shares below, so
    // the lower mesh needs no target for it.
    Strain,

    // The upper half, one side at a time: zero below the split and at x = 0.
    BrowUp,
    BrowDown,
    BlinkHalf, // on the way to Blink, for the lid goes round the eyeball
    Blink
};

inline constexpr auto cageShapeCount = 12;

// Millimetres. The seam is the cage's row 7, from 47 mm at the nose to 41 at the ear.
inline constexpr auto cageLowerTop = 40.f;

inline constexpr auto strainWide = 0.35f;
inline constexpr auto strainSmile = 0.3f;

const char* cageShapeName(CageShape shape);

struct CageWeights
{
    float values[cageShapeCount] {};

    float& operator[](CageShape shape) { return values[static_cast<int>(shape)]; }
    float operator[](CageShape shape) const { return values[static_cast<int>(shape)]; }
};

// Brows and lids are side 0's: the plain mesh has the same on both sides.
CageWeights cageWeights(const FacePose& face, float teethBared = 0.f);

class CageShapes
{
public:
    explicit CageShapes(const HeadSurface& surface, const CageFaceSettings& settings = {});

    // makeCageFace's mesh at rest.
    const Primitive& rest() const { return neutral; }

    // In metres, one for each vertex of rest().
    const Vector<Vec3>& moves(CageShape shape) const { return offsets[static_cast<int>(shape)]; }

    // The mesh with the moves added and normals of its own.
    Primitive posed(const CageWeights& weights) const;

    // The vertices the tables' points are at, for tests: both sides, left first.
    Vector<int> lidEdge(bool isUpper) const;
    Vector<int> lips() const;

    // Numbers the cage must have for the tables to fit it.
    static int expectedPoints();

private:
    Primitive neutral;
    Vector<Vec3> offsets[cageShapeCount];
};
} // namespace Avenger::Characters
