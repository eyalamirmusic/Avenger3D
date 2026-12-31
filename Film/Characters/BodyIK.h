#pragma once

#include "Film/Characters/BodyPose.h"

#include <optional>

// Hands and feet to where they are wanted, on top of a pose. Call them after
// whatever moves the torso, once per limb and per pose. They keep no state:
// the same pose and target always give the same angles, a target that moves
// slowly moves the limb slowly, and an elbow or knee never flips over unless
// its hint is on the line of the limb itself.
//
// Everything is in root space: see BodyPose.h.
namespace Avenger::Characters
{
// How a hand is held, from where its fingers and its palm should point. The
// same for both hands.
Quat handTurn(const Vec3& fingers, const Vec3& palm);

struct ArmTarget
{
    // Where the wrist goes, or with `grip` that point of the hand.
    Vec3 position;

    // How the hand is held: +Z along the fingers, -Y out of the palm. None
    // keeps the pose's own turn of the wrist.
    std::optional<Quat> rotation;

    // A point of the hand in its own axes, from the wrist: {0, -0.02, 0.09} is
    // in the palm, {0, -0.02, 0.17} at the fingertips. Needs a rotation.
    Vec3 grip;

    // A point the elbow leans towards. None hangs it down and a little out.
    std::optional<Vec3> elbowHint;

    // Lifts the elbow outwards about the line from shoulder to wrist, degrees.
    float elbowRaise = 0.f;

    // How much the shoulder itself goes along when the arm gets long: 0 to 1.
    float collar = 1.f;
};

// Exact up to 98.5% of the arm's length, then slows down towards 99.95%.
void reachWrist(const BodySkeleton& skeleton,
                Pose& pose,
                Side side,
                const ArmTarget& target);

struct LegTarget
{
    // On the floor or pedal: the sole's point right under the ankle. Without a
    // rotation, the ankle itself.
    Vec3 position;

    // How the foot stands: none turned is flat, toes to the front. No rotation
    // at all keeps the pose's own ankle.
    std::optional<Quat> rotation = Quat {};

    // A point the knee leans towards. None points it where the pelvis faces.
    std::optional<Vec3> kneeHint;

    // Leans the knee outwards, degrees.
    float kneeOut = 0.f;
};

void placeFoot(const BodySkeleton& skeleton,
               Pose& pose,
               Side side,
               const LegTarget& target);

struct AimOptions
{
    // The part of the turn that the chest takes, and how much of the rest the
    // neck and head do.
    float chest = 0.2f;
    float head = 1.f;
};

// Turns the chest a little, and the face, towards a point. It replaces the
// neck's and head's turns in the pose, and lets go of a point behind the back.
void aimAtPoint(const BodySkeleton& skeleton,
                Pose& pose,
                const Vec3& point,
                const AimOptions& options = {});
} // namespace Avenger::Characters
