#pragma once

#include "Film/Characters/Figure.h"
#include "Film/Props/Keyboards.h"

#include <vector>

// Hands on a keyboard that follow what was seen in the footage, finger by finger.
// Give a take's KeysPlaying the frames as `leftTrace` and `rightTrace`.
namespace Avenger::Performance
{
enum class KeyTouch
{
    // Holds its key down. The only one that moves a key.
    Pressed,

    // On what is under it, without weight.
    Resting,

    // Just clear of it, as a finger that slides.
    Hovering,

    // A finger's thickness over it.
    Lifted,

    // Clear of the black keys as well, whatever is under it: a finger of a hand that
    // goes somewhere else.
    Carried
};

struct TracedKeyFinger
{
    // As MIDI counts: 60 is middle C.
    int note = 60;

    // From the middle of the key to the treble, in millimetres.
    float aside = 0.f;

    // The middle of the fingertip from the back of the keys, where the panel
    // begins, in millimetres. A black key ends at 96, a white one at 148.
    float fromPanel = 100.f;

    KeyTouch touch = KeyTouch::Resting;
};

struct TracedHand
{
    double time = 0.0;

    // Thumb first.
    Characters::PerFinger<TracedKeyFinger> fingers;

    // Millimetres over the white keys.
    float wristHeight = 50.f;

    // Degrees the hand points to the treble.
    float turn = 0.f;

    // 0 is long, flat fingers and 1 round ones.
    float curl = 0.f;

    // Millimetres the wrist is farther from the panel than it would be for these
    // fingertips; the fingers straighten, and those too short for it hold it back.
    float drawnBack = 0.f;
};

// In order of time. The hand is smooth between two frames and still outside them.
// A finger goes down between a frame that has it over the key and the next one that
// has it pressed.
using KeysTrace = std::vector<TracedHand>;

struct TracedKeysPose
{
    struct Tip
    {
        // Where the ball of the fingertip rests, in the keyboard's root space.
        Vec3 contact;

        // Of the way to the key's bottom.
        float down = 0.f;
        int note = 0;
    };

    Characters::PerFinger<Tip> tips;
    float wristHeight = 0.f;
    float turn = 0.f;
    float curl = 0.f;
    float drawnBack = 0.f;
};

TracedKeysPose
    tracedAt(const KeysTrace& trace, const Props::KeyboardParts& keyboard, double time);

// Moves the arm and hand so that all fingertips are where the trace has them, as
// far as they reach.
void placeTracedHand(const Characters::FigureParts& figure,
                     const Props::KeyboardParts& keyboard,
                     const TRS& keyboardPlace,
                     Characters::Side side,
                     const TracedKeysPose& traced,
                     const Characters::ArmOptions& arm,
                     Characters::FigurePose& pose);
} // namespace Avenger::Performance
