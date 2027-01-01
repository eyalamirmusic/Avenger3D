#pragma once

#include "Film/Performance/TracedKeys.h"

// Shot 025, 34.40 to 36.04 s: which keys go down in the original frames, and where
// the fingertips are. Seen going down: C3, A2, G2, D4 twice and C4; B2, the second
// A2, F2 and the D4 at 34.88 are likely. Which finger does it is mostly inferred,
// and so are the tips that the hands hide: the right thumb and index finger, the
// left ring and little finger.
//
// Notes are the real keyboard's. Its lowest key is an F and ours an E, so counted
// from the end the same note is one white key further in here.
namespace Avenger::SideRightFaceToCameraTrace
{
constexpr auto begins = 34.40;
constexpr auto ends = 36.04;

inline Performance::TracedHand at(double time, Performance::TracedHand hand)
{
    hand.time = time;
    return hand;
}

// Fingers: note, millimetres to the treble, millimetres from the panel.
inline Performance::KeysTrace left()
{
    using enum Performance::KeyTouch;
    constexpr auto D3 = 50, C3 = 48, B2 = 47, As2 = 46, A2 = 45, Gs2 = 44, G2 = 43;
    constexpr auto Fs2 = 42, F2 = 41, E2 = 40, D2 = 38, C2 = 36;

    auto onC3 = Performance::TracedHand {.fingers = {{{D3, 6, 154, Lifted},
                                                      {C3, 9, 118, Pressed},
                                                      {B2, 4, 76, Pressed},
                                                      {As2, 0, 82},
                                                      {Gs2, 0, 94}}},
                                         .wristHeight = 46.f,
                                         .turn = 4.f,
                                         .curl = 0.1f,
                                         .drawnBack = 25.f};
    auto hopping = Performance::TracedHand {.fingers = {{{B2, 8, 137, Carried},
                                                         {A2, 4, 84, Carried},
                                                         {G2, 8, 58, Carried},
                                                         {F2, 11, 68, Carried},
                                                         {E2, 10, 88, Carried}}},
                                            .wristHeight = 60.f,
                                            .turn = 2.f,
                                            .drawnBack = 25.f};
    auto flat = Performance::TracedHand {.fingers = {{{A2, -4, 116, Pressed},
                                                      {Fs2, 3, 46},
                                                      {E2, 8, 38},
                                                      {D2, 8, 52},
                                                      {C2, 10, 78}}},
                                         .wristHeight = 40.f,
                                         .turn = 6.f,
                                         .drawnBack = 25.f};
    auto landing = flat;
    landing.fingers[0].touch = Resting;

    // The wrist comes up and the fingers slope down to where they were.
    auto tilted = Performance::TracedHand {.fingers = {{{A2, -10, 116, Pressed},
                                                        {Fs2, 5, 50},
                                                        {E2, 8, 42},
                                                        {D2, 8, 56},
                                                        {C2, 10, 82}}},
                                           .wristHeight = 58.f,
                                           .turn = 6.f,
                                           .drawnBack = 25.f};
    auto tilting = tilted;
    tilting.fingers[0].touch = Hovering;

    auto arched = Performance::TracedHand {.fingers = {{{G2, 0, 118, Lifted},
                                                        {G2, -9, 66, Carried},
                                                        {E2, 6, 60, Carried},
                                                        {D2, 6, 70, Carried},
                                                        {C2, 8, 92, Carried}}},
                                           .wristHeight = 64.f,
                                           .turn = 4.f,
                                           .curl = 0.2f,
                                           .drawnBack = 30.f};

    // The index finger draws back along G as the thumb leaves F below it.
    auto onBoth = Performance::TracedHand {.fingers = {{{F2, 5, 132, Pressed},
                                                        {G2, -3, 90, Pressed},
                                                        {E2, 6, 76},
                                                        {D2, 6, 80},
                                                        {C2, 8, 98}}},
                                           .wristHeight = 60.f,
                                           .turn = 2.f,
                                           .curl = 0.3f,
                                           .drawnBack = 30.f};
    auto drawnBack = onBoth;
    drawnBack.fingers[1].fromPanel = 103.f;

    auto onG2 = drawnBack;
    onG2.fingers[0] = {F2, 6, 143, Hovering};
    onG2.fingers[1].fromPanel = 106.f;
    onG2.fingers[3].touch = Hovering;

    return {at(34.40, onC3),
            at(34.44, onC3),
            at(34.50, hopping),
            at(34.56, landing),
            at(34.60, flat),
            at(34.90, flat),
            at(34.96, tilting),
            at(35.02, tilting),
            at(35.06, tilted),
            at(35.32, tilted),
            at(35.40, arched),
            at(35.44, onBoth),
            at(35.48, onBoth),
            at(35.64, drawnBack),
            at(35.68, drawnBack),
            at(35.72, onG2),
            at(ends, onG2)};
}

inline Performance::KeysTrace right()
{
    using enum Performance::KeyTouch;
    constexpr auto E4 = 64, Ds4 = 63, D4 = 62, Cs4 = 61, C4 = 60, B3 = 59;
    constexpr auto A3 = 57;

    // The thumb stays under the palm all along.
    auto farIn = Performance::TracedHand {.fingers = {{{A3, 0, 130, Hovering},
                                                       {B3, 7, 42},
                                                       {C4, 2, 24},
                                                       {D4, 2, 26, Pressed},
                                                       {E4, 6, 64}}},
                                          .wristHeight = 44.f,
                                          .turn = 10.f,
                                          .drawnBack = 25.f};
    auto leaving = farIn;
    leaving.fingers[3] = {D4, -3, 32, Lifted};

    // Drawn back, the ring finger on the black key's edge.
    auto back = Performance::TracedHand {.fingers = {{{A3, -4, 134, Hovering},
                                                      {B3, 0, 52},
                                                      {C4, -6, 36},
                                                      {Cs4, 5, 46},
                                                      {E4, 8, 84}}},
                                         .wristHeight = 44.f,
                                         .turn = 10.f,
                                         .drawnBack = 25.f};
    auto onD4 = back;
    onD4.fingers[3] = {D4, 2, 43, Pressed};

    auto onD4Again = onD4;
    onD4Again.fingers[2] = {C4, -2, 32};
    onD4Again.fingers[4].fromPanel = 80.f;
    auto released = onD4Again;
    released.fingers[3].touch = Resting;

    auto inAgain = Performance::TracedHand {.fingers = {{{A3, -10, 128, Hovering},
                                                         {B3, -10, 44},
                                                         {B3, 6, 28},
                                                         {C4, 8, 24},
                                                         {Ds4, 3, 62}}},
                                            .wristHeight = 44.f,
                                            .turn = 10.f,
                                            .drawnBack = 25.f};
    auto shifting = inAgain;
    shifting.fingers[3].touch = Hovering;
    shifting.fingers[4] = {Ds4, -10, 55, Carried};

    // One key to the bass; the middle finger bends sharply and the others stay flat.
    auto onC4 = Performance::TracedHand {.fingers = {{{A3, -10, 128, Hovering},
                                                      {A3, 6, 50},
                                                      {B3, -2, 46},
                                                      {C4, 0, 26, Pressed},
                                                      {Cs4, 5, 48}}},
                                         .wristHeight = 44.f,
                                         .turn = 10.f,
                                         .drawnBack = 20.f};

    return {at(34.40, farIn),
            at(34.52, farIn),
            at(34.56, leaving),
            at(34.64, back),
            at(34.84, back),
            at(34.88, onD4),
            at(34.96, onD4),
            at(35.00, back),
            at(35.24, back),
            at(35.28, onD4Again),
            at(35.36, onD4Again),
            at(35.40, released),
            at(35.48, inAgain),
            at(35.64, inAgain),
            at(35.68, shifting),
            at(35.72, onC4),
            at(ends, onC4)};
}
} // namespace Avenger::SideRightFaceToCameraTrace
