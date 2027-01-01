#pragma once

#include "Film/Characters/FacePose.h"

// An experiment beside HeadSurface: the singer's head as a cage of points placed
// by hand, subdivided (Catmull-Clark). The cage has loops of its own round the
// eyes, the mouth and each nostril. Size, origin, axes and eyes are HeadSurface's.
namespace Avenger::Characters
{
struct CageFaceSettings
{
    // 0 is the resting face, 1 the mouth open as when singing.
    float open = 0.f;

    // The right side of nose and mouth lower than the left: 0 is a mirror image.
    float asymmetry = 1.f;

    int levels = 2;

    // Vertex colours for lips, mouth, nostrils and the shadow of a beard.
    bool isPainted = true;
};

// Every `open` gives the same vertices and triangles in the same order. The
// surface says where the eyes are.
Primitive makeCageFace(const HeadSurface& surface, const CageFaceSettings& settings = {});

// What a point of the subdivided cage belongs to. Mixed evenly between the cage's
// points, so along a loop that has one value everywhere it stays exactly that.
struct CageLabel
{
    enum Hole
    {
        None,
        Mouth,
        Eye,
        Nostril
    };

    // 0 on the rim of a hole (the lips' line, the lids' edge), less inside it,
    // 0.5 where the lips' red ends, 1 on plain skin.
    float ring = 1.f;

    // SkinSpot::under from the jaw's edge (0) on, less than 0 above it.
    float under = -1.f;

    float hole = 0.f;

    // On the rings round mouth and eyes: more than 0 for the upper lip or lid,
    // less for the lower, 0 in the corners.
    float upper = 0.f;
};

// The cage subdivided twice, in millimetres. Its points are the vertices of
// makeCageFace, in their order; its faces are bigger where the hair is, and have
// three or four corners.
struct CageSkin
{
    Vector<Vec3> points;

    // Lips, inside of the mouth, inside of a nostril.
    Vector<Vec3> tags;
    Vector<CageLabel> labels;
    Vector<Vector<int>> faces;

    // By face: 0 below the seam between the face's meshes, 1 above it on the
    // left, 2 on the right.
    Vector<int> regions;

    // Round the open end in the neck.
    Vector<int> neckLoop;
};

CageSkin makeCageSkin(const HeadSurface& surface);

// Of the half that is placed by hand, and of the whole.
struct CageFaceCount
{
    int handPlaced = 0;
    int points = 0;
    int faces = 0;
};

CageFaceCount cageFaceCount();

// How far the jaw is down at `open` = 1, for FacePose::jawOpen: it carries the
// lower teeth.
inline constexpr auto cageJawDegrees = 15.f;
} // namespace Avenger::Characters
