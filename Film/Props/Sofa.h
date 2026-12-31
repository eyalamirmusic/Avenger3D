#pragma once

#include "Film/Props/Seats.h"

#include <array>

namespace Avenger::Props
{
struct SofaOptions
{
    // Where the root goes, relative to its parent (none: the stage).
    TRS placement {};
    NodeHandle parent {};

    // How far the seat has sunk under years of sitters: 0 is new.
    float wear = 1.f;
};

// Someone on his back along the sofa, his feet towards +X, head and shoulders
// propped in the corner between seat and backrest. Empty nodes: +Z is the way
// the body faces there, +Y the way to the head.
struct LyingAnchor
{
    NodeHandle hips;
    NodeHandle shoulders;
    NodeHandle head;
};

struct SofaParts
{
    NodeHandle root;
    NodeHandle seatPad;
    NodeHandle backPad;

    // From the end at +X to the end at -X. In the control room, where the sofa
    // is turned to face the room's +X, that is from the cupboards to the piano.
    std::array<SeatAnchor, 3> seats;
    LyingAnchor lying;
};

// The black leather sofa: two flat pads sewn and buttoned in squares, no arms,
// on a slim chrome frame. 2.0 x 0.85 x 0.87 m, the seat 0.42 high. It stands on
// the origin, the middle of its footprint, facing +Z.
SofaParts addSofa(StageBuilder& builder, const SofaOptions& options = {});
} // namespace Avenger::Props
