#pragma once

#include "Film/Core/StageBuilder.h"

#include <array>

namespace Avenger::Props
{
struct PianoOptions
{
    // Where the root goes, relative to its parent (none: the stage).
    TRS placement {};
    NodeHandle parent {};

    // What lies on the lid: basket, yellow chick, cup, papers and a cable.
    bool hasClutter = true;

    // The orange doll lies there too. Off when it is on the sofa or the counter
    // (addStripedDoll).
    bool hasDoll = true;
};

struct PianoParts
{
    NodeHandle root;

    // The front part of the top, its hinge along X behind it: turnX(-100)
    // throws it open, onto the rear part.
    NodeHandle lid;

    // Open, leaning on the front. Its hinge is the brass strip: turnX(103) shuts
    // it over the keys.
    NodeHandle fallboard;

    // Soft, middle and sustain pedal, from -X to +X. turnX(6) is all the way down.
    std::array<NodeHandle, 3> pedals;

    // All that lies on the lid, placed on it: scale 0 clears it.
    NodeHandle clutter;

    // An empty node on top of the lid, in the middle.
    NodeHandle lidTop;

    // An empty node on the white keys, at middle C's front edge: hands go here.
    // From key to key is 0.0235 m, the bass towards -X.
    NodeHandle keys;
};

// The black upright piano, open: 1.5 x 0.6 x 1.25 m, the white keys 0.735 high.
// It stands on the origin, the middle of its footprint, its keys towards +Z. The
// control room's faces that room's -Z: turnY(180). With what lies on the lid it
// is 1.4 high.
PianoParts addUprightPiano(StageBuilder& builder, const PianoOptions& options = {});

struct DollOptions
{
    TRS placement {};
    NodeHandle parent {};
};

struct DollParts
{
    NodeHandle root;

    // Turning about the neck and the shoulders.
    NodeHandle head;
    NodeHandle rightArm;
    NodeHandle leftArm;
};

// The orange rag doll with a red nose, black woollen hair and a striped jersey,
// about 0.35 m from head to shoes. It sits on the origin facing +Z, 0.29 high.
DollParts addStripedDoll(StageBuilder& builder, const DollOptions& options = {});

struct BasketOptions
{
    TRS placement {};
    NodeHandle parent {};
};

// The green wicker basket, 0.25 x 0.17 x 0.11 m, on the origin: on the piano, and
// in the white crate beside the sofa. Returns its root.
NodeHandle addWickerBasket(StageBuilder& builder, const BasketOptions& options = {});
} // namespace Avenger::Props
