#include "Film/Core/Take.h"
#include "Film/Performance/Keys.h"
#include "Film/Stages/JordanStudioCast.h"

// Shots 047, 048, 051 and 053: closer left profile, the open cupboard behind
// his face and the bust on the shelf unit behind his back.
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
    return {.eye = keys + Vec3 {0.567f, 0.468f, 1.201f},
            .target = keys + Vec3 {0.209f, 0.33f, -0.249f},
            .roll = -4.8f,
            .fieldOfView = 37.6f};
}

// Relaxed, both hands in the middle of the keyboard. He rocks back and grins
// halfway through 048, and looks into the lens in 053, still playing.
void playJordan(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();

    auto how = KeysPlaying {};
    how.left = {.keys = {20.f, 25.f}};
    how.right = {.keys = {28.f, 33.f}};
    how.posture = KeysPosture::Standing;
    how.bend = 0.f;
    how.bodyMoments = {
        {.from = 60.0, .to = 61.8, .face = Expression::Smile, .bend = -4.f},
        {.from = 66.9, .to = 68.5, .look = camera(filmTime).eye, .chest = 0.1f}};

    auto jordan = playKeys(stage.jordanFigure,
                           stage.workstation,
                           workstationPlace(stage),
                           jordanStanding(stage, {.shift = {0.05f, 0.07f, 0.08f}, .turn = 14.f, .lean = 3.f}),
                           filmTime,
                           how,
                           pose);
    showJordan(pose, stage, jordan);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::WorkstationLeft);
    openCupboard(pose, stage, 105.f);

    // Nearer and steeper than built, so that the keys keep their light and the
    // cupboards fall back.
    auto key = stage.lightsOf(JordanStudioLights::WorkstationLeft).key;
    auto lamp = workstationKeys() + Vec3 {-0.78f, 1.18f, 1.25f};
    pose.place(key, at(lamp, aimAt(lamp, workstationKeys() + Vec3 {0.32f, -0.02f, 0.15f})));
    pose.scaleLight(stage.lightsOf(JordanStudioLights::WorkstationLeft).group, 1.8f);
    pose.scaleLight(key, 0.6f);

    // In the film its long side lies across the keyboard, beside the display.
    pose.shift(stage.workstation.tablet, {0.12f, 0.012f, 0.f});
    pose.turn(stage.workstation.tablet, turnY(90.f));

    playJordan(filmTime, pose);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.05f;
    look.grade.contrast = 1.15f;
    look.grade.lift = {0.008f, 0.008f, 0.01f};
    look.grade.saturation = 0.82f;
    look.vignette = 0.15f;
    look.grain = 0.015f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/profile-shelves", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
