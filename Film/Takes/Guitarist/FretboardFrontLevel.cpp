#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shot 115: a strip across the strings from the front, both hands at its ends.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 78.9f,
                                        .rise = 14.3f,
                                        .faceUp = 21.6f,
                                        .eye = {0.496f, 0.413f, -0.138f},
                                        .heading = -88.8f,
                                        .down = 32.1f,
                                        .roll = 2.1f,
                                        .fieldOfView = 40.f,
                                        .sunk = -0.04f};

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// Fast, the left hand going in and out at the picture's edge.
void blocking(double filmTime, StagePose& pose)
{
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::SingleNotes,
                         .fret = 2.f,
                         .wander = 1.5f,
                         .energy = 0.7f,
                         .fill = 1.f,
                         .change = 8},
                .rock = 0.3f},
               "emblem-long",
               0.03f);
}

Look look()
{
    // The guitar nearly black, the skin still bright.
    auto result = sofaGuitarLook(1.f, 0.65f);
    result.grade.contrast *= 1.2f;
    result.grade.tint = {0.97f, 1.f, 1.03f};
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/fretboard-front-level", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
