#include "Film/Core/Take.h"
#include "Film/Performance/Keys.h"
#include "Film/Stages/JordanStudioCast.h"

// Shots 013, 017, 018 and 020: left profile at the workstation, the monitor on
// the left, the shelves and the small window on the right.
namespace Avenger
{
namespace
{
using namespace Characters;
using namespace Performance;

// In the middle of the workstation, at the height of its white keys.
Vec3 workstationKeys()
{
    return jordanStudioStage().set.workstation.position
           + Vec3 {0.f, jordanWorkstationKeyHeight, 0.f};
}

CameraPose camera(double)
{
    auto keys = workstationKeys();
    return {.eye = keys + Vec3 {-0.271f, 0.507f, 1.625f},
            .target = keys + Vec3 {0.119f, 0.298f, 0.192f},
            .roll = -0.8f,
            .fieldOfView = 34.6f};
}

// Leaning in, one hand in the middle and one on the upper keys. He rocks with an open
// mouth in 018 and bows deeply at the end of 020.
void playJordan(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();

    auto how = KeysPlaying {};
    how.left = {.keys = {19.f, 24.f}};
    how.right = {.keys = {29.f, 35.f}};
    how.posture = KeysPosture::Standing;
    how.bend = 0.f;
    how.headbang = 0.35f;
    how.bodyMoments = {{.from = 25.4, .to = 26.7, .face = Expression::OpenVowel},
                       {.from = 28.2, .to = 29.2, .bend = 14.f}};

    auto jordan = playKeys(stage.jordanFigure,
                           stage.workstation,
                           workstationPlace(stage),
                           jordanStanding(stage, {.shift = {-0.02f, 0.05f, 0.2f}, .turn = 14.f, .lean = 10.f}),
                           filmTime,
                           how,
                           pose);
    showJordan(pose, stage, jordan);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::WorkstationRight);

    // Nearer and steeper than built, so that the keys keep their light and the
    // cupboards fall back.
    auto key = stage.lightsOf(JordanStudioLights::WorkstationRight).key;
    auto lamp = workstationKeys() + Vec3 {0.97f, 1.28f, 1.1f};
    pose.place(key, at(lamp, aimAt(lamp, workstationKeys() + Vec3 {0.12f, -0.02f, 0.15f})));
    pose.scaleLight(stage.lightsOf(JordanStudioLights::WorkstationRight).group, 1.8f);
    pose.scaleLight(key, 0.5f);

    // In the film it covers the display, its long side across the keyboard.
    pose.shift(stage.workstation.tablet, {0.3f, 0.012f, 0.f});
    pose.turn(stage.workstation.tablet, turnX(9.f) * turnY(90.f));

    playJordan(filmTime, pose);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.05f;
    look.grade.contrast = 1.15f;
    look.grade.lift = {0.008f, 0.008f, 0.01f};
    look.grade.saturation = 0.9f;
    look.vignette = 0.15f;
    look.grain = 0.015f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/profile-standing-wide", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
