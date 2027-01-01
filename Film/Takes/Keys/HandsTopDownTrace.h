#pragma once

#include "Film/Performance/TracedKeys.h"

// Shot 066, 84.44 to 85.24 s: where the fingertips are in the original frames,
// measured against the bare keys at the end of the shot, to about 3 mm across and
// 5 mm along the keys. No key is seen going down. The octave is likely, not
// certain; so are the wrists' heights, which cannot be seen from above.
namespace Avenger::HandsTopDownTrace
{
// Fingers: note, millimetres to the treble, millimetres from the panel.
inline Performance::KeysTrace right()
{
    using enum Performance::KeyTouch;
    constexpr auto A4 = 69, As4 = 70, C5 = 72, Cs5 = 73, D5 = 74, E5 = 76, Fs5 = 78;

    // The index finger slides to the middle one and the thumb to the black key;
    // then only the whole hand sways, in and out most of all.
    return {
        {84.56,
         {{{A4, 3, 72, Hovering}, {C5, 1, 9}, {D5, -1, 8}, {E5, -4, 13}, {Fs5, -5, 45}}},
         55.f,
         1.f},
        {84.60,
         {{{A4, 5, 72, Hovering}, {Cs5, -3, 9}, {D5, 1, 8}, {E5, -1, 15}, {Fs5, -5, 46}}},
         55.f,
         1.f},
        {84.64,
         {{{As4, -4, 71}, {Cs5, 0, 9}, {D5, 3, 8}, {E5, 1, 17}, {Fs5, -5, 47}}},
         55.f,
         1.f},
        {84.80,
         {{{As4, -5, 65}, {Cs5, -2, 8}, {D5, -1, 8}, {E5, -4, 13}, {Fs5, -5, 43}}},
         55.f,
         1.f},
        {84.88,
         {{{As4, -3, 68}, {Cs5, 1, 11}, {D5, 2, 8}, {E5, 0, 18}, {Fs5, -2, 49}}},
         55.f,
         1.f},
        {84.96,
         {{{As4, -1, 69}, {Cs5, 0, 12}, {D5, 0, 9}, {E5, 0, 19}, {Fs5, 0, 48}}},
         55.f,
         1.f},
        {85.04,
         {{{As4, -3, 70}, {Cs5, 2, 15}, {D5, 2, 11}, {E5, 3, 25}, {Fs5, 1, 51}}},
         55.f,
         1.f},
        {85.12,
         {{{As4, -2, 68}, {Cs5, -3, 15}, {D5, -2, 11}, {E5, -2, 20}, {Fs5, -2, 49}}},
         55.f,
         1.f},
        {85.20,
         {{{As4, -4, 66}, {Cs5, -1, 12}, {D5, -1, 8}, {E5, 0, 16}, {Fs5, -3, 47}}},
         55.f,
         1.f},
    };
}

inline Performance::KeysTrace left()
{
    using enum Performance::KeyTouch;
    constexpr auto E4 = 64, D4 = 62, Cs4 = 61, C4 = 60, B3 = 59, As3 = 58, A3 = 57, Gs3 = 56;

    // The fingers slide to the bass and back, twice, and start once more; the
    // thumb stays.
    return {
        {84.48,
         {{{E4, 6, 132}, {D4, 2, 27}, {Cs4, -4, 13}, {B3, 8, 24}, {A3, 2, 50}}},
         55.f,
         7.f},
        {84.64,
         {{{E4, 6, 132}, {D4, -5, 35}, {Cs4, -5, 22}, {B3, 9, 32}, {A3, 3, 56}}},
         55.f,
         7.f},
        {84.72,
         {{{E4, 6, 132}, {D4, -5, 35}, {Cs4, -5, 22}, {B3, 9, 32}, {A3, 3, 56}}},
         55.f,
         7.f},
        {84.80,
         {{{E4, 6, 133},
           {D4, -5, 33, Hovering},
           {Cs4, -3, 21, Hovering},
           {B3, 0, 31, Hovering},
           {A3, -4, 59, Hovering}}},
         55.f,
         6.f},
        {84.88,
         {{{E4, 6, 133},
           {Cs4, 1, 35, Hovering},
           {C4, -3, 22, Hovering},
           {As3, 2, 33, Hovering},
           {Gs3, 0, 60, Hovering}}},
         55.f,
         4.f},
        {84.96,
         {{{E4, 6, 133},
           {D4, -5, 33, Hovering},
           {Cs4, -5, 20, Hovering},
           {B3, 1, 31, Hovering},
           {A3, -1, 58, Hovering}}},
         55.f,
         6.f},
        {85.04,
         {{{E4, 6, 133},
           {Cs4, 5, 37, Hovering},
           {C4, 1, 24, Hovering},
           {As3, 3, 35, Hovering},
           {Gs3, 3, 63, Hovering}}},
         55.f,
         5.f},
        {85.12,
         {{{E4, 6, 134},
           {D4, -4, 35, Hovering},
           {Cs4, -3, 21, Hovering},
           {B3, 3, 33, Hovering},
           {A3, 1, 62, Hovering}}},
         55.f,
         6.f},
        {85.20,
         {{{E4, 6, 137, Lifted},
           {Cs4, 5, 43, Hovering},
           {Cs4, -6, 28, Hovering},
           {As3, 2, 36, Hovering},
           {Gs3, 0, 67, Lifted}}},
         60.f,
         5.f},
    };
}
} // namespace Avenger::HandsTopDownTrace
