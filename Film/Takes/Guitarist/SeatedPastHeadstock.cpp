#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shots 012, 013 and 019: past the headstock along the neck to the guitarist on
// the sofa, the cupboards behind him.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 107.f,
                                        .rise = 17.8f,
                                        .faceUp = 31.7f,
                                        .eye = {0.028f, 0.434f, -0.684f},
                                        .heading = -41.f,
                                        .down = 24.f,
                                        .fieldOfView = 54.f,
                                        .forward = 15.f,
                                        .lean = 31.f};

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// Low chord shapes in the first frets, small muted strokes.
void blocking(double filmTime, StagePose& pose)
{
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::Muted,
                         .fret = 3.f,
                         .wander = 2.f,
                         .energy = 0.6f,
                         .change = 8},
                .rock = 0.6f});
}

// White light, the leather dark grey.
Look look()
{
    auto look = sofaGuitarLook(1.12f, 0.72f);
    look.environmentIntensity *= 1.5f;
    look.grade.contrast = 1.12f;
    look.grade.lift = {0.035f, 0.04f, 0.045f};
    look.grade.tint = {0.95f, 1.f, 1.07f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/seated-past-headstock", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
