#pragma once

#include "Film/Characters/BodyIK.h"
#include "Film/Characters/BodyPose.h"
#include "Film/Characters/Outfit.h"
#include "Film/Core/Stage.h"

// A clothed figure from the neck down, without its hands. Rigid parts on the
// joints of BodyPose.h.
//
// Origin: the floor between the feet, facing +Z. 1.75 m tall with a head, about
// 0.6 m across the hanging hands. A pose moves the pelvis from there. Up to
// 100,000 triangles without the placeholders, a third of them the shirt.
//
// What the other modules hang from, for the default height of 1.75 m; both are
// joints, so a pose turns them:
//  - The head: `neckTop`, 1.52 m above the floor and 0.004 m behind the middle
//    when standing. +Y up along the neck, +Z where the face looks, +X to the
//    figure's left. The neck's skin ends there, 0.054 m wide to either side.
//  - Each hand: `wrists`, at the end of the forearm, 1.085 - 0.255 = 0.83 m
//    above the floor on a hanging arm. +Z along the forearm towards the
//    fingers, -Y out of the palm, +Y out of the back of the hand. So the thumb
//    is at -X on the left hand and at +X on the right. When the arm hangs the
//    palm faces the thigh; held out in front, it faces the floor. The forearm
//    ends there 0.0275 m wide to either side in X and 0.0195 m in Y.
namespace Avenger::Characters
{
struct BodyOptions
{
    BodyShape shape;

    // Linear, as Materials::skinFair, skinOlive and skinTan.
    Vec3 skin {0.46f, 0.26f, 0.165f};
    float skinShine = 0.4f;
    Outfit outfit;

    // More outfits on the same skin, numbered from 1: showOutfit() picks one.
    // Trousers and shoes equal to an earlier outfit's are not built again.
    Vector<Outfit> moreOutfits;

    // Of the wrist, to fit larger or smaller hands than usual for the height.
    float wristSize = 1.f;

    // A plain head and mittens, to judge the body with. Turn it off to attach
    // the real ones.
    bool hasPlaceholders = true;

    // Where the figure stands, and in what.
    TRS placement;
    NodeHandle parent;
};

// Handles of one kind on both sides.
struct NodePair
{
    NodeHandle on(Side side) const { return side == Side::Left ? left : right; }

    NodeHandle left, right;
};

struct BodyParts
{
    NodeHandle joint(Joint joint) const { return joints[indexOf(joint)]; }

    NodeHandle root;
    PerJoint<NodeHandle> joints;

    // Where a head and hands are attached: see above.
    NodeHandle neckTop;
    NodePair wrists;

    // Anchors, empty nodes to hang things from or to look up.
    // On the shoulder halfway to the neck, on the shirt: +Y up.
    NodePair shoulderTops;

    // Outside of the hips, at the height of the hip joints.
    NodePair hips;

    // On top of the thighs, between them, +Y out of the lap. applyPose() moves
    // it with the thighs.
    NodeHandle lap;

    // Under the pelvis, what rests on a seat.
    NodeHandle seat;

    // In front of each knee, the inside of each ankle joint, and the sole under
    // the ball of each foot, which is what presses a pedal.
    NodePair knees;
    NodePair ankles;
    NodePair balls;

    // The part of the shirt over the hips.
    NodeHandle hem;

    // Everything that is there with each outfit only: its clothes, and the skin
    // that it leaves bare.
    Vector<Vector<NodeHandle>> outfits;

    BodySkeleton skeleton;
};

BodyParts addBody(StageBuilder& builder, const BodyOptions& options = {});

// Every joint, the lap and the shirt's hem. Turning a joint in the StagePose
// after this overrules the pose.
void applyPose(StagePose& stage, const BodyParts& parts, const Pose& pose);

// This outfit and no other. As built they are all there at once.
void showOutfit(StagePose& stage, const BodyParts& parts, int index);

// The lap's node under the pelvis.
TRS lapPlacement(const BodySkeleton& skeleton, const Pose& pose);
} // namespace Avenger::Characters
