#pragma once

#include "Film/Core/Stage.h"

#include <array>

// The black combo amplifier with the silver grille that stands beside the
// guitarist and beside the bassist: 0.66 wide (X), 0.27 deep (Z), 0.50 high and
// 0.53 with its handle.
//
// The origin is on the floor under its middle; the grille faces +Z. Above the
// grille the front leans back by 21 degrees, and holds the control panel.
namespace Avenger::Props
{
struct AmpOptions
{
    std::string name = "Amp";
    TRS placement {};
    NodeHandle parent {};
};

inline constexpr auto ampKnobCount = 10;

struct AmpParts
{
    NodeHandle root;
    NodeHandle handle;
    NodeHandle pilotLamp;

    // Turn about their own +Y, which is the way out of the panel.
    std::array<NodeHandle, ampKnobCount> knobs;

    // The tilting legs on the left and right side, folded; they turn about X.
    std::array<NodeHandle, 2> legs;

    // In the amp's own space. The first input's outer face and the way out: a
    // CableEnd. Where a microphone points at the speaker from, 0.1 m in front.
    // The middle of the top. Where the mains cable leaves at the back.
    Vec3 input;
    Vec3 inputOutwards;
    Vec3 microphone;
    Vec3 top;
    Vec3 mains;
};

AmpParts addAmp(StageBuilder& builder, const AmpOptions& options = {});
} // namespace Avenger::Props
