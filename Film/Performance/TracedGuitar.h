#pragma once

#include "Film/Characters/Figure.h"
#include "Film/Props/Guitars.h"

#include <array>
#include <vector>

// Both hands on a guitar as they were read off the footage, instead of a part
// that is made up: give a GuitarTrace to GuitarPlaying::trace, and playGuitar()
// follows it. For a left hand on the neck.
//
// Each list is in order of its film times, needs at least one row, and holds
// before the first and after the last. Between two rows everything moves
// smoothly and comes to rest at the second one.
namespace Avenger::Performance
{
enum class FingerTouch
{
    // Holding the string down, just behind the fret.
    Pressed,

    // Over the string, not touching it.
    Hovering,

    // Well off the strings.
    Lifted
};

struct TracedFinger
{
    // As guitarists count: 1 is the high E, 6 the low one. Fractions lie between
    // two strings; a little below 1 or above 6 is past the neck's edge.
    float string = 3.f;

    // Fractions lie between two frets.
    float fret = 1.f;

    FingerTouch touch = FingerTouch::Hovering;
};

// Index to little finger.
struct TracedFrets
{
    double time = 0.0;
    std::array<TracedFinger, 4> fingers;
};

enum class ThumbPlace
{
    // On the middle of the neck's back.
    Behind,

    // Upright behind the neck, its pad showing over the upper edge.
    OverTheTop
};

// How the fretting hand comes to the neck.
struct TracedHold
{
    double time = 0.0;

    // Where the thumb is.
    float thumbFret = 1.f;
    ThumbPlace thumb = ThumbPlace::Behind;

    // 0: the palm is under the neck and the fingers climb it steeply. 1: the
    // hand is rolled towards the bridge, forearm and knuckles along the neck,
    // and the index finger reaches back.
    float alongNeck = 0.f;
};

struct TracedPick
{
    double time = 0.0;
    float string = 3.f;

    // 0 is the bridge pickup's edge, 1 the neck pickup's.
    float towardsNeck = 0.5f;

    // 0: the back of the hand is flat to the strings. 1: rolled open, the thumb
    // hangs down.
    float open = 0.f;
};

enum class PickGrip
{
    // Fingers rolled in, the hand turned as TracedPick::open has it.
    LooseFist,

    // The back of the hand up and in line with the forearm, the knuckles in a
    // row across the strings, the fingers half open.
    LevelHand
};

// The pick over the string that `picks` has at that time.
struct TracedStroke
{
    double time = 0.0;

    // Towards the high E.
    bool isDown = true;
};

struct GuitarTrace
{
    std::vector<TracedFrets> frets;
    std::vector<TracedHold> holds;
    std::vector<TracedPick> picks;
    PickGrip grip = PickGrip::LooseFist;

    // Metres. The small strokes across a string, on top of the path in `picks`.
    float stroke = 0.003f;

    // When they are. May be empty: then there is one on every sixteenth.
    std::vector<TracedStroke> strokes;

    // In the guitar's space, metres: from the fretting wrist towards where the
    // elbow points (by default by his side, behind the neck and below it), and
    // how far the palm is from where a hand is usually comfortable.
    Vec3 elbow {0.14f, -0.1f, -0.2f};
    Vec3 palmShift;

    // Seconds before and after over which the palm's place is evened out: more
    // for a hand that stays while its fingers reach.
    float palmSteadiness = 0.045f;
};

// -1 to 1 through the trace's own strokes, 0 over the string and at rest. Below 0
// is towards the high E.
float tracedStroke(const GuitarTrace& trace, double time);

// Where a fingertip is asked to be, in the guitar's space.
struct TracedTouch
{
    // On the string, or above it.
    Vec3 point;

    // Out of the fingerboard.
    Vec3 normal;

    // 1 holds the string down.
    float press = 0.f;
};

// `finger` 0 is the index finger, 3 the little one.
TracedTouch tracedTouch(const GuitarTrace& trace,
                        const Props::GuitarParts& guitar,
                        double time,
                        std::size_t finger);

// The pick's tip in the guitar's space, `stroke` -1 to 1 of the way through a
// stroke of the trace's size.
Vec3 tracedPickTip(const GuitarTrace& trace,
                   const Props::GuitarParts& guitar,
                   double time,
                   float stroke = 0.f);

// Puts the left hand on the neck.
void fretTraced(const Characters::FigureParts& player,
                Characters::FigurePose& pose,
                const Props::GuitarParts& guitar,
                const TRS& guitarPlace,
                const GuitarTrace& trace,
                double time);

// Puts the right hand to the strings, the pick in the trace's grip, and gives the pick's frame there in the stage's space, as pickInHand() has it.
TRS pickTraced(const Characters::FigureParts& player,
               Characters::FigurePose& pose,
               const Props::GuitarParts& guitar,
               const TRS& guitarPlace,
               const GuitarTrace& trace,
               double time,
               float stroke);
} // namespace Avenger::Performance
