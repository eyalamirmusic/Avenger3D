#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shots 097 to 102: down on the crown of his bowed head, the guitar and his
// knee, the sofa's front edge and the floor beside them.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 97.f,
                                        .rise = 10.5f,
                                        .faceUp = 34.5f,
                                        .eye = {0.43f, 0.67f, 0.245f},
                                        .heading = -124.f,
                                        .down = 38.f,
                                        .roll = 3.f,
                                        .fieldOfView = 46.f,
                                        .forward = -8.f,
                                        .lean = 30.f,
                                        .aside = 0.1f,
                                        .sunk = 0.f};

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot, sofaSeatInShorts());
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// A fast lead high on the neck, his face right over the horn.
void blocking(double filmTime, StagePose& pose)
{
    dressSofaBesideShorts(pose);
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::SingleNotes,
                         .fret = 16.f,
                         .wander = 3.f,
                         .energy = 0.6f,
                         .fill = 1.f,
                         .change = 8,
                         .variation = 1},
                .bow = 6.f,
                .rock = 0.4f},
               "emblem-shorts");
    hideStrap(pose);
    openCupboardSide(pose);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/seated-high-front", controlRoomStageId, blocking, camera, sofaGuitarLook(1.15f, 0.68f))
} // namespace Avenger
