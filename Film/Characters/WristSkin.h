#pragma once

#include "Film/Core/Stage.h"

// The skin round the wrist. Forearm and hand are rigid, and where they bent into
// each other an edge ran across the arm: here both are cut off short, and one
// skin that bends with them lies on their surfaces and joins them.
namespace Avenger::Characters
{
struct WristSkin
{
    // Wears the forearm's skin, and the wrist is under it.
    NodeHandle lowerForearm;

    // What the hand bends about; its mesh is the palm.
    NodeHandle palm;

    // The straight wrist in the lower forearm's space.
    EACPModels::TRS wrist;

    // 1 is a hand of 0.19 m.
    float scale = 1.f;
};

void addWristSkin(StageBuilder& builder, const std::string& name, const WristSkin& wrist);
} // namespace Avenger::Characters
