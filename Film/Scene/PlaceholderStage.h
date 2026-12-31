#pragma once

#include "Film/Core/Stage.h"

namespace Avenger
{
inline constexpr auto placeholderStageId = "placeholder";

// What takes on the placeholder stage may move, hide or light differently. The
// things stand on the floor, their origin under their middle.
struct PlaceholderParts
{
    // A green cone, 1 m tall, with a knob on top.
    NodeHandle totem;

    // A glowing orange ball on a block, 0.9 m tall.
    NodeHandle lamp;

    // A screen at the back, 1.7 m wide, hidden unless a take shows it, and what
    // it glows with: blue.
    NodeHandle screen;
    MaterialHandle screenGlow;

    // The light the stage is built for, from the front right.
    NodeHandle sun;

    // Off unless a take switches them on: a spot from the front left, and a
    // light in the lamp, which goes wherever the lamp does.
    NodeHandle sideKey;
    NodeHandle lampLight;
};

// Builds the stage if need be, so the handles are always valid.
const PlaceholderParts& placeholderStage();
} // namespace Avenger
