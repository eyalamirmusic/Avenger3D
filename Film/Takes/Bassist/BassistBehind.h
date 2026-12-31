#pragma once

#include "Film/Performance/Bass.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Bassist/BassShot.h"

// The bassist in the shots that show more of him than of the instrument. He
// comes to a bass that was fitted to the footage, on a seat that is outside the
// picture and as high as his thigh needs it, or on his feet.
namespace Avenger
{
struct BassistBehind
{
    Performance::BassPosture posture = Performance::BassPosture::Seated;

    // Degrees he faces to the left of the bass's front, and bends: forwards, to
    // his left, and turning to his left.
    float turn = 8.f;
    float lean = 10.f;
    float leanLeft = 0.f;
    float twist = 0.f;

    // Metres that he sits towards the neck, from the bass's origin.
    float alongNeck = 0.07f;

    // How high the seat may come to be.
    float lowestSeat = 0.3f;
    float highestSeat = 0.7f;

    // And how much higher than that he sits, in metres: the bass is then lower
    // in his lap than on the thigh.
    float raised = 0.f;

    // Of the floor under someone who stands. Below 0 makes up for a man in the
    // footage who is shorter than ours, when his feet are outside the picture.
    float floorHeight = 0.f;

    // Degrees the head is turned besides looking at his hand: down, and to his
    // left.
    float headDown = 0.f;
    float headLeft = 0.f;

    // The take's own, from strapBehind(). None leaves the bass without one.
    const FittedBassStrap* strap = nullptr;
    Wearing wearing {};
    Performance::BassPlaying playing;
};

// A strap laid over him as he is at that time. For an object at namespace scope
// in the take's file, made from what playBehindBass() is given.
FittedBassStrap strapBehind(const BassShot& shot,
                            BassistBehind how,
                            Props::BassStrapStyle style,
                            double filmTime);

// Call it after the bass is placed. Hides the bench, which he does not use, and
// gives how he came to be.
Characters::FigurePose playBehindBass(StagePose& pose, double filmTime, const BassistBehind& how);

// Shows him dressed; for a pose that comes from elsewhere.
void showBassist(StagePose& pose, Characters::FigurePose& player, const Wearing& wearing);
} // namespace Avenger
