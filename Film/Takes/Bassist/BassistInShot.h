#pragma once

#include "Film/Performance/Bass.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Bassist/BassShot.h"

#include <optional>

// The player of a fitted bass. The camera was measured against the bass, so that
// stays, and he comes to it: his shirt is against its back, and the bench's top
// rises until his thigh carries it.
namespace Avenger
{
struct BassistInShot
{
    // Degrees he faces to the left of the bass's front, and bends: forwards, to
    // his left, and turning to his left.
    float turn = 8.f;
    float lean = 10.f;
    float leanLeft = 0.f;
    float twist = 0.f;

    // Metres that he sits towards the neck, from the bass's origin.
    float alongNeck = 0.07f;

    // Metres that the bench's top is above its usual height. None brings the
    // thigh to the bass, within what the screw allows.
    std::optional<float> seatRaise;

    // Degrees the right thigh is lifted, the shin kept as it is.
    float thighUp = 0.f;

    // Degrees the head is turned besides looking at his hand: down, and to his
    // left.
    float headDown = 0.f;
    float headLeft = 0.f;

    // The red-stitched strap, bent to the shoulder of a player who leans.
    bool hasStrap = false;

    // Instead of that one, the take's own: see strapInShot().
    const FittedBassStrap* fittedStrap = nullptr;

    Wearing wearing {};
    Performance::BassPlaying playing;
};

// The red-stitched strap laid over him as he is at that time. For an object at
// namespace scope in the take's file, made from what playBassShot() is given.
FittedBassStrap strapInShot(const BassShot& shot, BassistInShot how, double filmTime);

// Call it after the bench and the bass are placed.
void playBassShot(StagePose& pose, double filmTime, const BassistInShot& how);
} // namespace Avenger
