#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shots 103 to 107: right over his bowed head and the red-brown guitar on the
// sofa, a fast line around the twelfth fret in cold white light.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 70.4f,
                                        .rise = 10.8f,
                                        .faceUp = 36.7f,
                                        .eye = {0.232f, 0.458f, -0.111f},
                                        .heading = -90.f,
                                        .down = 50.f,
                                        .fieldOfView = 42.f,
                                        .forward = 10.f,
                                        .lean = 38.f,
                                        .aside = 0.1f};

// Away from the cupboards, which would be in the picture's left corner, and
// deeper in the seat, so that leather and not the floor is under the guitar.
constexpr auto alongSofa = Vec3 {-0.12f, 0.f, -0.35f};

const SeatedGuitarist& seated()
{
    static const auto player =
        sitOnSofaWithGuitar(shot, sofaSeatOfGuitarist() + alongSofa);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

void blocking(double filmTime, StagePose& pose)
{
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::SingleNotes,
                         .fret = 8.5f,
                         .wander = 3.f,
                         .energy = 0.6f,
                         .fill = 1.f,
                         .change = 6},
                .look = Performance::GuitarLook::PickingHand,
                .bow = 8.f,
                .rock = 0.4f},
               "emblem-long",
               0.05f);
    openCupboardSide(pose);
    hideStrap(pose);
}

Look look()
{
    auto result = sofaGuitarLook(1.3f, 0.75f);
    result.environmentIntensity *= 2.8f;
    result.grade.contrast = 1.17f;
    result.grade.lift = {0.02f, 0.03f, 0.055f};
    result.grade.tint = {0.92f, 1.f, 1.09f};
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/bowed-high-front-cold", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
