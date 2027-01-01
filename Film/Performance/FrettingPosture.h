#pragma once

#include "Film/Characters/HandPose.h"
#include "Film/Performance/TracedGuitar.h"

#include <array>

// How a relaxed hand holds itself on a neck. Fingers that press are on their
// strings; the others go along with them, side by side, curled and just over the
// strings. The hand moves and turns a little so that nobody has to stretch.
namespace Avenger::Performance
{
struct FrettingPosture
{
    // In the guitar's space.
    TRS wrist;
    Characters::HandPose pose;
};

// The balance between the touches, the wrist's usual place and comfort. Touches
// go from the index to the little finger; the thumb stays as it is in
// readyToFret(), but `thumb` stays within its reach. It depends on nothing else;
// from one moment to the next it can change its mind, so average it over time.
FrettingPosture frettingPosture(const Characters::HandSkeleton& skeleton,
                                const Props::Fretboard& neck,
                                const std::array<TracedTouch, 4>& touches,
                                const Vec3& thumb,
                                const TRS& usualWrist);

// The hand on the neck before any finger looks for its string.
Characters::HandPose readyToFret();

// How far a finger goes into the neck, in metres, the wrist given in the guitar's
// space.
float depthInNeck(const Props::Fretboard& neck,
                  const Characters::HandSkeleton& skeleton,
                  const Characters::HandPose& pose,
                  Characters::Finger finger,
                  const TRS& wrist);
} // namespace Avenger::Performance
