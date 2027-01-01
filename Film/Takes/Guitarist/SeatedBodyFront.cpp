#include "Film/Takes/Guitarist/SeatedBodyFrontPhrase.h"

// Shot 094: chest to lap from the front, the whole guitar body and both hands,
// the flight case beside him.
namespace Avenger
{
namespace
{
using SeatedBodyFront::seated;

CameraPose camera(double)
{
    return SeatedBodyFront::shot.camera(seated().guitar.translation);
}

// Fast picking without a rest, the left hand above the twelfth fret.
void blocking(double filmTime, StagePose& pose)
{
    dressSofaBesideShorts(pose);
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::SingleNotes,
                         .energy = 0.6f},
                .rock = 0.4f,
                .trace = &SeatedBodyFront::trace()},
               "emblem-shorts");
    hideStrap(pose);
    openCupboardSide(pose);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/seated-body-front", controlRoomStageId, blocking, camera, sofaGuitarLook(1.f, 0.68f))
} // namespace Avenger
