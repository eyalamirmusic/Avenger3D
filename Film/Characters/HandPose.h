#pragma once

#include "Film/Core/StageBuilder.h"

#include <array>

// Everything about hands that needs no mesh: their joints, their poses, where
// the fingertips are, and the grips musicians use. See
// docs/claude/characters-hands.md.
//
// Wrist space: the origin is the middle of the wrist, +Z runs from the forearm
// to the fingers, +Y is the back of the hand and the palm faces -Y. The thumb
// is at +X on a right hand and at -X on a left one.
namespace Avenger::Characters
{
enum class HandSide
{
    Left,
    Right
};

enum class Finger
{
    Thumb,
    Index,
    Middle,
    Ring,
    Little
};

// One value for each finger, thumb first.
template <typename T>
using PerFinger = std::array<T, 5>;

// Degrees, all of them. Poses are anatomical: no value has a left or a right,
// so the same pose on the other hand is its mirror image.
struct FingerPose
{
    // At the knuckle, the middle joint and the last one; positive closes.
    std::array<float, 3> curl {};

    // Sideways at the knuckle, towards the thumb.
    float spread = 0.f;
};

struct ThumbPose
{
    // 0 lies beside the palm, 90 stands in front of it, facing the fingers.
    float opposition = 30.f;

    // Away from the index finger.
    float spread = 32.f;

    // At the saddle joint, the knuckle and the last joint.
    std::array<float, 3> curl {0.f, 10.f, 15.f};
};

struct HandPose
{
    ThumbPose thumb;

    // Index, middle, ring, little.
    std::array<FingerPose, 4> fingers {};

    FingerPose& finger(Finger which) { return fingers[size_t(which) - 1]; }

    const FingerPose& finger(Finger which) const
    {
        return fingers[size_t(which) - 1];
    }

    // Folds the little finger's side of the palm in, up to about 20.
    float cup = 0.f;

    // On top of the wrist node the body moves: bend is towards the palm, tilt
    // towards the thumb.
    float wristBend = 0.f;
    float wristTilt = 0.f;
};

// `amount` 0 is `from`, 1 is `to`.
HandPose blended(const HandPose& from, const HandPose& to, float amount);

// The other hand's place in a mirror at x = 0. The pose stays as it is.
Vec3 mirroredPlace(const Vec3& position);
TRS mirroredPlace(const TRS& placement);

// The hand's measures in metres, those of a right hand whichever side it is.
struct HandSkeleton
{
    struct Digit
    {
        // The first joint, in wrist space.
        Vec3 origin;

        // From each joint to the next; the last one to the fingertip's end.
        std::array<float, 3> lengths {};

        // Half the thickness at the three joints and of the fingertip.
        std::array<float, 4> radii {};
    };

    HandSide side = HandSide::Right;

    // 1 is a hand of 0.19 m.
    float scale = 1.f;

    PerFinger<Digit> digits;

    // The line along the palm that its little finger's side folds about.
    Vec3 cupOrigin;
};

HandSkeleton makeHandSkeleton(HandSide side = HandSide::Right,
                              float size = 0.19f,
                              float thickness = 1.f);

// Which way every part of the hand is turned, relative to its parent.
struct HandRotations
{
    Quat wrist;
    Quat cup;
    Quat web;
    PerFinger<std::array<Quat, 3>> digits;
};

HandRotations handRotations(HandSide side, const HandPose& pose);

struct Fingertip
{
    // The middle of the pad, and the way it faces.
    Vec3 position;
    Vec3 normal;

    // The fingertip is a ball about here.
    Vec3 centre;
    float radius = 0.f;
};

// In wrist space, for the wrist node as the body has placed it.
Fingertip
    fingertip(const HandSkeleton& skeleton, const HandPose& pose, Finger finger);

// A point given in the space of one of a digit's three parts, whose origins are
// their joints and whose +Z runs along the finger; thumb side is +X on both
// hands.
Vec3 pointOnFinger(const HandSkeleton& skeleton,
                   const HandPose& pose,
                   Finger finger,
                   int part,
                   const Vec3& point);

struct FingerReach
{
    HandPose pose;

    // How far the finger stays from the target, in metres: about 0 when it can
    // be reached.
    float miss = 0.f;
};

// Curls and spreads one finger so that its tip touches the target, in wrist
// space. With a surface normal (out of the key or string, towards the finger)
// the ball of the fingertip rests on the surface there; without one the middle
// of the pad comes to the target. The nearest pose to `from` is kept in spirit:
// it sets how much the last joint bends. Depends on nothing else, and takes
// microseconds, so call it every frame.
FingerReach reachWith(const HandSkeleton& skeleton,
                      const HandPose& from,
                      Finger finger,
                      const Vec3& target,
                      const Vec3& surfaceNormal = {});

// Where the wrist has to be for the hand to hold an object that is at `object`,
// in the same space: `objectInHand` comes from the ...InHand functions below.
TRS wristHolding(const TRS& object, const TRS& objectInHand);

// Poses.
HandPose relaxedHand();

// Lying on a table or a screen that is flatHandHeight() under the wrist.
HandPose flatHand();
float flatHandHeight(const HandSkeleton& skeleton);

HandPose fistHand();

// 1 is as wide as the hand goes.
HandPose openHand(float amount = 1.f);

// The other fingers folded away. `press` 0 is lifted, 1 has tapped: the tip
// travels about 2 cm.
HandPose pointingHand(float press = 0.f, Finger finger = Finger::Index);

struct KeyboardGrip
{
    // How far each finger's key is down: 0 rests on it, 1 is the full key
    // travel, below 0 is lifted off it.
    PerFinger<float> pressed {};

    // Between neighbouring fingers' keys, in metres.
    float keySpacing = 0.0235f;

    float keyTravel = 0.01f;
};

// Every fingertip lands on a plane of keys keyboardHandHeight() under the wrist
// (keys along X, their fronts towards the wrist).
HandPose keyboardHand(const HandSkeleton& skeleton, const KeyboardGrip& grip = {});
float keyboardHandHeight(const HandSkeleton& skeleton);

struct NeckShape
{
    float width = 0.046f;
    float depth = 0.022f;
    int strings = 6;
};

// Where the neck is in a fretting hand, in wrist space. The origin is on the
// fingerboard's middle, +Y out of the fingerboard and +X along the neck towards
// the nut: wristHolding(neckFrame, neckInHand(...)) puts the hand on a neck.
TRS neckInHand(const HandSkeleton& skeleton, const NeckShape& neck = {});

struct FrettingFinger
{
    // 1 is the string nearest the palm, the thinnest one. Between two strings
    // is fine.
    float string = 3.f;

    // Metres towards the nut (or the body, below 0) from the fret that lies
    // naturally under the finger; those are frettingReach() apart.
    float along = 0.f;

    // 0 hovers over the string, 1 holds it down.
    float press = 1.f;
};

// Index to little finger, thumb behind the neck.
HandPose frettingHand(const HandSkeleton& skeleton,
                      const std::array<FrettingFinger, 4>& fingers,
                      const NeckShape& neck = {});

// Along the neck, from its frame's origin, in metres: the finger's natural
// place.
float frettingReach(const HandSkeleton& skeleton, Finger finger);

// The index finger across all the strings; the others as given.
HandPose barreHand(const HandSkeleton& skeleton,
                   const std::array<FrettingFinger, 3>& others,
                   const NeckShape& neck = {});

// The pick between the thumb and the side of the index finger. Its frame: the
// origin between the two, +Z to the pick's tip, +X its flat side's normal.
HandPose pickHand(const HandSkeleton& skeleton);
TRS pickInHand(const HandSkeleton& skeleton);

// Finger-style bass: 0 is ready on the string, 1 has pulled through it. The
// thumb rests, stretched out.
HandPose pluckingHand(float index = 0.f, float middle = 1.f);

// A drum stick's frame: the origin is the pivot between thumb and index finger,
// on the stick's axis, and +Z runs to its tip. `rock` in degrees lifts the tip
// away from the drum. Hang the stick from the hand's root (HandParts::root).
inline constexpr auto stickRadius = 0.0072f;
HandPose stickHand(const HandSkeleton& skeleton);
TRS stickInHand(const HandSkeleton& skeleton, float rock = 0.f);

// A tablet held by its edge, fingers under it and thumb on top. Its frame: the
// origin on the underside where the middle finger holds it, +Y towards the
// thumb, +Z from the edge into the tablet. The edge is at z = -tabletGripDepth.
inline constexpr auto tabletGripDepth = 0.03f;
HandPose tabletHand(const HandSkeleton& skeleton, float thickness = 0.01f);
TRS tabletInHand(const HandSkeleton& skeleton);
} // namespace Avenger::Characters
