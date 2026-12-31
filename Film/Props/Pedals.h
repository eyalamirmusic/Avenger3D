#pragma once

#include "Film/Core/Stage.h"

#include <array>

// The guitarist's two distortion pedals, one family in two colours: a black steel
// wedge, 0.20 wide (X), 0.12 deep (Z), 0.058 high at the back and 0.036 at the
// front.
//
// The origin is on the floor under its middle. The front, with the footswitches,
// faces +Z, so its lettering is upright for someone who stands at +Z and looks
// towards -Z. A guitarist who faces +Z himself needs it turned by turnY(180).
namespace Avenger::Props
{
enum class PedalKind
{
    Red,
    Blue
};

struct PedalOptions
{
    PedalKind kind = PedalKind::Red;
    TRS placement {};
    NodeHandle parent {};
};

// A socket in the pedal's own space: the middle of its outer face, and the way
// out. What a CableEnd wants, once the pedal's placement is applied.
struct PedalJack
{
    Vec3 position;
    Vec3 outwards;
};

// The left one chooses a channel, the right one is the bypass.
inline constexpr auto pedalSwitchCount = 2;
inline constexpr auto pedalKnobCount = 7;

struct PedalParts
{
    NodeHandle root;

    // The chrome caps, which sink when pressed: see pressFootswitch().
    std::array<NodeHandle, pedalSwitchCount> footswitches;

    // Turn about their own +Y; at rest the pointers are where the film has them.
    std::array<NodeHandle, pedalKnobCount> knobs;

    // One lamp by each switch, lit and dark: see setPedalLamp().
    std::array<NodeHandle, pedalSwitchCount> litLamps;
    std::array<NodeHandle, pedalSwitchCount> darkLamps;

    // In the pedal's own space: the top of each cap at rest, where the ball of
    // the foot lands, and the way out of the sloping top.
    std::array<Vec3, pedalSwitchCount> ballOfFoot;
    Vec3 topNormal;

    PedalJack input;
    PedalJack output;
    PedalJack insert;
    PedalJack power;
};

PedalParts addPedal(StageBuilder& builder, const PedalOptions& options = {});

// 0 is up, 1 all the way down, 3 mm lower. The foot comes down with it.
inline constexpr auto footswitchTravel = 0.003f;
void pressFootswitch(StagePose& pose, const PedalParts& pedal, int index, float amount);

// Both are lit at rest.
void setPedalLamp(StagePose& pose, const PedalParts& pedal, int index, bool isLit);
} // namespace Avenger::Props
