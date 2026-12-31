#include "Film/Core/Take.h"
#include "Film/Performance/Keys.h"
#include "Film/Stages/JordanStudioCast.h"

// Shots 063 and 065: left profile, with the dark monitor and the stacked
// keyboards under their lamp on the left.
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
    return {.eye = keys + Vec3 {0.484f, 0.385f, 1.75f},
            .target = keys + Vec3 {0.029f, 0.198f, 0.228f},
            .roll = -3.f,
            .fieldOfView = 24.4f};
}

// Fast runs, standing towards the bass end, near the camera: a small smile in 063, leaning in with
// an open mouth in 065.
void playJordan(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();

    auto how = KeysPlaying {};
    how.left = {.keys = {5.f, 10.f}, .part = KeysPart::Runs};
    how.right = {.keys = {17.f, 23.f}, .part = KeysPart::Runs};
    how.posture = KeysPosture::Standing;
    how.bend = 0.f;
    how.headbang = 0.35f;
    how.bodyMoments = {
        {.from = 79.4, .to = 82.3, .face = Expression::Smile},
        {.from = 83.0, .to = 84.7, .face = Expression::OpenVowel, .bend = -2.f}};

    auto jordan = playKeys(stage.jordanFigure,
                           stage.workstation,
                           workstationPlace(stage),
                           jordanStanding(stage, {.shift = {0.02f, -0.1f, 0.35f}, .turn = 12.f, .lean = 18.f}),
                           filmTime,
                           how,
                           pose);
    showJordan(pose, stage, jordan);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::WorkstationLeft);

    // Nearer and steeper than built, so that the keys keep their light and the
    // cupboards fall back.
    auto key = stage.lightsOf(JordanStudioLights::WorkstationLeft).key;
    auto lamp = workstationKeys() + Vec3 {-0.78f, 1.18f, 1.25f};
    pose.place(key, at(lamp, aimAt(lamp, workstationKeys() + Vec3 {0.32f, -0.02f, 0.15f})));
    pose.scaleLight(stage.lightsOf(JordanStudioLights::WorkstationLeft).group, 2.5f);
    pose.scaleLight(key, 0.6f);

    // The rack's lamp is in this set as well: the corner is a bright pool.
    // In the film the tablet's long side lies across the keyboard.
    pose.turn(stage.workstation.tablet, turnY(90.f));

    playJordan(filmTime, pose);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.05f;
    look.grade.contrast = 1.15f;
    look.grade.lift = {0.008f, 0.008f, 0.01f};
    look.grade.saturation = 0.92f;
    look.vignette = 0.15f;
    look.grain = 0.015f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/profile-monitor", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
