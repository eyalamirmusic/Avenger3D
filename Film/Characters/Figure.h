#pragma once

#include "Film/Characters/Body.h"
#include "Film/Characters/CastHeads.h"
#include "Film/Characters/FacePose.h"
#include "Film/Characters/Hand.h"

#include <array>

// A whole person: a clothed body with a head and hands, their pose, and the
// helpers that put them to work in a room. See docs/claude/characters.md.
//
// Origin: the floor under the figure, facing +Z, the left hand at +X. About
// 220,000 triangles; every further outfit adds what differs from the others.
namespace Avenger::Characters
{
struct FigureOptions
{
    BodyShape shape;

    // castHead() has those of the film. Its skin tone is the whole figure's,
    // its `moreAccessories` are what showAccessories() switches between.
    HeadOptions head;

    // The first is the one shown unless a pose says otherwise.
    Vector<Outfit> outfits {Outfit {}};

    // Factors of what is usual at this height.
    float handSize = 1.f;
    float fingerThickness = 1.f;

    // As in HandOptions.
    float handBoniness = 0.5f;
    float handVeins = 0.4f;

    // Where it stands, if no pose says so. The helpers work in the stage's
    // space, so a parent has to be a plain group without a placement.
    TRS placement;
    NodeHandle parent;
};

struct FigureParts
{
    const HandParts& hand(Side side) const { return side == Side::Left ? left : right; }

    // Hide or show this for the whole person.
    NodeHandle root;
    BodyParts body;
    HeadParts head;
    HandParts left, right;

    // The skin in the crease between jaw and neck, see NeckFold.h.
    NodeHandle neckFold;

    // Only with HeadOptions::strongNeck, see Nape.h.
    NodeHandle nape;

    TRS placement;

    // On the head's node: the lips' middle and the eyes, the left one first.
    TRS headInNeck;
    Vec3 mouth;
    Vec3 eyes[2];

    // On the collar's node, for the left side.
    Vec3 shoulderTop;
};

FigureParts addFigure(StageBuilder& builder, const FigureOptions& options = {});

struct FigurePose
{
    HandPose& hand(Side side) { return side == Side::Left ? left : right; }
    const HandPose& hand(Side side) const { return side == Side::Left ? left : right; }

    // The floor under the pelvis, in the stage. The body's own space is there.
    TRS place;

    Pose body;
    FacePose face;
    HandPose left = relaxedHand();
    HandPose right = relaxedHand();

    int outfit = 0;
    int accessories = 0;
};

// Everything, with the outfit and accessories. A take that wants others calls
// showOutfit() or showAccessories() afterwards.
void applyFigurePose(StagePose& stage, const FigureParts& figure, const FigurePose& pose);

// This outfit, or these glasses and headphones, and no others.
void showOutfit(StagePose& stage, const FigureParts& figure, int index);
void showAccessories(StagePose& stage, const FigureParts& figure, int index);

// Halfway the outfit and accessories change over.
FigurePose blend(const FigurePose& from, const FigurePose& to, float amount);

// ---------------------------------------------------------------------------
// Helpers. All points, directions and placements are the stage's. They have no
// memory: equal calls give equal poses, slowly moving targets slow ones. Call
// them in the order they are in here: where the figure is, where it looks, and
// then the hands.

// A child's placement in the space its parent is placed in.
TRS combined(const TRS& parent, const TRS& child);

struct FootPlace
{
    // Under the ball of the foot, which is what presses a pedal.
    Vec3 position;

    // Degrees: the toes outwards, and the heel up (below 0 the toes).
    float toesOut = 7.f;
    float heelUp = 0.f;
};

struct StandPlace
{
    // Between the feet, on the floor.
    Vec3 position;

    // Degrees about +Y from facing +Z; 90 faces +X.
    float facing = 0.f;

    // `lean` is degrees to the front.
    StandOptions options;
    float lean = 0.f;

    // Instead of beside `position`. The knees give as far as they have to.
    std::optional<FootPlace> leftFoot, rightFoot;
};

// Relaxed arms and hands and a neutral face: change what you need.
FigurePose standAt(const FigureParts& figure, const StandPlace& place);

struct SeatPlace
{
    // What the hips sit on: the middle of the seat's surface.
    Vec3 seat;
    float facing = 0.f;

    // Degrees, to the front.
    float lean = 6.f;
    float floorHeight = 0.f;

    // Without places of their own the feet are on the floor in front.
    float feetForward = 0.42f;
    float kneesApart = 0.3f;
    std::optional<FootPlace> leftFoot, rightFoot;
};

FigurePose seatAt(const FigureParts& figure, const SeatPlace& place);

// For kneel(), sitCrossLegged() and lieBack(): the pose with its origin there.
FigurePose poseAt(const Vec3& position, float facing, const Pose& body);

struct LookOptions
{
    // The chest's part of the turn, and the head's of the rest. The eyes do
    // what is left, up to 30 degrees sideways and 20 up and down.
    float chest = 0.15f;
    float head = 0.8f;
};

// Lets go of a point behind the back.
void lookAt(const FigureParts& figure,
            FigurePose& pose,
            const Vec3& point,
            const LookOptions& options = {});

struct ArmOptions
{
    // Where the fingers point, as far as the palm allows. None is the way the
    // body faces, or up where the palm faces that way itself.
    std::optional<Vec3> fingers;

    // See ArmTarget in BodyIK.h; the hint is in the stage's space.
    float elbowRaise = 0.f;
    std::optional<Vec3> elbowHint;
    float collar = 1.f;
};

// Brings a fingertip to a point of a surface, the palm facing `palm`, by moving
// the arm: the hand keeps its pose, so set that first. The skin touches the
// point from the side the palm comes from: a key is played with the palm to
// {0, -1, 0}. Gives how far the fingertip stays away, in metres: about 0 within
// reach.
float touchWith(const FigureParts& figure,
                FigurePose& pose,
                Side side,
                Finger finger,
                const Vec3& point,
                const Vec3& palm,
                const ArmOptions& options = {});

// Curls one finger onto a point while the arm stays, for the other fingers of a
// chord. The normal is the surface's, towards the finger.
float bendFingerTo(const FigureParts& figure,
                   FigurePose& pose,
                   Side side,
                   Finger finger,
                   const Vec3& point,
                   const Vec3& normal);

// Puts the hand where it holds a thing that is at `object`. `objectInHand` comes
// from neckInHand(), stickInHand(), tabletInHand()... of HandPose.h, given
// figure.hand(side).skeleton; none puts the wrist itself there. Gives how far
// the thing would be off, in metres.
float holdAt(const FigureParts& figure,
             FigurePose& pose,
             Side side,
             const TRS& object,
             const TRS& objectInHand = {},
             const ArmOptions& options = {});

// The other way round: where a thing in the hand is, for StagePose::place of a
// node without a parent.
TRS heldIn(const FigureParts& figure,
           const FigurePose& pose,
           Side side,
           const TRS& objectInHand = {});

Fingertip fingertipOf(const FigureParts& figure,
                      const FigurePose& pose,
                      Side side,
                      Finger finger);

// Where things meet the figure. Pairs have the left one first. std::array, so
// that `auto eyes = pointsOf(...).eyes` is a copy, not a pointer to a dead one.
struct FigurePoints
{
    // +Z out of the face, +Y up it.
    TRS mouth;
    std::array<Vec3, 2> eyes;

    // On the shirt, halfway to the neck.
    std::array<Vec3, 2> shoulderTops;

    // On top of the thighs, +Y out of the lap and +Z towards the knees.
    TRS lap;

    // Under the balls of the feet, +Z to the toes and +Y up the leg.
    std::array<TRS, 2> soles;
};

FigurePoints pointsOf(const FigureParts& figure, const FigurePose& pose);
} // namespace Avenger::Characters
