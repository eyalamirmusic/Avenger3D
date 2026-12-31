#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shots 043 and 046: from above on head, guitar and knees, the sofa running
// down to the right with the doll, a drum head and the media player on it.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = 116.f,
                                        .rise = 20.1f,
                                        .faceUp = 30.7f,
                                        .eye = {0.099f, 0.785f, -0.426f},
                                        .heading = -50.f,
                                        .down = 55.f,
                                        .fieldOfView = 48.f,
                                        .forward = 24.f,
                                        .lean = 32.f};

const SeatedGuitarist& seated()
{
    static const auto player = sitOnSofaWithGuitar(shot);
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// Restrained picking, the left hand near the nut.
void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    dressSofa(pose, stage, SofaDressing::GuitarSession);

    // All of it closer to him than the stage has it (the sofa's +X is to the
    // piano), and the doll on its back beside him, its head at the backrest.
    pose.shift(stage.sofaDressings[static_cast<std::size_t>(SofaDressing::GuitarSession)],
               {-0.36f, sofaRise, -0.12f});
    pose.shift(stage.flightCase, {0.2f, 0.f, 0.f});
    placeDoll(pose, stage, DollPlace::Sofa);
    pose.place(stage.doll.root,
               at(sofaSeatOfGuitarist() + Vec3 {-0.08f, 0.08f, -0.31f},
                  turnY(50.f) * turnX(-62.f)));
    playOnSofa(filmTime,
               pose,
               seated(),
               {.part = {.style = Performance::GuitarStyle::Muted,
                         .fret = 3.f,
                         .wander = 2.f,
                         .energy = 0.6f,
                         .change = 8,
                         .variation = 3},
                .rock = 0.6f});
}

// Pale and soft, the leather dark grey.
Look look()
{
    auto look = sofaGuitarLook(1.3f, 0.72f);
    look.environmentIntensity *= 2.f;
    look.grade.contrast = 1.12f;
    look.grade.lift = {0.025f, 0.03f, 0.04f};
    look.grade.tint = {0.95f, 1.f, 1.07f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/seated-overhead", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
