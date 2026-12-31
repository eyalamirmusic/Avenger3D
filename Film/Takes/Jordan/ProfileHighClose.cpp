#include "Film/Core/Take.h"
#include "Film/Performance/Keys.h"
#include "Film/Stages/JordanStudioCast.h"

// Shots 087, 092 and 093: from above the bass end and in front of him, the
// keyboard running from the upper left to the bottom of the picture.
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
    return {.eye = keys + Vec3 {-0.176f, 0.442f, 0.61f},
            .target = keys + Vec3 {0.32f, 0.04f, -0.093f},
            .roll = -5.8f,
            .fieldOfView = 35.7f};
}

// Bent low over the keys, the left hand at the picture's bottom and the right in
// the middle. Smiling in 087; the head drops in 092 and shakes in 093.
void playJordan(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();

    auto how = KeysPlaying {};
    how.left = {.keys = {15.f, 20.f}};
    how.right = {.keys = {30.f, 35.f}};
    how.posture = KeysPosture::Standing;
    how.bend = 0.f;
    how.headbang = 0.5f;
    how.density = 1.3f;
    how.bodyMoments = {{.from = 107.5, .to = 110.4, .face = Expression::Smile},
                       {.from = 116.8, .to = 119.4, .bend = 4.f},
                       {.from = 118.4, .to = 119.4, .shake = 0.8f}};

    auto jordan = playKeys(stage.jordanFigure,
                           stage.workstation,
                           workstationPlace(stage),
                           jordanStanding(stage, {.shift = {0.07f, -0.15f, -0.02f}, .turn = 10.f, .lean = 28.f}),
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
    // room behind falls to black.
    auto key = stage.lightsOf(JordanStudioLights::WorkstationRight).key;
    auto lamp = workstationKeys() + Vec3 {0.97f, 1.28f, 1.1f};
    pose.place(key, at(lamp, aimAt(lamp, workstationKeys() + Vec3 {0.05f, -0.1f, 0.25f})));
    pose.scaleLight(stage.lightsOf(JordanStudioLights::WorkstationRight).group, 1.6f);
    pose.scaleLight(key, 0.42f);

    // In the film it covers the display, its long side across the keyboard.
    pose.hide(stage.workstation.display);
    pose.shift(stage.workstation.tablet, {0.25f, 0.012f, 0.f});
    pose.turn(stage.workstation.tablet, turnX(9.f) * turnY(90.f));

    playJordan(filmTime, pose);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.2f;
    look.grade.contrast = 1.12f;
    look.grade.lift = {0.01f, 0.01f, 0.012f};
    look.grade.saturation = 0.95f;
    look.vignette = 0.2f;
    look.grain = 0.015f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/profile-high-close", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
