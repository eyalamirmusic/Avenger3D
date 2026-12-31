#pragma once

#include "Film/Core/StageBuilder.h"

#include <array>

// A body as bones and angles, without any meshes: its measurements, and a pose
// to put it in. See docs/claude/characters-body.md.
//
// Root space: the floor under the pelvis at the origin, +Y up, the figure
// facing +Z, its left at +X. Every joint's own axes are the same as the root's
// when the figure stands to attention, except the hands'. So on any arm or leg
// the bone runs along -Y, and turnX(-90) lifts it to the front.
namespace Avenger::Characters
{
enum class Side
{
    Left,
    Right
};

// 1 on the left, where x is positive, and -1 on the right.
float signOf(Side side);

enum class Joint
{
    Pelvis,
    SpineLow,
    SpineMid,
    Chest,
    Neck,

    // At the top of the neck, where a head is attached: turn it to nod.
    Head,

    LeftCollar,
    LeftUpperArm,

    // The elbow bends with turnX(-degrees).
    LeftForearm,

    // Turns the wrist about the forearm, with turnY.
    LeftForearmTwist,

    // The wrist. The hand's own axes: +Z towards the fingers, -Y out of the
    // palm, so the same as a hand held out in front, palm down.
    LeftHand,

    LeftThigh,

    // The knee bends with turnX(degrees).
    LeftShin,
    LeftFoot,
    LeftToes,

    RightCollar,
    RightUpperArm,
    RightForearm,
    RightForearmTwist,
    RightHand,
    RightThigh,
    RightShin,
    RightFoot,
    RightToes
};

inline constexpr auto jointCount = 24;

template <typename T>
using PerJoint = std::array<T, static_cast<std::size_t>(jointCount)>;

constexpr std::size_t indexOf(Joint joint)
{
    return static_cast<std::size_t>(joint);
}

// The joint on that side, given the left one.
Joint on(Side side, Joint leftJoint);

struct BodyShape
{
    // With shoes, to the top of the head, which takes 0.23 m of 1.75.
    float height = 1.75f;

    // -1 is thin, 0 average, 1 heavy with a belly.
    float build = 0.f;

    // Factors of what is usual at this height. Longer legs shorten the torso.
    float shoulderWidth = 1.f;
    float hipWidth = 1.f;
    float armLength = 1.f;
    float legLength = 1.f;
};

// The bones of one figure.
struct BodySkeleton
{
    const TRS& bindOf(Joint joint) const { return bind[indexOf(joint)]; }

    BodyShape shape;

    // Each joint in its parent's space when its rotation is none.
    PerJoint<TRS> bind;

    // Of everything, and of the torso's height alone.
    float scale = 1.f;
    float torsoScale = 1.f;

    // Thickness of limbs.
    float girth = 1.f;

    float upperArm = 0.f, forearm = 0.f, thigh = 0.f, shin = 0.f;

    // From the ankle to the sole, and from the hip joints down to a seat.
    float ankleHeight = 0.f;
    float seatDrop = 0.f;
    float kneeRadius = 0.f;
};

BodySkeleton makeSkeleton(const BodyShape& shape = {});

struct Pose
{
    Quat& operator[](Joint joint) { return turns[indexOf(joint)]; }
    const Quat& operator[](Joint joint) const { return turns[indexOf(joint)]; }

    // The middle between the hip joints, in root space. The pelvis's own
    // rotation is the whole body's.
    Vec3 pelvis;

    // Each joint's rotation from attention, about its own axes.
    PerJoint<Quat> turns {};
};

// The parent of each joint, or Pelvis for the pelvis.
Joint parentOf(Joint joint);

// Where each joint is in root space.
PerJoint<TRS> placementsOf(const BodySkeleton& skeleton, const Pose& pose);

// The placement relative to the parent joint, or to the root for the pelvis.
TRS localOf(const BodySkeleton& skeleton, const Pose& pose, Joint joint);

// Upright, the arms relaxed at the sides in an A: how a body is built.
Pose restPose(const BodySkeleton& skeleton);

struct StandOptions
{
    // Between the feet, in metres; and how far the toes turn out.
    float stance = 0.22f;
    float toesOut = 8.f;

    // -1 stands on the right leg, 1 on the left.
    float weightShift = 0.f;
    float bendKnees = 0.f;
};

Pose stand(const BodySkeleton& skeleton, const StandOptions& options = {});

struct SitOptions
{
    float seatHeight = 0.46f;

    // The ankles ahead of the hips, and between the knees.
    float feetForward = 0.42f;
    float kneesApart = 0.3f;

    // Degrees, shared by the hips and the spine.
    float lean = 6.f;
};

// The pelvis is over the origin.
Pose sit(const BodySkeleton& skeleton, const SitOptions& options = {});

struct KneelOptions
{
    // 0 is upright on the knees, 1 sits on the heels.
    float sitBack = 0.f;
    float kneesApart = 0.26f;
    float lean = 0.f;
};

Pose kneel(const BodySkeleton& skeleton, const KneelOptions& options = {});

struct CrossLegOptions
{
    // Of what is sat on: a cushion, or the floor.
    float seatHeight = 0.f;
    float lean = 12.f;
};

Pose sitCrossLegged(const BodySkeleton& skeleton,
                    const CrossLegOptions& options = {});

struct LieOptions
{
    // From upright: 90 is flat on the back, the head towards -Z.
    float recline = 55.f;
    float seatHeight = 0.42f;

    // Off stretches the legs out along the seat.
    bool feetOnFloor = true;
};

Pose lieBack(const BodySkeleton& skeleton, const LieOptions& options = {});

// Bends the spine on top of the pose, in degrees: to the front, to the figure's
// left, and turning to its left. The pelvis and legs stay.
void leanTorso(Pose& pose, float forward, float left = 0.f, float twist = 0.f);

Pose blend(const Pose& from, const Pose& to, float amount);

// Left and right exchanged.
Pose mirrored(const Pose& pose);
} // namespace Avenger::Characters
