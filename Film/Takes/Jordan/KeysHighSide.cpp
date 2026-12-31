#include "Film/Core/Take.h"
#include "Film/Performance/Keys.h"
#include "Film/Stages/JordanStudioCast.h"

#include <algorithm>

// Shot 120: from high above the bass end, along the keyboard, which stands
// upright in the picture. The hand-held camera starts on his head and swings
// left to the control panel.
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

// 1 before the swing, 0 once it has settled.
float beforeSwing(double filmTime)
{
    constexpr auto start = 154.1;
    constexpr auto end = 154.8;
    auto x = static_cast<float>(std::clamp((filmTime - start) / (end - start), 0.0, 1.0));
    return 1.f - x * x * (3.f - 2.f * x);
}

CameraPose camera(double filmTime)
{
    auto keys = workstationKeys();
    auto swing = Vec3 {0.109f, 0.057f, -0.008f} * beforeSwing(filmTime);
    return {.eye = keys + Vec3 {0.209f, 0.83f, 1.179f},
            .target = keys + Vec3 {0.143f, 0.309f, 0.328f} + swing,
            .roll = 0.9f,
            .fieldOfView = 21.1f,
            .handheld = 0.8f};
}

// Bent low over the keys from the picture's right, with glasses, which he wears in
// this take alone. Fast runs, the left hand at the bottom of the picture and the right
// halfway up; his mouth is open until the camera swings.
void playJordan(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();

    auto how = KeysPlaying {};
    how.left = {.keys = {11.f, 16.f}, .part = KeysPart::Runs};
    how.right = {.keys = {22.f, 27.f}, .part = KeysPart::Runs};
    how.posture = KeysPosture::Standing;
    how.bend = 0.f;
    how.headbang = 0.4f;
    how.glances = 0.f;

    // Bent as low as this, he looks along the keyboard and not at his chest.
    how.headBow = -12.f;
    how.bodyMoments = {{.from = 153.3, .to = 154.4, .face = Expression::OpenVowel},
                       {.from = 154.9, .to = 155.9, .bend = -7.f}};

    auto jordan = playKeys(stage.jordanFigure,
                           stage.workstation,
                           workstationPlace(stage),
                           jordanStanding(stage,
                                          {.shift = {0.2f, -0.215f, -0.02f},
                                           .turn = -12.f,
                                           .lean = 45.f,
                                           .head = JordanHead::HeadphonesAndGlasses}),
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
    auto lamp = workstationKeys() + Vec3 {0.6f, 1.35f, 0.6f};
    pose.place(key, at(lamp, aimAt(lamp, workstationKeys() + Vec3 {0.08f, -0.15f, 0.2f})));
    pose.scaleLight(stage.lightsOf(JordanStudioLights::WorkstationRight).group, 0.6f);
    pose.scaleLight(key, 0.46f);
    pose.setLightColour(key, {1.f, 0.83f, 0.87f});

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
    look.grade.lift = {0.036f, 0.03f, 0.03f};
    look.grade.saturation = 0.95f;
    look.vignette = 0.15f;
    look.grain = 0.015f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/keys-high-side", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
