#pragma once

#include "Film/Characters/HandPose.h"
#include "Film/Core/Stage.h"
#include "Film/Kit/Materials/Body.h"

// A musician's hand from the wrist outward: 18 rigid parts and 5 nails on
// joints, posed with a HandPose.
//
// Its origin is the middle of the wrist. +Z runs along the forearm to the
// fingers, +Y is the back of the hand, the palm faces -Y; the thumb is at +X on
// a right hand, at -X on a left one. So under a wrist node with the figure's own
// axes a hand reaches forward, palm down. By default it is 0.19 m long from the
// wrist to the tip of the middle finger, 0.085 m wide without the thumb and
// 0.035 m thick. The wrist is an ellipse 0.054 m wide and 0.038 m high; behind it
// the hand ends in a dome, 0.019 m deep, inside a forearm of that section.
namespace Avenger::Characters
{
struct HandOptions
{
    HandSide side = HandSide::Right;

    // From the wrist to the tip of the middle finger, in metres.
    float size = 0.19f;

    // Of the fingers, as a factor: 0.9 is slender, 1.12 strong.
    float thickness = 1.f;

    Vec3 tone = Materials::skinOlive;

    // How far the nails stand out over the fingertips, in metres.
    float nailLength = 0.0005f;

    // How much bone and sinew shows: knuckles, tendons, and fingers that are
    // leaner between their joints. 0 is a child's hand, 1 a thin man's.
    float boniness = 0.5f;

    // How far the veins on the back stand out and show their blue, 0 to 1.
    float veins = 0.4f;
};

struct HandParts
{
    // The hand's own wrist joint; hang from it what the hand holds.
    NodeHandle root;

    // The palm's side of ring and little finger, which folds in.
    NodeHandle palmEdge;

    // The skin between thumb and index finger.
    NodeHandle thumbWeb;

    // Each finger's three parts, from the knuckle out. The thumb's first is
    // the ball of the thumb.
    PerFinger<std::array<NodeHandle, 3>> fingers;

    // For fingertip(), reachWith() and the grips.
    HandSkeleton skeleton;
};

// `wrist` is the body's wrist node. Two hands with the same options but for the
// side share their work, and a second pair in one stage shares the meshes.
HandParts addHand(StageBuilder& builder,
                  const HandOptions& options = {},
                  NodeHandle wrist = {});

void applyHandPose(StagePose& pose, const HandParts& parts, const HandPose& hand);
} // namespace Avenger::Characters
