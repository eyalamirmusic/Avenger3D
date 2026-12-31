#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shots 095 and 096: close on the upper frets from the neck's side, the picking
// hand behind them.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 112.f,
                                        .rise = 14.1f,
                                        .faceUp = 27.8f,
                                        .eye = {0.077f, 0.244f, -0.344f},
                                        .heading = -41.f,
                                        .down = 20.f,
                                        .fieldOfView = 54.f,
                                        .lean = 20.f};

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// A very fast lead from the twelfth fret up to the highest.
void blocking(double filmTime, StagePose& pose)
{
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::SingleNotes,
                         .fret = 13.f,
                         .wander = 3.f,
                         .energy = 0.6f,
                         .fill = 1.f,
                         .change = 8},
                .rock = 0.4f,
                .slant = 34.f});
}

// Darker and colder than the wider views.
Look look()
{
    auto result = sofaGuitarLook(0.9f, 0.6f);
    result.grade.contrast *= 1.03f;
    result.grade.tint = {0.95f, 1.f, 1.05f};
    result.vignette = 0.2f;
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/fretboard-close-neck-side", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
