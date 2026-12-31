#pragma once

#include "Film/Characters/BodyPose.h"
#include "Film/Characters/BodySurface.h"

// The cloth from a shirt's chest over the shoulder into its sleeve. Chest and
// sleeve are rigid and end short of the shoulder; this is one skin between them,
// which lies on both of their surfaces at its edges and bends with the arm.
namespace Avenger::Characters
{
struct ShoulderCloth
{
    // Where the sleeve is to end on its stack, a little under this cloth.
    static constexpr auto sleeveTop = -0.054f;

    // Whether the chest is left out at this angle and height of its stack.
    static bool isOpening(float angle, float y);

    // Both as they are cut, the torso's origin at the chest's joint, the sleeve
    // for the left arm.
    const Stack& torso;
    const Stack& sleeve;
    const BodySkeleton& skeleton;
};

// Hangs from the chest's joint; its other joints are the collar and upper arm.
void addShoulderCloth(StageBuilder& builder,
                      const ShoulderCloth& cloth,
                      Side side,
                      const PerJoint<NodeHandle>& joints,
                      MaterialHandle material);
} // namespace Avenger::Characters
