#include "Film/Core/Take.h"
#include "Film/Performance/Keys.h"
#include "Film/Stages/JordanStudioCast.h"

// Shots 124 and 129, the second a 1.94x zoom of the first: he kneels at the
// workstation, which is seen from its bass end on its tall stand.
namespace Avenger
{
namespace
{
// In the middle of the workstation, at the height of its white keys.
Vec3 workstationKeys()
{
    return jordanStudioStage().set.workstation.position
           + Vec3 {0.f, jordanWorkstationKeyHeight, 0.f};
}

CameraPose camera(double)
{
    auto keys = workstationKeys();
    return {.eye = keys + Vec3 {-0.192f, 0.028f, 2.033f},
            .target = keys + Vec3 {0.095f, -0.349f, 0.61f},
            .roll = 2.2f,
            .fieldOfView = 45.5f};
}

// Kneeling at the bass half of the keys, which are as high as his chin. He smiles
// and nods in shot 124, and concentrates in 129.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    using namespace Performance;

    auto how = KeysPlaying {.left = {.keys = {4.f, 8.f}, .part = KeysPart::Chords},
                            .right = {.keys = {14.f, 18.f}}};
    how.posture = KeysPosture::Kneeling;
    how.tapFoot = {};
    how.bend = 0.f;
    how.glances = 0.f;
    how.bodyMoments = {{.from = 160.5, .to = 162.9, .face = Characters::Expression::Smile}};

    showJordan(pose,
               stage,
               playKeys(stage.jordanFigure,
                        stage.workstation,
                        workstationPlace(stage),
                        jordanKneeling(stage, {.shift = {-0.11f, 0.04f, 0.f}}),
                        filmTime,
                        how,
                        pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::WorkstationLeft);

    // With more light on black edges than the other shots of this set.
    const auto& lights = stage.lightsOf(JordanStudioLights::WorkstationLeft);
    pose.scaleLight(lights.group, 1.6f);
    pose.scaleLight(lights.key, 1.35f);
    pose.setLightColour(lights.key, {1.f, 0.95f, 0.98f});

    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.22f;
    look.grade.contrast = 1.11f;
    look.grade.saturation = 0.74f;
    look.grade.lift = {0.07f, 0.064f, 0.06f};
    look.vignette = 0.1f;
    look.grain = 0.015f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/kneeling-profile", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
