#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shot 094: chest to lap from the front, the whole guitar body and both hands,
// the flight case beside him.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 91.f,
                                        .rise = 20.3f,
                                        .faceUp = 35.4f,
                                        .eye = {0.284f, 0.252f, 0.222f},
                                        .heading = -116.f,
                                        .down = 17.f,
                                        .roll = 2.f,
                                        .fieldOfView = 46.f,
                                        .forward = -4.f,
                                        .lean = 20.f,
                                        .aside = 0.15f,
                                        .sunk = 0.04f};

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot, sofaSeatInShorts());
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// Fast picking without a rest, the left hand above the twelfth fret.
void blocking(double filmTime, StagePose& pose)
{
    dressSofaBesideShorts(pose);
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::SingleNotes,
                         .fret = 15.f,
                         .wander = 3.f,
                         .energy = 0.6f,
                         .fill = 1.f,
                         .change = 8},
                .rock = 0.4f},
               "emblem-shorts");
    hideStrap(pose);
    openCupboardSide(pose);
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/seated-body-front", controlRoomStageId, blocking, camera, sofaGuitarLook(1.f, 0.68f))
} // namespace Avenger
