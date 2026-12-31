#pragma once

#include "Film/Characters/BodyPose.h"
#include "Film/Characters/Head.h"
#include "Film/Characters/Outfit.h"
#include "Film/Core/StageBuilder.h"

// A strong bare neck for someone seen from behind: one skin from the shoulders
// inside the collar up to the back of the skull, over the plain neck. It bends
// with chest, neck and head, and folds when the head is thrown back. In front it
// ends low on the throat and leaves jaw and mouth alone.
namespace Avenger::Characters
{
struct NapeOptions
{
    HeadOptions head;

    // The skin comes out of this one's collar.
    Outfit outfit;
    float skinShine = 1.f;
};

// Hangs from the chest's joint.
NodeHandle addNape(StageBuilder& builder,
                   const NapeOptions& options,
                   const BodySkeleton& skeleton,
                   const PerJoint<NodeHandle>& joints);

// For the head's turn on the neck.
void applyNape(StagePose& stage, NodeHandle nape, const Quat& head);
} // namespace Avenger::Characters
