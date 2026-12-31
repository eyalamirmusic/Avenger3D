#pragma once

#include "Film/Characters/BodyPose.h"
#include "Film/Characters/Head.h"
#include "Film/Core/StageBuilder.h"

// The skin between jaw and neck. Head and neck are rigid parts that go into each
// other, which shows as a hard edge under the ear once the head is turned up or
// down against the neck. This is a patch of skin that fills the crease: at every
// turn it has the shape of head and neck melted together. With the head straight
// it is hidden.
namespace Avenger::Characters
{
// The neck's skin over its joint, before the skeleton's scale.
struct NeckForm
{
    explicit NeckForm(const BodySkeleton& skeleton);

    // The two muscles that run from behind the ears to the breastbone, and the
    // throat between them: outwards in metres, at degrees from the front and 0
    // to 1 up the neck.
    static float relief(float angle, float up);

    // About how far a point is outside, negative inside. From the neck's top.
    float distance(const Vec3& point) const;

    float length = 0.07f;

    // Of its middle, forwards from the joint to the top, and where the head is.
    static constexpr auto topForward = 0.006f;
    static constexpr auto headForward = 0.008f;

    // Half the width and half the depth.
    float lowWidth, lowDepth, topWidth;
    static constexpr auto topDepth = 0.056f;
};

struct NeckFoldOptions
{
    HeadOptions head;
    float skinShine = 1.f;
};

// Hangs from the neck's joint.
NodeHandle addNeckFold(StageBuilder& builder,
                       const NeckFoldOptions& options,
                       const BodySkeleton& skeleton,
                       NodeHandle neck);

// For the head's turn on the neck, and how far the jaw is open.
void applyNeckFold(StagePose& stage, NodeHandle fold, const Quat& head, float jawOpen);
} // namespace Avenger::Characters
