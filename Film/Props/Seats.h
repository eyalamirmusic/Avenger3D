#pragma once

#include "Film/Core/StageBuilder.h"

// What people sit on in the control room, but for the sofa (Sofa.h). Every seat
// stands on the origin, the middle of its footprint, facing +Z.
namespace Avenger::Props
{
// Where one person sits: empty nodes to put a performer at, their +Z the way he
// faces. They move with the seat.
struct SeatAnchor
{
    // On the seat, under the middle of the hips.
    NodeHandle hips;

    // Where the shoulder blades touch the backrest, +Z out of it. Not valid on
    // a seat without one.
    NodeHandle back;
};

struct PianoBenchOptions
{
    // Where the root goes, relative to its parent (none: the stage).
    TRS placement {};
    NodeHandle parent {};

    // To the top of the pad; between 0.44 and 0.58.
    float seatHeight = 0.5f;
};

struct PianoBenchParts
{
    NodeHandle root;

    // The padded top, which the knobs raise.
    NodeHandle top;

    // At the short ends, turning about their own Y. The sitter's right is at -X.
    NodeHandle rightKnob;
    NodeHandle leftKnob;

    SeatAnchor seat;
};

// Black lacquer with a burgundy leather pad and a height knob at either short
// end: 0.55 x 0.33 m, 0.61 over the knobs, and seatHeight high. The bassist's.
PianoBenchParts addPianoBench(StageBuilder& builder,
                              const PianoBenchOptions& options = {});

struct StoolOptions
{
    TRS placement {};
    NodeHandle parent {};

    // To the top of the cushion; between 0.44 and 0.6.
    float seatHeight = 0.5f;
};

struct StoolParts
{
    NodeHandle root;

    // The seat and its screw, turning about Y.
    NodeHandle top;
    SeatAnchor seat;
};

// A round piano stool on a steel screw: three black legs, a red buttoned
// cushion 0.35 m across. The feet stand on a circle of 0.42 m.
StoolParts addStool(StageBuilder& builder, const StoolOptions& options = {});

struct OfficeChairOptions
{
    TRS placement {};
    NodeHandle parent {};

    // Degrees the seat is turned on its foot, counter-clockwise from above.
    float turn = 0.f;
};

struct OfficeChairParts
{
    NodeHandle root;

    // All above the gas spring, turning about Y.
    NodeHandle swivel;

    // The backrest, turning about X at the seat's rear.
    NodeHandle back;
    SeatAnchor seat;

    // On top of the arm pads, under each hand.
    NodeHandle rightArm;
    NodeHandle leftArm;
};

// Black leather in two long rolls, padded arms, a five-star foot on casters:
// 0.64 x 0.65 x 1.0 m, its seat 0.47 high.
OfficeChairParts addOfficeChair(StageBuilder& builder,
                                const OfficeChairOptions& options = {});
} // namespace Avenger::Props
