#include "Film/Characters/CageShapes.h"

#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Kit/Shapes/MeshOps.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <span>

namespace Avenger::Characters
{
namespace
{
constexpr auto radians = std::numbers::pi_v<float> / 180.f;

// ---------------------------------------------------------------------------
// The cage's points by name, numbered as CageFace.cpp adds them: the grid, the
// crown, an eye, a nostril, the mouth, and then the right side.

constexpr auto gridRows = 23;
constexpr auto gridColumns = 17;
constexpr auto crownRings = 3;
constexpr auto eyeRings = 5;
constexpr auto eyePoints = 12;
constexpr auto nostrilRings = 3;
constexpr auto nostrilPoints = 8;
constexpr auto mouthRings = 6;
constexpr auto mouthPoints = 11;

constexpr bool isInHole(int row, int column)
{
    return (row == 5 && column > 4 && column < 8) || (row == 11 && column == 2)
           || (row == 15 && column < 4);
}

constexpr auto gridPoints = gridRows * gridColumns - 8;
constexpr auto eyeStart = gridPoints + crownRings * gridColumns;
constexpr auto nostrilStart = eyeStart + eyeRings * eyePoints;
constexpr auto mouthStart = nostrilStart + nostrilRings * nostrilPoints;
constexpr auto halfPoints = mouthStart + mouthRings * mouthPoints;

int gridIndex(int row, int column)
{
    auto index = 0;

    for (int r = 0; r <= row; ++r)
        for (int c = 0; c < (r == row ? column : gridColumns); ++c)
            index += isInHole(r, c) ? 0 : 1;

    return index;
}

int eyeIndex(int ring, int point)
{
    return eyeStart + ring * eyePoints + point;
}

int mouthIndex(int ring, int point)
{
    return mouthStart + ring * mouthPoints + point;
}

// Each point's partner on the right side, itself where it is in the middle.
Vector<int> partners()
{
    auto isMiddle = Vector<int> {};
    isMiddle.resize(halfPoints, 0);

    for (int row = 0; row < gridRows; ++row)
    {
        if (!isInHole(row, 0))
            isMiddle[gridIndex(row, 0)] = 1;

        isMiddle[gridIndex(row, gridColumns - 1)] = 1;
    }

    for (int ring = 0; ring < crownRings; ++ring)
    {
        isMiddle[gridPoints + ring * gridColumns] = 1;
        isMiddle[gridPoints + ring * gridColumns + gridColumns - 1] = 1;
    }

    for (int ring = 0; ring < mouthRings; ++ring)
    {
        isMiddle[mouthIndex(ring, 0)] = 1;
        isMiddle[mouthIndex(ring, mouthPoints - 1)] = 1;
    }

    auto result = Vector<int> {};
    auto next = halfPoints;

    for (int i = 0; i < halfPoints; ++i)
        result.add(isMiddle[i] != 0 ? i : next++);

    return result;
}

// ---------------------------------------------------------------------------
// The moves of the left half, in millimetres. `row` and `first` are the grid's row
// and column, or a ring and the point on it, as in CageFace.cpp.

enum class Part
{
    Grid,

    // Along the ball the lids lie on: z is away from the eye's centre.
    Eye,
    Nostril,
    Mouth
};

// Mouth rings, from outside in, and eye rings.
enum { Border, Full, Line, Inside, Sulcus };
enum { Fold, Middle, Edge, Margin, Back };

// The lips' four rings and the skin behind them alike.
constexpr auto allLips = -1;

struct Run
{
    Part part = Part::Grid;
    int row = 0;
    int first = 0;
    Vec3 moves[12] {};
};

// clang-format off

// The fold from the nose's wing past the mouth's corner: skin goes in along column
// 5 and bulges beside it. Every shape that pulls the corners has its share.
constexpr Run foldRuns[] = {
    {Part::Grid, 9, 5, {{0,0,-0.5f}, {0,0.2f,0.9f}, {0,0.1f,0.6f}}},
    {Part::Grid, 10, 4, {{0,0,-0.4f}, {-0.3f,0.3f,-1.2f}, {-0.6f,0.4f,1.4f}, {-0.2f,0.2f,0.9f}}},
    {Part::Grid, 11, 4, {{0,0,-0.4f}, {-0.3f,0.3f,-1.7f}, {-1.3f,0.4f,1.8f}, {-0.5f,0.3f,1.1f}}},
    {Part::Grid, 12, 4, {{0,0,-0.2f}, {0,0,-1.9f}, {-1.6f,0.3f,1.9f}, {-0.6f,0.2f,1.2f}}},
    {Part::Grid, 13, 4, {{0,0,0}, {0.3f,0,-1.7f}, {-1.4f,0.2f,1.8f}, {-0.6f,0.1f,1.1f}}},
    {Part::Grid, 14, 5, {{0.3f,0,-1.1f}, {-0.8f,0.1f,1.4f}, {-0.4f,0,0.8f}}},
    {Part::Grid, 15, 5, {{0.2f,0,-0.6f}, {-0.4f,0,0.9f}, {-0.2f,0,0.4f}}},
};

// How much of the jaw's turn each point follows, from row 11 on. The mouth's
// corners hardly do: the upper lip stays a flat line and the lower one hangs from
// its ends.
constexpr float jawShares[][12] = {
    {0, 0, 0, 0, 0, 0, 0.04f, 0.08f, 0.12f, 0.2f, 0.3f, 0.4f},
    {0, 0, 0, 0, 0, 0.03f, 0.10f, 0.18f, 0.27f, 0.36f, 0.45f, 0.5f},
    {0, 0, 0, 0, 0.02f, 0.08f, 0.19f, 0.30f, 0.41f, 0.5f, 0.6f, 0.6f},
    {0, 0, 0, 0.01f, 0.08f, 0.18f, 0.33f, 0.46f, 0.57f, 0.65f, 0.7f, 0.7f},
    {0, 0, 0, 0, 0.25f, 0.34f, 0.50f, 0.64f, 0.74f, 0.8f, 0.8f, 0.8f},
    {1, 1, 0.97f, 0.86f, 0.60f, 0.60f, 0.72f, 0.83f, 0.9f, 0.9f, 0.9f, 0.85f},
    {1, 1, 1, 0.96f, 0.86f, 0.84f, 0.90f, 0.95f, 0.97f, 0.97f, 0.95f, 0.9f},
    {1, 1, 1, 1, 1, 0.99f, 1, 1, 1, 1, 1, 0.9f},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.95f, 0.85f},
    {0.85f, 0.85f, 0.85f, 0.85f, 0.85f, 0.85f, 0.85f, 0.8f, 0.8f, 0.7f, 0.6f, 0.5f},
};

constexpr float jawMouthShares[mouthPoints] = {0, 0, 0, 0.03f, 0.13f, 0.30f, 0.57f, 0.85f, 0.97f, 1, 1};

constexpr Run jawRuns[] = {
    {Part::Grid, 12, 6, {{0,0,-0.3f}, {0,0,-0.7f}, {0,0,-0.6f}}},
    {Part::Grid, 13, 0, {{0,0.8f,-0.2f}, {0,0.8f,-0.2f}, {0,0.8f,-0.2f}, {0.1f,0.9f,-0.3f}, {0.2f,0.6f,-0.4f}, {0,0,-0.4f}, {0,0,-0.8f}, {0,0,-1.1f}, {0,0,-0.8f}}},
    {Part::Grid, 14, 0, {{0,1.7f,-0.3f}, {0,1.7f,-0.3f}, {0,1.8f,-0.3f}, {0.2f,1.9f,-0.4f}, {0,1.2f,0.9f}, {0,0.3f,0.5f}, {0,0,-0.6f}, {0,0,-1.2f}, {0,0,-0.8f}}},
    {Part::Grid, 15, 4, {{-0.4f,0,2}, {-0.1f,0,0.9f}, {0,0,-0.4f}, {0,0,-1}, {0,0,-0.6f}}},
    {Part::Mouth, Border, 0, {{0,1.9f,-0.5f}, {0,1.8f,-0.5f}, {0,2,-0.5f}, {0.2f,1.9f,-0.6f}, {-0.2f,1,1.6f}, {-0.8f,0,3}, {-0.1f,-0.2f,2}, {0.1f,0,0.7f}}},
    {Part::Mouth, Full, 0, {{0,2.3f,-0.9f}, {0,2.2f,-0.9f}, {0,2.5f,-0.9f}, {0.2f,2.4f,-0.9f}, {-0.2f,1.3f,1.8f}, {-0.8f,0,3.6f}, {-0.1f,-0.4f,2.2f}, {0.2f,-0.6f,-0.4f}, {0,-0.6f,-0.6f}, {0,-0.6f,-0.8f}, {0,-0.6f,-0.8f}}},
    {Part::Mouth, Line, 0, {{0,2.8f,-1.5f}, {0,2.9f,-1.5f}, {0,3,-1.4f}, {0.2f,2.9f,-1.2f}, {-0.2f,1.6f,1.8f}, {-0.8f,0,3.8f}, {-0.1f,-0.7f,2.2f}, {0.2f,-1,-0.7f}, {0,-1,-1}, {0,-1,-1}, {0,-1,-1}}},
    {Part::Mouth, Inside, 0, {{0,3.2f,-0.7f}, {0,3.3f,-0.7f}, {0,3.4f,-0.7f}, {0.2f,3.2f,-0.7f}, {-0.2f,1.8f,1.6f}, {-0.8f,0,3.6f}, {-0.1f,-0.9f,2}, {0.2f,-1.2f,-0.3f}, {0,-1.2f,-0.4f}, {0,-1.2f,-0.4f}, {0,-1.2f,-0.4f}}},
};

constexpr Run wideRuns[] = {
    {Part::Grid, 12, 4, {{0.3f,0,0}, {0.6f,0,-0.2f}, {0.5f,0,0.2f}}},
    {Part::Grid, 13, 1, {{0.1f,0,-0.1f}, {0.3f,0,-0.2f}, {0.7f,0.1f,-0.4f}, {1.2f,0.1f,-0.7f}, {1.5f,0.2f,-0.7f}, {1.1f,0.2f,0.1f}, {0.5f,0.1f,0.2f}}},
    {Part::Grid, 14, 0, {{0,-0.1f,-0.3f}, {0.2f,-0.1f,-0.3f}, {0.7f,-0.1f,-0.5f}, {1.5f,0,-1}, {2.7f,0.3f,-1.9f}, {2.5f,0.3f,-1.4f}, {1.7f,0.3f,-0.2f}, {0.8f,0.2f,0.3f}}},
    {Part::Grid, 15, 4, {{4,0.4f,-2.3f}, {3.2f,0.4f,-1.5f}, {2.1f,0.3f,-0.5f}, {1,0.2f,0.2f}}},
    {Part::Grid, 16, 0, {{0,0.1f,-0.3f}, {0.3f,0.1f,-0.3f}, {0.8f,0.1f,-0.5f}, {1.7f,0.1f,-1.1f}, {3,0.3f,-2.2f}, {2.7f,0.3f,-1.4f}, {1.6f,0.2f,-0.3f}, {0.7f,0.1f,0.1f}}},
    {Part::Grid, 17, 1, {{0.2f,0,-0.1f}, {0.4f,0,-0.2f}, {0.9f,0,-0.5f}, {1.5f,0.1f,-0.9f}, {1.4f,0.1f,-0.7f}, {0.8f,0,-0.2f}}},
    {Part::Mouth, allLips, 0, {{0,0,-0.4f}, {0.3f,0,-0.4f}, {0.9f,0,-0.7f}, {1.9f,0.1f,-1.3f}, {3.3f,0.3f,-2.1f}, {4.5f,0.5f,-2.8f}, {3.3f,0.3f,-2.2f},{1.9f,0.1f,-1.4f}, {0.9f,0,-0.7f}, {0.3f,0,-0.4f}, {0,0,-0.4f}}},
    {Part::Mouth, Border, 0, {{0,-0.5f,0}, {0,-0.5f,0}, {0,-0.4f,0}, {0,-0.3f,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0.4f,0}, {0,0.5f,0}, {0,0.6f,0}, {0,0.6f,0}}},
};

// "Oh": with the open jaw the lips' edge is an upright oval, 13 mm to each side. The
// upper lip comes down and the lower one up, over the teeth, so without some jaw
// (0.32 for the whole of it) they press on each other.
constexpr Run roundRuns[] = {
    {Part::Grid, 12, 3, {{-0.3f,-0.4f,0.3f}, {-0.9f,-0.5f,0.4f}, {-1.2f,-0.3f,0.4f}, {-0.8f,0,0.2f}}},
    {Part::Grid, 13, 0, {{0,-0.5f,1.2f}, {0,-0.5f,1.2f}, {-0.2f,-0.8f,1.2f}, {-1.1f,-1.2f,1.3f}, {-2.6f,-1.3f,1.6f}, {-2.8f,-0.9f,1.3f}, {-1.9f,-0.3f,0.6f}, {-0.9f,0,0.1f}}},
    {Part::Grid, 14, 0, {{0,-1.1f,2.8f}, {0.1f,-1.3f,2.8f}, {-0.2f,-2,2.9f}, {-2.3f,-2.8f,3.2f}, {-5.8f,-2.7f,4.2f}, {-5.2f,-1.5f,2.8f}, {-3.2f,-0.5f,1.3f}, {-1.6f,-0.1f,0.5f}, {-0.6f,0,0}}},
    {Part::Grid, 15, 4, {{-8.5f,-2.1f,6}, {-6.2f,-1.3f,3.8f}, {-3.8f,-0.8f,1.9f}, {-2,-0.2f,0.7f}, {-0.8f,0,0.1f}}},
    {Part::Grid, 16, 0, {{0,0.5f,2.2f}, {0,0.5f,2.2f}, {-0.3f,0.6f,2.2f}, {-2.3f,0.2f,2.5f}, {-6.3f,-1.2f,4}, {-5,-0.8f,2.7f}, {-3,-0.3f,1.2f}, {-1.5f,0,0.4f}, {-0.5f,0,0}}},
    {Part::Grid, 17, 0, {{0,0.3f,0.8f}, {0,0.3f,0.8f}, {-0.2f,0.3f,0.8f}, {-1.3f,0,1}, {-2.8f,-0.3f,1.5f}, {-2.5f,-0.3f,1.1f}, {-1.5f,0,0.5f}, {-0.6f,0,0.1f}}},
    {Part::Mouth, Border, 0, {{0,-1.5f,3.5f}, {0.1f,-1.8f,3.5f}, {-0.5f,-2.8f,3.6f}, {-2.6f,-3.7f,3.9f}, {-7,-3.9f,5.5f}, {-10,-2.6f,8}, {-7.1f,-1,5.5f}, {-2.9f,0.3f,3.8f}, {-0.7f,0.9f,3.4f}, {-0.1f,0.8f,3.3f}, {0,0.8f,3.3f}}},
    {Part::Mouth, Full, 0, {{0,-2.1f,5.8f}, {-0.2f,-2.3f,5.8f}, {-1.8f,-3.4f,5.7f}, {-5.3f,-4,5.9f}, {-9.6f,-3.5f,7.6f}, {-11.6f,-2.4f,9.8f}, {-9.6f,-0.9f,7.6f}, {-5.4f,1.8f,5.9f}, {-1.9f,3.3f,5.7f}, {-0.4f,3.4f,5.6f}, {0,3.4f,5.6f}}},
    {Part::Mouth, Line, 0, {{0,-2.6f,5}, {-1.2f,-2.7f,5}, {-4.2f,-3.7f,5}, {-7.4f,-4,5.6f}, {-11,-3.3f,7.6f}, {-12.2f,-2.2f,10}, {-11,-0.7f,7.6f}, {-7.4f,2.4f,5.6f}, {-4.2f,4,5}, {-1.2f,4.1f,4.8f}, {0,4,4.8f}}},
    {Part::Mouth, Inside, 0, {{0,-2.6f,4.2f}, {-1.1f,-2.7f,4.2f}, {-3.9f,-3.7f,4.3f}, {-7,-4,4.9f}, {-10.5f,-3.3f,7}, {-11.6f,-2.2f,9}, {-10.5f,-0.7f,7}, {-7,2.4f,4.9f}, {-3.9f,4,4.3f}, {-1.1f,4.1f,4}, {0,4,4}}},
    {Part::Mouth, Sulcus, 0, {{0,-0.6f,1.2f}, {0,-0.6f,1.2f}, {-0.6f,-1,1.3f}, {-2.2f,-1.6f,1.8f}, {-5,-1.8f,3}, {-7,-1.6f,4}, {-5,-0.4f,3}, {-2.2f,0.6f,1.8f}, {-0.6f,0.8f,1.3f}, {0,0.7f,1.2f}, {0,0.7f,1.2f}}},
};

constexpr Run smileRuns[] = {
    {Part::Eye, Fold, 6, {{0,0.6f,0.3f}, {0,0.9f,0.5f}, {0,0.9f,0.5f}, {0,0.7f,0.3f}, {0,0.3f,0}}},
    {Part::Eye, Middle, 6, {{0,0.5f,0.1f}, {0,0.7f,0.2f}, {0,0.7f,0.2f}, {0,0.6f,0.1f}, {0,0.2f,0}}},
    {Part::Eye, Edge, 6, {{0,0.3f,0}, {0,0.5f,0}, {0,0.6f,0}, {0,0.5f,0}, {0,0.2f,0}}},
    {Part::Eye, Margin, 6, {{0,0.3f,0}, {0,0.5f,0}, {0,0.6f,0}, {0,0.5f,0}, {0,0.2f,0}}},
    {Part::Grid, 6, 4, {{0,0.4f,0.1f}, {0,1,0.5f}, {0,1.2f,0.6f}, {0,1.1f,0.5f}, {0.1f,0.6f,0.4f}, {0,0.3f,0.2f}}},
    {Part::Grid, 7, 4, {{0,0.6f,0.1f}, {0,1.2f,0.6f}, {0,1.5f,0.9f}, {0,1.5f,0.9f}, {0,0.9f,0.6f}, {0,0.4f,0.2f}}},
    {Part::Grid, 8, 3, {{0.2f,0.2f,0}, {0.1f,0.4f,0}, {0,1.1f,0.6f}, {0,1.9f,1.4f}, {0,1.9f,1.5f}, {0,1.2f,0.9f}, {0,0.5f,0.3f}}},
    {Part::Grid, 9, 3, {{0.7f,0.4f,0}, {0.3f,0.3f,-0.1f}, {0,1.1f,0.5f}, {0,2.3f,2}, {0,2.3f,2.1f}, {0,1.5f,1.3f}, {0,0.6f,0.4f}}},
    {Part::Grid, 10, 3, {{0.8f,0.4f,0}, {0.4f,0.3f,-0.2f}, {0.2f,1.2f,0.3f}, {0,2.6f,2.3f}, {0,2.7f,2.4f}, {0,1.7f,1.4f}, {0,0.6f,0.4f}}},
    {Part::Grid, 11, 3, {{0.5f,0.2f,0}, {0.4f,0.3f,-0.1f}, {0.4f,1.5f,0.2f}, {0.2f,2.9f,2.2f}, {0.1f,2.9f,2.4f}, {0,1.7f,1.4f}, {0,0.6f,0.4f}}},
    {Part::Grid, 12, 3, {{0.2f,0.1f,0}, {0.5f,0.4f,0}, {0.8f,2,0.2f}, {0.6f,3.3f,1.9f}, {0.3f,2.9f,2.1f}, {0.1f,1.6f,1.2f}, {0,0.5f,0.3f}}},
    {Part::Grid, 13, 1, {{0.1f,0,-0.1f}, {0.3f,0.1f,-0.2f}, {0.7f,0.5f,-0.4f}, {1.3f,1.4f,-0.6f}, {1.6f,2.8f,-0.2f}, {1.2f,3.4f,1.4f}, {0.6f,2.7f,1.6f}, {0.2f,1.4f,0.9f}}},
    {Part::Grid, 14, 0, {{0,-0.2f,-0.3f}, {0.2f,-0.2f,-0.3f}, {0.7f,0.1f,-0.5f}, {1.5f,1,-1}, {2.8f,2.6f,-1.6f}, {2.5f,3.3f,-0.8f}, {1.8f,3.3f,0.8f}, {0.9f,2.3f,1.2f}, {0.3f,1.1f,0.6f}}},
    {Part::Grid, 15, 4, {{4,4.1f,-2.6f}, {3.3f,3.8f,-1.3f}, {2.2f,2.9f,0.3f}, {1,1.8f,0.7f}, {0.4f,0.8f,0.4f}}},
    {Part::Grid, 16, 0, {{0,0.2f,-0.4f}, {0.3f,0.2f,-0.4f}, {0.8f,0.4f,-0.6f}, {1.7f,1.2f,-1.1f}, {3,2.8f,-2}, {2.6f,2.7f,-1.1f}, {1.6f,1.8f,0}, {0.7f,1,0.4f}}},
    {Part::Grid, 17, 1, {{0.1f,0.1f,-0.3f}, {0.4f,0.2f,-0.4f}, {0.8f,0.6f,-0.6f}, {1.4f,1.2f,-0.9f}, {1.3f,1.2f,-0.5f}, {0.8f,0.8f,-0.1f}}},
    {Part::Mouth, allLips, 0, {{0,-0.1f,-0.5f}, {0.3f,-0.1f,-0.5f}, {0.9f,0.2f,-0.8f}, {1.9f,1.2f,-1.3f}, {3.3f,2.9f,-2.3f}, {4.5f,4.5f,-3.3f}, {3.3f,3,-2.4f}, {1.9f,1.3f,-1.4f}, {0.9f,0.3f,-0.8f}, {0.3f,0,-0.5f}, {0,0,-0.5f}}},
    {Part::Mouth, Border, 0, {{0,-0.5f,0}, {0,-0.5f,0}, {0,-0.4f,0}, {0,-0.3f,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0.3f,0}, {0,0.5f,0}, {0,0.5f,0}, {0,0.5f,0}}},
};

constexpr Run raiseRuns[] = {
    {Part::Grid, 8, 2, {{0,0.2f,0.1f}, {0,0.5f,0.4f}, {0,0.6f,0.4f}, {0,0.6f,0.4f}, {0,0.3f,0.2f}}},
    {Part::Grid, 9, 2, {{0.2f,0.3f,0}, {0.7f,0.9f,0}, {0.3f,0.6f,-0.2f}, {0,0.9f,0.5f}, {0,0.7f,0.5f}, {0,0.3f,0.2f}}},
    {Part::Grid, 10, 2, {{0.2f,0.3f,0}, {0.8f,1,0}, {0.5f,0.8f,-0.3f}, {0,1.2f,0.5f}, {0,1.1f,0.8f}, {0,0.6f,0.4f}}},
    {Part::Grid, 11, 3, {{0.6f,1,0}, {0.6f,1,-0.3f}, {0.1f,1.4f,0.3f}, {0,1.4f,0.9f}, {0,0.8f,0.5f}}},
    {Part::Grid, 12, 0, {{0,0.3f,0.1f}, {0,0.3f,0.1f}, {0.1f,0.5f,0.1f}, {0.4f,1,0.1f}, {0.5f,1.4f,-0.1f}, {0.2f,1.7f,0.1f}, {0,1.5f,0.8f}, {0,0.9f,0.5f}}},
    {Part::Grid, 13, 0, {{0,1.4f,0.6f}, {0,1.4f,0.6f}, {0,1.7f,0.7f}, {0.2f,2.1f,0.7f}, {0.4f,2.1f,0.2f}, {0.2f,1.9f,-0.1f}, {0,1.5f,0.6f}, {0,0.8f,0.4f}}},
    {Part::Grid, 14, 0, {{0,2.5f,0.5f}, {0,2.5f,0.5f}, {0,2.8f,0.5f}, {0.2f,3,0.5f}, {0.4f,2.3f,0.1f}, {0.3f,1.7f,-0.1f}, {0,1.1f,0.4f}, {0,0.5f,0.2f}}},
    {Part::Grid, 15, 4, {{0.3f,0.6f,-0.2f}, {0.2f,0.7f,-0.1f}, {0,0.5f,0.2f}}},
    {Part::Nostril, 0, 0, {{0,0.1f,0}, {0.1f,0.3f,0}, {0.4f,0.6f,0}, {0.6f,0.8f,0}, {0.3f,0.7f,0}, {0,0.4f,0}, {0,0.2f,0}, {0,0.1f,0}}},
    {Part::Nostril, 1, 0, {{0,0.1f,0}, {0.1f,0.3f,0}, {0.4f,0.6f,0}, {0.6f,0.8f,0}, {0.3f,0.7f,0}, {0,0.4f,0}, {0,0.2f,0}, {0,0.1f,0}}},
    {Part::Mouth, Border, 0, {{0,3.1f,0.3f}, {0,3.2f,0.3f}, {0,3.5f,0.3f}, {0.2f,3.6f,0.2f}, {0.4f,2.3f,0}, {0.3f,0.5f,-0.2f}}},
    {Part::Mouth, Full, 0, {{0,3.5f,0}, {0,3.6f,0}, {0,3.9f,0}, {0.2f,3.9f,-0.1f}, {0.4f,2.3f,-0.1f}, {0.3f,0.5f,-0.2f}}},
    {Part::Mouth, Line, 0, {{0,3.8f,-0.3f}, {0,3.9f,-0.3f}, {0,4.2f,-0.3f}, {0.2f,4,-0.3f}, {0.4f,2.3f,-0.2f}, {0.3f,0.4f,-0.2f}}},
    {Part::Mouth, Inside, 0, {{0,3.9f,0}, {0,4,0}, {0,4.3f,0}, {0.2f,4.1f,0}, {0.4f,2.3f,0}, {0.3f,0.4f,-0.1f}}},
    {Part::Mouth, Sulcus, 0, {{0,2.2f,0}, {0,2.2f,0}, {0,2.2f,0}, {0,2,0}, {0.2f,1,0}}},
};

constexpr Run dropRuns[] = {
    {Part::Grid, 16, 0, {{0,-1.9f,1.1f}, {0,-1.9f,1.1f}, {0,-1.8f,1}, {0.2f,-1.5f,0.7f}, {0.2f,-0.8f,0.2f}, {0.1f,-0.3f,0}}},
    {Part::Grid, 17, 0, {{0,-0.8f,0.7f}, {0,-0.8f,0.7f}, {0,-0.8f,0.6f}, {0.1f,-0.6f,0.4f}, {0.1f,-0.3f,0.1f}}},
    {Part::Mouth, Border, 5, {{0,-0.2f,-0.1f}, {0.1f,-1.2f,0.1f}, {0.1f,-2.4f,0.8f}, {0,-2.9f,1.6f}, {0,-3,1.9f}, {0,-3,1.9f}}},
    {Part::Mouth, Full, 5, {{0,-0.3f,-0.1f}, {0.1f,-1.6f,0.1f}, {0.1f,-3.1f,0.9f}, {0,-3.7f,1.8f}, {0,-3.8f,2.2f}, {0,-3.8f,2.2f}}},
    {Part::Mouth, Line, 5, {{0,-0.3f,-0.1f}, {0.1f,-1.9f,0}, {0.1f,-3.8f,0.1f}, {0,-4.6f,0.2f}, {0,-4.8f,0.2f}, {0,-4.8f,0.2f}}},
    {Part::Mouth, Inside, 5, {{0,-0.3f,-0.1f}, {0.1f,-1.9f,0}, {0.1f,-3.8f,0.1f}, {0,-4.7f,0.1f}, {0,-4.9f,0.1f}, {0,-4.9f,0.1f}}},
    {Part::Mouth, Sulcus, 6, {{0,-0.8f,0}, {0,-2,0}, {0,-2.4f,0}, {0,-2.5f,0}, {0,-2.5f,0}}},
};

// Square, as in the film at 105.04 s: the upper lip is lifted beside the middle as
// much as in it, the lower one is turned out.
constexpr Run baredRuns[] = {
    {Part::Grid, 8, 3, {{0,0.5f,0.3f}, {0,0.6f,0.4f}, {0,0.6f,0.4f}, {0,0.4f,0.3f}}},
    {Part::Grid, 9, 3, {{0.8f,0.8f,0}, {0.3f,0.5f,-0.2f}, {0,0.9f,0.4f}, {0,1,0.8f}, {0,0.7f,0.6f}}},
    {Part::Grid, 10, 2, {{0.2f,0.2f,0}, {0.9f,1,0}, {0.6f,0.7f,-0.3f}, {0.2f,1.2f,0.4f}, {0,1.4f,1.1f}, {0,1.1f,0.9f}, {0,0.5f,0.4f}}},
    {Part::Grid, 11, 3, {{0.7f,1,0}, {0.7f,1.1f,-0.3f}, {0.4f,1.6f,0.2f}, {0.2f,1.8f,1.1f}, {0.1f,1.5f,1.1f}, {0,0.7f,0.5f}}},
    {Part::Grid, 12, 0, {{0,0.4f,0.2f}, {0,0.4f,0.2f}, {0.1f,0.6f,0.3f}, {0.5f,1.1f,0.2f}, {0.8f,1.7f,0}, {0.9f,2,0}, {0.6f,2,0.9f}, {0.3f,1.5f,0.9f}, {0,0.6f,0.4f}}},
    {Part::Grid, 13, 0, {{0,1.7f,0.8f}, {0,1.7f,0.8f}, {0.1f,2,0.9f}, {0.6f,2.5f,0.8f}, {1.3f,2.5f,0}, {1.6f,2.3f,-0.4f}, {1.1f,2,0.7f}, {0.5f,1.3f,0.8f}}},
    {Part::Grid, 14, 0, {{0,3,0.7f}, {0,3,0.7f}, {0.2f,3.4f,0.7f}, {1,3.5f,0.4f}, {2.1f,2.8f,-0.8f}, {2.2f,2.1f,-0.9f}, {1.5f,1.5f,0.3f}, {0.7f,0.8f,0.5f}}},
    {Part::Grid, 15, 4, {{3,0.2f,-2.3f}, {2.7f,0.3f,-1.6f}, {1.8f,0.4f,-0.1f}, {0.8f,0.3f,0.3f}}},
    {Part::Grid, 16, 0, {{0,-3,2}, {0,-3,2}, {0.4f,-2.9f,1.7f}, {1.3f,-2.7f,0.7f}, {2.7f,-1.8f,-1.1f}, {2.4f,-1,-1}, {1.4f,-0.5f,-0.1f}, {0.5f,-0.2f,0}}},
    {Part::Grid, 17, 0, {{0,-1.4f,1.4f}, {0,-1.4f,1.4f}, {0.2f,-1.4f,1.2f}, {0.7f,-1.3f,0.5f}, {1.4f,-0.9f,-0.3f}, {1.2f,-0.5f,-0.4f}, {0.6f,-0.2f,0}}},
    {Part::Grid, 18, 0, {{0,0.3f,0.7f}, {0,0.3f,0.7f}, {0,0.3f,0.6f}, {0.1f,0.2f,0.4f}, {0.2f,0,0.1f}}},
    {Part::Nostril, 0, 0, {{0,0.1f,0}, {0.1f,0.3f,0}, {0.4f,0.6f,0}, {0.6f,0.8f,0}, {0.3f,0.7f,0}, {0,0.5f,0}, {0,0.3f,0}, {0,0.1f,0}}},
    {Part::Nostril, 1, 0, {{0,0.1f,0}, {0.1f,0.3f,0}, {0.4f,0.6f,0}, {0.6f,0.8f,0}, {0.3f,0.7f,0}, {0,0.5f,0}, {0,0.3f,0}, {0,0.1f,0}}},
    {Part::Mouth, Border, 0, {{0,3.9f,0.5f}, {0,3.9f,0.5f}, {0.3f,4.2f,0.4f}, {1.1f,3.8f,-0.3f}, {2.2f,2.2f,-1.4f}, {2.9f,0.1f,-2.5f}, {2.4f,-2,-1.3f}, {1.4f,-3.6f,0.6f}, {0.5f,-4.2f,1.9f}, {0.1f,-4.3f,2.4f}, {0,-4.3f,2.4f}}},
    {Part::Mouth, Full, 0, {{0,4.5f,0.1f}, {0,4.6f,0.1f}, {0.3f,4.8f,0.1f}, {1.1f,4.2f,-0.6f}, {2.2f,2.1f,-1.6f}, {2.9f,0,-2.5f}, {2.4f,-2.5f,-1.2f}, {1.4f,-4.8f,0.7f}, {0.5f,-5.7f,2}, {0.1f,-5.9f,2.6f}, {0,-5.9f,2.6f}}},
    {Part::Mouth, Line, 0, {{0,4.9f,-0.4f}, {0,5,-0.4f}, {0.3f,5.1f,-0.4f}, {1.1f,4.3f,-0.9f}, {2.2f,2,-1.6f}, {2.9f,-0.1f,-2.5f}, {2.4f,-2.9f,-1.3f}, {1.4f,-5.8f,0.2f}, {0.5f,-7,1.1f}, {0.1f,-7.3f,1.5f}, {0,-7.3f,1.5f}}},
    {Part::Mouth, Inside, 0, {{0,5,0}, {0,5.1f,0}, {0.3f,5.2f,0}, {1.1f,4.4f,-0.5f}, {2.2f,2,-1.4f}, {2.9f,-0.1f,-2.4f}, {2.4f,-3,-1.2f}, {1.4f,-6,0.1f}, {0.5f,-7.3f,0.5f}, {0.1f,-7.6f,0.7f}, {0,-7.6f,0.7f}}},
    {Part::Mouth, Sulcus, 0, {{0,2.8f,0}, {0,2.8f,0}, {0.1f,2.8f,0}, {0.6f,2.6f,0}, {1.4f,1.6f,-0.6f}, {2,0,-1}, {1.4f,-1.6f,-0.6f}, {0.8f,-3,0}, {0.3f,-3.4f,0}, {0,-3.5f,0}, {0,-3.5f,0}}},
};

// The brows go up and the forehead's skin gathers above them.
constexpr Run browUpRuns[] = {
    {Part::Grid, 1, 1, {{0,0.4f,0}, {0,1.1f,-0.4f}, {0,1.6f,-0.6f}, {0,1.7f,-0.6f}, {0,1.7f,-0.6f}, {0,1.7f,-0.6f}, {0,1.5f,-0.5f}, {0,0.8f,-0.2f}}},
    {Part::Grid, 2, 1, {{0,1,0.2f}, {0,2.5f,0.7f}, {0,3.5f,1}, {0,4,1.2f}, {0,4.2f,1.2f}, {0,4.1f,1.1f}, {0,3.5f,0.8f}, {0,2.3f,0.4f}, {0,0.8f,0.1f}}},
    {Part::Grid, 3, 1, {{0,1.2f,0}, {0,2.9f,0.1f}, {0,4.2f,0.2f}, {0,5,0.2f}, {0,5.4f,0.2f}, {0,5.4f,0.1f}, {0,4.7f,0}, {0,3.2f,0}, {0,1.2f,0}}},
    {Part::Grid, 4, 2, {{0,0.4f,0}, {0,1.3f,0}, {0,1.8f,-0.2f}, {0,2.4f,-0.5f}, {0,2.6f,-0.6f}, {0,2.2f,-0.4f}, {0,1.2f,-0.1f}, {0,0.4f,0}}},
    {Part::Eye, Fold, 0, {{0,0.6f,0}, {0,0.9f,0}, {0,1,0}, {0,0.9f,0}, {0,0.5f,0}}},
};

// The brows go down and together; the skin between them stands up between two
// furrows.
constexpr Run browDownRuns[] = {
    {Part::Grid, 1, 1, {{-0.1f,-0.2f,-0.2f}, {-0.3f,-0.6f,0.1f}, {-0.4f,-0.8f,0}, {-0.4f,-0.8f,0}, {-0.3f,-0.6f,0}, {-0.2f,-0.4f,0}}},
    {Part::Grid, 2, 1, {{-0.4f,-0.8f,-1}, {-1.3f,-2,0.8f}, {-1.8f,-2.5f,0.8f}, {-1.8f,-2.5f,0.5f}, {-1.5f,-2.1f,0.2f}, {-1,-1.6f,0}, {-0.5f,-1,0}, {-0.2f,-0.4f,0}}},
    {Part::Grid, 3, 1, {{-0.6f,-1.4f,-1.2f}, {-1.7f,-3,1.2f}, {-2.4f,-4,1.3f}, {-2.6f,-4,1}, {-2.3f,-3.4f,0.7f}, {-1.8f,-2.6f,0.4f}, {-1,-1.6f,0.1f}, {-0.4f,-0.6f,0}}},
    {Part::Grid, 4, 1, {{-0.3f,-0.9f,0.3f}, {-0.8f,-1.7f,0.8f}, {-1.2f,-2.4f,1.3f}, {-1.3f,-2.6f,1.5f}, {-1,-2.3f,1.5f}, {-0.6f,-1.7f,1.2f}, {-0.3f,-1.1f,0.7f}, {0,-0.4f,0.2f}}},
    {Part::Grid, 5, 1, {{0,-0.4f,0.3f}, {-0.2f,-0.7f,0.4f}, {-0.2f,-0.5f,0.2f}}},
    {Part::Eye, Fold, 0, {{-0.2f,-1.3f,0.7f}, {-0.2f,-1.6f,0.9f}, {0,-1.4f,0.9f}, {0,-1,0.6f}, {0,-0.5f,0.2f}}},
    {Part::Eye, Middle, 0, {{0,-0.4f,0.2f}, {0,-0.5f,0.3f}, {0,-0.4f,0.3f}, {0,-0.3f,0.2f}}},
};

// Above the split; below it strain is made of a wide mouth and a smile.
constexpr Run strainRuns[] = {
    {Part::Grid, 2, 0, {{0,-0.4f,0.2f}, {-0.3f,-0.5f,-0.8f}, {-1,-1,0.7f}, {-1.2f,-1.2f,0.6f}, {-1,-1.2f,0.3f}, {-0.6f,-0.9f,0.1f}, {-0.3f,-0.5f,0}}},
    {Part::Grid, 3, 0, {{0,-0.8f,0.3f}, {-0.4f,-0.8f,-1}, {-1.2f,-1.6f,1}, {-1.6f,-2,1}, {-1.6f,-2,0.7f}, {-1.2f,-1.6f,0.4f}, {-0.7f,-1,0.2f}, {-0.3f,-0.5f,0}}},
    {Part::Grid, 4, 0, {{0,-0.7f,0.6f}, {-0.1f,-0.7f,0.5f}, {-0.3f,-0.9f,0.6f}, {-0.6f,-1.3f,0.8f}, {-0.6f,-1.3f,0.9f}, {-0.4f,-1.1f,0.8f}, {-0.2f,-0.8f,0.6f}, {0,-0.4f,0.3f}}},
    {Part::Grid, 5, 0, {{0,-0.3f,0.8f}, {0,-0.2f,0.8f}, {0,0,0.6f}, {0,0,0.2f}}},
    {Part::Grid, 5, 8, {{-0.5f,0.1f,0.5f}, {-0.3f,0.1f,0.2f}}},
    {Part::Grid, 6, 4, {{0,0.6f,0.2f}, {0,1.1f,0.5f}, {0,1.3f,0.6f}, {0,1.1f,0.5f}, {-0.3f,0.7f,0.5f}, {0,0.4f,0.3f}}},
    {Part::Eye, Fold, 0, {{0,-0.7f,0.3f}, {0,-1,0.5f}, {0,-1,0.5f}, {0,-0.7f,0.4f}, {0,-0.4f,0.1f}, {0,0,0}, {0,0.7f,0.3f}, {0,1.1f,0.5f}, {0,1.2f,0.5f}, {0,1,0.4f}, {0,0.5f,0.1f}}},
    {Part::Eye, Middle, 0, {{0,-0.5f,0.1f}, {0,-0.8f,0.1f}, {0,-0.9f,0.1f}, {0,-0.7f,0.1f}, {0,-0.4f,0}, {0,0,0}, {0,0.6f,0.1f}, {0,0.9f,0.2f}, {0,1,0.2f}, {0,0.8f,0.2f}, {0,0.4f,0}}},
    {Part::Eye, Edge, 0, {{0,-0.4f,0}, {0,-0.7f,0}, {0,-0.8f,0}, {0,-0.7f,0}, {0,-0.4f,0}, {0,0,0}, {0,0.4f,0}, {0,0.8f,0}, {0,0.9f,0}, {0,0.7f,0}, {0,0.3f,0}}},
    {Part::Eye, Margin, 0, {{0,-0.4f,0}, {0,-0.7f,0}, {0,-0.8f,0}, {0,-0.7f,0}, {0,-0.4f,0}, {0,0,0}, {0,0.4f,0}, {0,0.8f,0}, {0,0.9f,0}, {0,0.7f,0}, {0,0.3f,0}}},
};

// Where the lids' points are when shut, not how far they move: x and y from the
// eye's centre, z off the ball the lids lie on. The upper lid comes down to a line
// that hangs from corner to corner, and its margin passes the lower one's: no slit.
constexpr Vec3 shutLids[eyeRings][eyePoints] = {
    {{-12,5.2f,0.9f}, {-6.5f,7.6f,1.1f}, {0,8.4f,1.2f}, {6.5f,8,1.2f}, {12.5f,5.9f,1}, {17.4f,0.3f,0}, {12.3f,-6.2f,0.1f}, {6,-8.6f,0.1f}, {0,-9.2f,0.1f}, {-6.3f,-8.2f,0.1f}, {-12.5f,-5.3f,0}, {-17,-1.5f,0.8f}},
    {{-11.2f,1.5f,0.4f}, {-6,2.2f,0.6f}, {0,2.5f,0.7f}, {6,2.4f,0.6f}, {11.4f,1.8f,0.4f}, {15.7f,0,0.2f}, {11.2f,-3.9f,0.7f}, {5.6f,-5.8f,0.8f}, {0,-6.3f,0.8f}, {-6,-5.7f,0.8f}, {-11.6f,-3.8f,0.5f}, {-15.6f,-1.5f,0.2f}},
    {{-10.6f,-2.2f,0.6f}, {-5.5f,-3.2f,0.8f}, {0,-3.5f,0.8f}, {5.3f,-3,0.8f}, {10.1f,-1.6f,0.6f}, {13.9f,-0.1f,0.3f}, {10.1f,-2,0.4f}, {5.3f,-3.5f,0.5f}, {0,-4,0.5f}, {-5.5f,-3.7f,0.5f}, {-10.7f,-2.7f,0.4f}, {-14.5f,-1.4f,0}},
    {{-10.4f,-2.4f,0}, {-5.4f,-3.5f,0}, {0,-3.8f,0}, {5.2f,-3.3f,0}, {9.9f,-1.9f,0}, {13.4f,-0.1f,-0.7f}, {9.9f,-1.7f,-0.1f}, {5.2f,-3.1f,-0.1f}, {0,-3.6f,-0.1f}, {-5.4f,-3.3f,-0.1f}, {-10.4f,-2.2f,-0.2f}, {-13.9f,-1.3f,-1}},
    {{-10.8f,1.6f,0.1f}, {-5.8f,2,0.1f}, {0,2.2f,0.1f}, {5.8f,2.2f,0.1f}, {10.8f,1.6f,0.1f}, {14.5f,0.1f,-3}, {10.6f,-4.7f,-0.1f}, {5.4f,-6.6f,-0.1f}, {0,-7,-0.1f}, {-5.8f,-6.5f,-0.1f}, {-11,-4.7f,-0.1f}, {-14.8f,-1.2f,-3}},
};
// clang-format on

struct Table
{
    std::span<const Run> runs;

    // How much of foldRuns goes with it.
    float fold = 0.f;
};

Table tableOf(CageShape shape)
{
    switch (shape)
    {
        case CageShape::JawOpen:
            return {jawRuns, 0.55f};
        case CageShape::MouthWide:
            return {wideRuns, 0.6f};
        case CageShape::MouthRound:
            return {roundRuns, 0.f};
        case CageShape::LowerLipDrop:
            return {dropRuns, 0.f};
        case CageShape::TeethBared:
            return {baredRuns, 1.1f};
        case CageShape::Smile:
            return {smileRuns, 1.2f};
        case CageShape::UpperLipRaise:
            return {raiseRuns, 0.6f};
        case CageShape::Strain:
            return {strainRuns, 0.f};
        case CageShape::BrowUp:
            return {browUpRuns, 0.f};
        case CageShape::BrowDown:
            return {browDownRuns, 0.f};
        case CageShape::BlinkHalf:
        case CageShape::Blink:
            return {};
    }

    return {};
}

// ---------------------------------------------------------------------------

// As CageFace.cpp lays the lids on the eye.
constexpr auto lidClearance = 1.1f;

// Between two shapes a lid goes straight, and so nearer to the eye than in either.
constexpr auto chordRoom = 0.25f;

float softMax(float a, float b, float softness)
{
    auto h = std::clamp(0.5f + 0.5f * (a - b) / softness, 0.f, 1.f);
    return b + (a - b) * h + softness * h * (1.f - h);
}

Vec3 lidPoint(const Vec3& centre, float radius, const Vec3& place)
{
    auto ball = radius + lidClearance + place.z;
    auto depth = std::sqrt(std::max(ball * ball - place.x * place.x - place.y * place.y, 0.f));
    auto socket = ball - (place.x < 0.f ? 4.2f : 7.4f);
    return centre + Vec3 {place.x, place.y, softMax(depth, socket, 1.6f)};
}

Vec3 jawTurn(const Vec3& point, float share)
{
    auto hinge = HeadSurface::jawHinge() * 1000.f;
    auto turn = cageJawDegrees * radians * share;
    auto y = point.y - hinge.y;
    auto z = point.z - hinge.z;
    return {0.f,
            y * std::cos(turn) - z * std::sin(turn) - y,
            y * std::sin(turn) + z * std::cos(turn) - z};
}

// One step of the cage's subdivision, read from the mesh it gave, so that it
// numbers its points as that does.
class Step
{
public:
    Step(const Primitive& after, int pointsBefore)
        : before(pointsBefore)
        , count(after.vertices.size())
    {
        for (int i = 0; i < after.indices.size(); i += 6)
        {
            // Corner, next edge, face, edge before.
            auto quad = Quad {static_cast<int>(after.indices[i]),
                              static_cast<int>(after.indices[i + 1]),
                              static_cast<int>(after.indices[i + 2]),
                              static_cast<int>(after.indices[i + 5])};
            quads.add(quad);
        }
    }

    // Without the cage's creases: moves are smooth even where the skin is not.
    Vector<Vec3> smoothed(const Vector<Vec3>& old) const
    {
        auto sums = Vector<Vec3> {};
        auto counts = Vector<int> {};
        sums.resize(count);
        counts.resize(count, 0);

        for (const auto& quad: quads)
        {
            sums[quad.face] += old[quad.corner];
            ++counts[quad.face];
        }

        auto now = Vector<Vec3> {};
        now.resize(count);

        for (const auto& quad: quads)
            now[quad.face] = sums[quad.face] / static_cast<float>(counts[quad.face]);

        // An edge in the middle of a face's side has two corners from each face.
        for (const auto& quad: quads)
            for (auto edge: {quad.next, quad.previous})
            {
                sums[edge] += old[quad.corner];
                ++counts[edge];
            }

        auto middles = Vector<Vec3> {};
        middles.resize(count);

        for (const auto& quad: quads)
            for (auto edge: {quad.next, quad.previous})
                middles[edge] = sums[edge] / static_cast<float>(counts[edge]);

        auto faces = Vector<Vec3> {};
        faces.resize(count);

        for (const auto& quad: quads)
            for (auto edge: {quad.next, quad.previous})
                faces[edge] += now[quad.face] * 0.5f;

        auto isBorder = [&](int edge) { return counts[edge] < 4; };

        for (const auto& quad: quads)
            for (auto edge: {quad.next, quad.previous})
                now[edge] = isBorder(edge) ? middles[edge]
                                           : (middles[edge] * 2.f + faces[edge]) * 0.25f;

        struct Around
        {
            Vec3 faces, middles, border;
            int count = 0;
            int borders = 0;
        };

        auto around = Vector<Around> {};
        around.resize(before);

        for (const auto& quad: quads)
        {
            auto& here = around[quad.corner];
            here.faces += now[quad.face];
            here.middles += (middles[quad.next] + middles[quad.previous]) * 0.5f;
            ++here.count;

            for (auto edge: {quad.next, quad.previous})
                if (isBorder(edge))
                {
                    here.border += middles[edge];
                    ++here.borders;
                }
        }

        for (int i = 0; i < before; ++i)
        {
            const auto& here = around[i];
            auto n = static_cast<float>(here.count);
            now[i] = here.borders == 2
                         ? old[i] * 0.5f + here.border * 0.25f
                         : (here.faces / n + here.middles * (2.f / n) + old[i] * (n - 3.f)) / n;
        }

        return now;
    }

private:
    struct Quad
    {
        int corner, next, face, previous;
    };

    int before = 0;
    int count = 0;
    Vector<Quad> quads;
};

Vector<Vec3> smoothed(Vector<Vec3> moves, const Vector<Step>& steps, int levels)
{
    for (int i = 0; i < levels; ++i)
        moves = steps[i].smoothed(moves);

    return moves;
}

// The cage's moves that take the skin where the table says.
Vector<Vec3> fitted(const Vector<Vec3>& wanted, const Vector<Step>& steps)
{
    auto moves = wanted;

    for (int round = 0; round < 6; ++round)
    {
        auto skin = smoothed(moves, steps, 2);

        for (int i = 0; i < moves.size(); ++i)
            moves[i] += (wanted[i] - skin[i]) * 0.8f;
    }

    return moves;
}

// The whole cage's moves for a shape, in millimetres. `places` are the cage's
// points on the skin at rest.
class Mover
{
public:
    Mover(const HeadSurface& surface, const Vector<Vec3>& placesToUse)
        : centre(surface.eyeCentre(0) * 1000.f)
        , radius(surface.eyeRadius() * 1000.f)
        , places(placesToUse)
    {
    }

    Vector<Vec3> movesOf(CageShape shape) const
    {
        auto half = Vector<Vec3> {};
        half.resize(halfPoints);
        auto table = tableOf(shape);

        for (const auto& run: table.runs)
            add(half, run, 1.f);

        if (table.fold > 0.f)
            for (const auto& run: foldRuns)
                add(half, run, table.fold);

        if (shape == CageShape::JawOpen)
            addJaw(half);

        if (shape == CageShape::Blink || shape == CageShape::BlinkHalf)
            addLids(half, shape == CageShape::BlinkHalf);

        auto partner = partners();
        auto whole = Vector<Vec3> {};
        whole.resize(places.size());

        for (int i = 0; i < halfPoints; ++i)
        {
            auto move = half[i];

            if (partner[i] == i)
                move.x = 0.f;

            whole[i] = move;
            whole[partner[i]] = {-move.x, move.y, move.z};
        }

        return whole;
    }

private:
    void add(Vector<Vec3>& half, const Run& run, float share) const
    {
        for (int i = 0; i < 12; ++i)
        {
            auto move = run.moves[i] * share;

            if (dot(move, move) == 0.f)
                continue;

            auto point = run.first + i;

            if (run.part == Part::Grid)
                half[gridIndex(run.row, point)] += move;
            else if (run.part == Part::Nostril)
                half[nostrilStart + run.row * nostrilPoints + point] += move;
            else if (run.part == Part::Eye)
            {
                auto index = eyeIndex(run.row, point);
                auto arm = places[index] - centre;
                auto away = normalize(arm + Vec3 {move.x, move.y, 0.f});
                half[index] += away * (length(arm) + move.z) - arm;
            }
            else if (run.row != allLips)
                half[mouthIndex(run.row, point)] += move;
            else
                for (int ring = Border; ring <= Sulcus; ++ring)
                    half[mouthIndex(ring, point)] += move;
        }
    }

    void addJaw(Vector<Vec3>& half) const
    {
        for (int row = 11; row <= 21; ++row)
            for (int column = 0; column < gridColumns; ++column)
            {
                if (isInHole(row, column))
                    continue;

                auto share = 0.f;

                if (row == 21)
                    share = column < 12 ? 0.3f : 0.f;
                else
                {
                    share = jawShares[row - 11][std::min(column, 11)];

                    // Behind the ear the head stays as it is.
                    if (column >= 12)
                        share *= std::max(0.f, 1.f - 0.5f * static_cast<float>(column - 11));
                }

                auto index = gridIndex(row, column);
                half[index] += jawTurn(places[index], share);
            }

        for (int ring = 0; ring < mouthRings; ++ring)
            for (int point = 0; point < mouthPoints; ++point)
            {
                auto index = mouthIndex(ring, point);
                half[index] += jawTurn(places[index], jawMouthShares[point]);
            }
    }

    void addLids(Vector<Vec3>& half, bool isHalf) const
    {
        for (int ring = 0; ring < eyeRings; ++ring)
            for (int point = 0; point < eyePoints; ++point)
            {
                auto index = eyeIndex(ring, point);
                auto open = places[index] - centre;
                auto shut = lidPoint(centre, radius, shutLids[ring][point]) - centre;

                if (isHalf)
                    shut = normalize(open + shut)
                           * (0.5f * (length(open) + length(shut)) + chordRoom);

                half[index] += shut - open;
            }

        for (int column = 5; column <= 7; ++column)
            half[gridIndex(4, column)] += Vec3 {0.f, -0.5f, -0.2f} * (isHalf ? 0.5f : 1.f);
    }

    Vec3 centre;
    float radius = 0.f;
    const Vector<Vec3>& places;
};

bool isLower(CageShape shape)
{
    return shape <= CageShape::TeethBared;
}

bool isUpper(CageShape shape)
{
    return shape >= CageShape::Strain;
}

// Meshes that meet along the split or the middle must agree there.
float shareAt(CageShape shape, const Vec3& place)
{
    constexpr auto split = HeadSurface::faceSplit * 1000.f;
    auto share = 1.f;

    // The cage's row there dips to 41 mm beside the ears.
    if (isLower(shape))
        share *= smoothStep(cageLowerTop, cageLowerTop - 8.f, place.y);

    if (isUpper(shape))
        share *= smoothStep(split, split + 5.f, place.y);

    if (shape >= CageShape::BrowUp)
        share *= smoothStep(0.f, 4.f, std::abs(place.x));

    return share;
}
} // namespace

const char* cageShapeName(CageShape shape)
{
    static constexpr const char* names[] = {"JawOpen",
                                            "MouthWide",
                                            "MouthRound",
                                            "LowerLipDrop",
                                            "TeethBared",
                                            "Smile",
                                            "UpperLipRaise",
                                            "Strain",
                                            "BrowUp",
                                            "BrowDown",
                                            "BlinkHalf",
                                            "Blink"};
    return names[static_cast<int>(shape)];
}

CageWeights cageWeights(const FacePose& face, float teethBared)
{
    auto unit = [](float value) { return std::clamp(value, 0.f, 1.f); };
    auto lid = std::clamp(face.lids[0], -0.4f, 1.f);
    auto shut = std::max(0.f, 2.f * lid - 1.f);
    auto weights = CageWeights {};
    weights[CageShape::JawOpen] = std::clamp(face.jawOpen, 0.f, 1.35f);
    weights[CageShape::MouthWide] = unit(face.mouthWide);
    weights[CageShape::MouthRound] = unit(face.mouthRound);
    weights[CageShape::LowerLipDrop] = unit(face.lowerLipDrop);
    weights[CageShape::TeethBared] = unit(teethBared);
    weights[CageShape::Smile] = unit(face.smile);
    weights[CageShape::UpperLipRaise] = unit(face.upperLipRaise);
    weights[CageShape::Strain] = unit(face.strain);
    weights[CageShape::BrowUp] = unit(face.brows[0]);
    weights[CageShape::BrowDown] = unit(-face.brows[0]);
    weights[CageShape::BlinkHalf] = lid < 0.5f ? 2.f * lid : 1.f - shut;
    weights[CageShape::Blink] = shut;
    return weights;
}

CageShapes::CageShapes(const HeadSurface& surface, const CageFaceSettings& settings)
{
    auto rested = settings;
    rested.open = 0.f;
    neutral = makeCageFace(surface, rested);

    auto levels = std::max(settings.levels, 2);
    auto steps = Vector<Step> {};
    auto pointCount = cageFaceCount().points;
    auto places = Vector<Vec3> {};

    for (int level = 1; level <= levels; ++level)
    {
        auto mesh = makeCageFace(surface, {.asymmetry = 0.f, .levels = level, .isPainted = false});

        // The cage's points keep their numbers.
        if (level == 2)
            for (int i = 0; i < cageFaceCount().points; ++i)
                places.add(mesh.vertices[i].position * 1000.f);

        steps.add(Step {mesh, pointCount});
        pointCount = mesh.vertices.size();
    }

    auto mover = Mover {surface, places};

    for (int i = 0; i < cageShapeCount; ++i)
    {
        auto shape = static_cast<CageShape>(i);
        offsets[i] = smoothed(fitted(mover.movesOf(shape), steps), steps, settings.levels);

        for (int v = 0; v < offsets[i].size(); ++v)
            offsets[i][v] =
                offsets[i][v] * (0.001f * shareAt(shape, neutral.vertices[v].position * 1000.f));
    }

    auto& strain = offsets[static_cast<int>(CageShape::Strain)];

    for (int v = 0; v < strain.size(); ++v)
        strain[v] += moves(CageShape::MouthWide)[v] * strainWide
                     + moves(CageShape::Smile)[v] * strainSmile;
}

Primitive CageShapes::posed(const CageWeights& weights) const
{
    auto mesh = neutral;

    for (int i = 0; i < cageShapeCount; ++i)
        if (weights.values[i] != 0.f)
            for (int v = 0; v < mesh.vertices.size(); ++v)
                mesh.vertices[v].position += offsets[i][v] * weights.values[i];

    auto normals = Vector<Vec3> {};
    normals.resize(mesh.vertices.size());

    // In millimetres: normalize() gives nothing for the cross products of metres.
    for (int i = 0; i < mesh.indices.size(); i += 3)
    {
        auto corner = [&](int number) { return static_cast<int>(mesh.indices[i + number]); };
        auto place = [&](int number) { return mesh.vertices[corner(number)].position * 1000.f; };
        auto across = cross(place(1) - place(0), place(2) - place(0));

        for (auto number: {0, 1, 2})
            normals[corner(number)] += across;
    }

    for (int i = 0; i < normals.size(); ++i)
        mesh.vertices[i].normal = normalize(normals[i]);

    mesh = Shapes::withTangents(std::move(mesh));
    mesh.bounds = Shapes::boundsOf(mesh);
    return mesh;
}

Vector<int> CageShapes::lidEdge(bool isUpperLid) const
{
    auto partner = partners();
    auto result = Vector<int> {};

    for (auto side: {0, 1})
        for (int i = 0; i < 5; ++i)
        {
            auto index = eyeIndex(Margin, isUpperLid ? i : 10 - i);
            result.add(side == 0 ? index : partner[index]);
        }

    return result;
}

Vector<int> CageShapes::lips() const
{
    auto partner = partners();
    auto result = Vector<int> {};

    for (auto side: {0, 1})
        for (int ring = Border; ring <= Inside; ++ring)
            for (int point = 0; point < mouthPoints; ++point)
            {
                auto index = mouthIndex(ring, point);
                result.add(side == 0 ? index : partner[index]);
            }

    return result;
}

int CageShapes::expectedPoints()
{
    auto partner = partners();
    return *std::max_element(partner.begin(), partner.end()) + 1;
}
} // namespace Avenger::Characters
