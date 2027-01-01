#pragma once

#include "Film/Performance/TracedGuitar.h"

// What the hands do from 123.60 to 128.20, read off the footage by eye at its 25
// frames a second: four passes from the low E to the high one, each higher up the
// neck, with jumps back at 124.66, 125.82 and 126.95. Frets are within one,
// `down` is inferred from a tip that stays in place. Fingers hidden behind others
// were put between what was seen before and after; where the footage has the
// middle finger reaching past under the index, they stay side by side here. The
// little finger at 123.60 and the ring finger at 124.16, 124.24, 125.28 and from
// 127.60 to 127.92 float, where the reading has them down: this hand reaches those
// only through the neck.
namespace Avenger
{
namespace NeckSideTrace
{
using Performance::FingerTouch;
using Performance::ThumbPlace;
using Performance::TracedFinger;

inline TracedFinger down(float string, float fret)
{
    return {string, fret, FingerTouch::Pressed};
}

inline TracedFinger over(float string, float fret)
{
    return {string, fret, FingerTouch::Hovering};
}

inline TracedFinger off(float string, float fret)
{
    return {string, fret, FingerTouch::Lifted};
}

// Index, middle, ring and little finger: string (1 is the high E) and fret.
inline std::vector<Performance::TracedFrets> frets()
{
    return {
        {123.60, {down(5.f, 8.f), down(6.f, 9.f), down(6.f, 10.f), over(5.f, 11.f)}},
        {123.76, {down(5.f, 8.f), off(6.5f, 10.f), down(6.f, 11.f), over(5.f, 12.f)}},
        {123.92, {over(5.f, 9.f), over(6.f, 11.5f), over(5.f, 12.5f), over(3.f, 13.5f)}},
        {124.00, {down(4.f, 10.f), down(4.f, 11.f), over(5.f, 12.f), over(2.f, 13.f)}},
        {124.08, {down(5.f, 10.f), down(5.f, 11.f), over(5.5f, 12.f), over(3.f, 13.f)}},
        {124.16, {over(4.5f, 10.f), over(4.5f, 11.f), over(6.f, 12.f), over(3.f, 13.f)}},
        {124.24, {over(3.f, 9.f), down(3.f, 10.f), over(6.f, 12.f), over(3.f, 13.f)}},
        {124.32, {down(2.f, 9.f), down(3.f, 10.f), over(5.5f, 12.5f), over(3.f, 14.f)}},
        {124.40, {down(2.f, 9.f), down(3.f, 10.f), over(5.f, 13.f), over(2.f, 14.f)}},
        {124.48, {down(2.f, 9.f), down(3.f, 11.f), over(2.f, 14.f), off(0.5f, 15.f)}},
        {124.56, {down(2.f, 9.f), down(3.f, 12.f), over(2.f, 13.f), over(0.5f, 14.f)}},
        {124.64, {over(4.5f, 12.f), over(5.f, 13.5f), over(4.5f, 14.5f), over(3.f, 15.5f)}},
        {124.72, {down(5.f, 11.f), over(6.f, 13.f), over(5.f, 14.f), over(4.f, 16.f)}},
        {124.80, {down(5.f, 12.f), over(6.f, 14.f), off(6.5f, 17.f), over(4.f, 18.5f)}},
        {124.92, {over(5.5f, 14.f), over(6.f, 15.5f), off(6.5f, 17.5f), over(5.f, 19.f)}},
        {125.04, {over(5.5f, 14.f), down(4.f, 15.f), off(6.5f, 17.f), over(5.f, 19.f)}},
        {125.12, {down(3.f, 13.f), down(4.f, 15.f), over(6.5f, 18.f), over(5.f, 20.f)}},
        {125.20, {down(3.f, 13.f), down(4.f, 15.f), over(6.f, 20.f), off(4.f, 21.f)}},
        {125.28, {over(3.5f, 13.5f), over(3.f, 16.f), over(5.f, 18.f), off(3.f, 20.f)}},
        {125.36, {down(4.f, 14.f), over(3.5f, 15.5f), down(4.f, 17.f), over(3.f, 19.f)}},
        {125.44, {down(4.f, 14.f), over(3.f, 15.5f), down(4.f, 17.f), over(2.f, 19.f)}},
        {125.52, {off(2.f, 13.f), over(3.f, 15.5f), over(3.f, 17.f), off(0.5f, 19.f)}},
        {125.60, {down(1.f, 12.f), down(2.f, 15.f), over(3.f, 18.f), over(1.f, 19.f)}},
        {125.68, {down(1.f, 12.f), down(2.f, 15.f), over(2.f, 17.f), over(1.f, 19.f)}},
        {125.76, {over(3.f, 14.f), over(3.f, 16.f), over(3.f, 17.5f), over(2.f, 19.f)}},
        {125.84, {down(5.f, 12.f), down(6.f, 14.f), over(6.f, 16.f), over(5.f, 18.f)}},
        {125.92, {down(5.f, 11.f), off(6.5f, 14.f), off(6.5f, 17.f), over(5.f, 19.f)}},
        {126.00, {over(4.f, 13.f), off(6.5f, 16.5f), over(5.f, 19.f), over(4.f, 20.f)}},
        {126.08, {off(6.5f, 16.f), off(6.5f, 18.f), over(5.5f, 19.5f), off(4.f, 20.5f)}},
        {126.16, {over(5.5f, 15.f), over(4.5f, 16.f), over(5.f, 18.f), off(3.f, 19.5f)}},
        {126.24, {over(4.f, 13.f), over(3.5f, 14.5f), over(4.5f, 16.f), off(4.5f, 18.f)}},
        {126.32, {down(3.f, 13.f), down(3.f, 14.f), over(4.f, 15.5f), over(4.f, 20.f)}},
        {126.40, {down(3.f, 13.f), down(3.f, 15.f), over(4.f, 16.5f), over(2.f, 19.f)}},
        {126.48, {over(3.f, 14.f), down(3.f, 15.f), over(3.f, 16.5f), over(3.f, 18.f)}},
        {126.56, {down(2.f, 13.f), down(2.f, 15.f), over(3.f, 16.f), over(3.f, 19.f)}},
        {126.64, {down(2.f, 13.f), down(2.f, 15.f), over(4.f, 16.5f), over(2.f, 19.f)}},
        {126.72, {down(2.f, 14.f), down(2.f, 15.f), over(3.f, 19.f), over(1.5f, 20.f)}},
        {126.80, {down(2.f, 14.f), down(2.f, 15.f), over(1.f, 19.f), over(0.5f, 20.f)}},
        {126.88, {over(2.f, 14.f), over(2.f, 17.f), over(1.5f, 19.f), over(1.f, 20.f)}},
        {126.96, {over(6.f, 16.f), over(6.f, 18.f), over(5.5f, 19.5f), over(4.5f, 20.5f)}},
        {127.04, {down(5.f, 13.f), over(6.f, 15.f), over(6.f, 18.f), over(4.f, 19.f)}},
        {127.12, {down(5.f, 14.f), down(6.f, 16.f), over(5.f, 17.5f), over(3.f, 19.f)}},
        {127.20, {over(5.5f, 14.5f), over(5.5f, 16.f), over(5.f, 17.5f), over(4.f, 19.f)}},
        {127.28, {down(4.f, 13.f), over(5.f, 16.f), over(4.5f, 17.5f), over(4.f, 20.f)}},
        {127.36, {down(4.f, 13.f), down(5.f, 16.f), over(5.f, 17.5f), over(2.f, 20.f)}},
        {127.44, {over(4.f, 14.f), down(4.f, 16.f), over(4.5f, 17.5f), over(2.f, 19.f)}},
        {127.52, {over(4.5f, 15.f), over(4.f, 16.5f), over(4.f, 17.5f), over(2.f, 20.f)}},
        {127.60, {over(4.f, 15.f), over(3.5f, 16.5f), over(5.f, 19.f), off(0.5f, 22.f)}},
        {127.68, {down(2.f, 14.f), over(3.f, 15.5f), over(4.f, 19.f), off(0.5f, 22.f)}},
        {127.76, {down(2.f, 14.f), over(3.f, 17.f), over(3.f, 20.5f), off(0.5f, 21.5f)}},
        {127.84, {down(2.f, 14.f), down(2.f, 16.f), over(2.f, 20.f), off(0.5f, 21.5f)}},
        {127.92, {over(2.f, 15.f), down(2.f, 16.f), over(3.f, 20.f), off(0.5f, 21.5f)}},
        {128.00, {down(1.f, 14.f), over(2.f, 16.5f), over(2.f, 21.f), off(0.5f, 22.f)}},
        {128.08, {down(1.f, 14.f), over(2.f, 18.f), over(2.f, 21.f), over(0.5f, 22.f)}},
        {128.16, {over(1.f, 15.f), over(2.f, 18.f), over(2.f, 21.f), over(0.5f, 22.f)}},
    };
}

// The thumb's fret, and how far the hand is rolled along the neck.
inline std::vector<Performance::TracedHold> holds()
{
    constexpr auto top = ThumbPlace::OverTheTop;
    return {
        {123.60, 8.f, top, 0.f},
        {124.00, 8.f, top, 0.3f},
        {124.24, 8.f, top, 0.5f},
        {124.56, 9.f, top, 0.5f},
        {124.72, 11.f, top, 0.3f},
        {124.88, 11.f, top, 0.4f},
        {125.04, 11.f, top, 0.8f},
        {125.60, 12.f, top, 1.f},
        {125.84, 11.5f, top, 0.3f},
        {126.00, 12.f, top, 0.5f},
        {126.16, 11.5f, top, 0.9f},
        {126.40, 12.f, top, 0.9f},
        {126.72, 12.f, top, 1.f},
        {126.96, 12.f, top, 0.4f},
        {127.12, 12.f, top, 0.6f},
        {127.28, 12.f, top, 0.9f},
        {128.00, 12.f, top, 1.f},
    };
}

// The turns of the picking hand's waves: string, place between the pickups, and
// how far the hand is rolled open.
inline std::vector<Performance::TracedPick> picks()
{
    return {
        {123.64, 6.f, 0.5f, 0.f},   {123.76, 5.f, 0.5f, 0.2f},  {123.92, 6.f, 0.5f, 0.f},
        {124.08, 2.f, 0.2f, 0.6f},  {124.20, 5.f, 0.5f, 0.3f},  {124.36, 1.f, 0.2f, 1.f},
        {124.48, 2.f, 0.5f, 0.6f},  {124.60, 1.f, 0.2f, 1.f},   {124.76, 6.f, 0.8f, 0.f},
        {124.92, 4.f, 0.5f, 0.3f},  {125.04, 6.f, 0.5f, 0.1f},  {125.20, 2.f, 0.2f, 0.7f},
        {125.32, 5.f, 0.5f, 0.4f},  {125.50, 1.f, 0.2f, 1.f},   {125.60, 3.f, 0.2f, 0.7f},
        {125.72, 1.f, 0.2f, 1.f},   {125.92, 6.f, 0.8f, 0.f},   {126.04, 5.f, 0.5f, 0.2f},
        {126.16, 6.f, 0.5f, 0.1f},  {126.32, 2.f, 0.2f, 0.7f},  {126.44, 4.f, 0.5f, 0.4f},
        {126.64, 1.f, 0.2f, 1.f},   {126.76, 3.f, 0.5f, 0.6f},  {126.88, 1.f, 0.2f, 1.f},
        {127.10, 6.f, 0.8f, 0.f},   {127.20, 4.f, 0.5f, 0.3f},  {127.32, 6.f, 0.5f, 0.1f},
        {127.48, 2.f, 0.5f, 0.7f},  {127.60, 5.f, 0.5f, 0.4f},  {127.76, 1.f, 0.2f, 1.f},
        {127.88, 4.f, 0.2f, 0.6f},  {128.06, 1.f, 0.2f, 1.f},
    };
}
} // namespace NeckSideTrace

inline const Performance::GuitarTrace& neckSideTrace()
{
    // Single strokes cannot be seen at 25 frames a second: the footage gives the
    // waves above, and the small strokes on the song's sixteenths are made up.
    static const auto trace = Performance::GuitarTrace {.frets = NeckSideTrace::frets(),
                                                        .holds = NeckSideTrace::holds(),
                                                        .picks = NeckSideTrace::picks(),
                                                        .stroke = 0.003f};
    return trace;
}
} // namespace Avenger
