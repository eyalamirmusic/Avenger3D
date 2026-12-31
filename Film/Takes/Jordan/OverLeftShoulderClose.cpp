#include "Film/Core/Take.h"
#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"

#include <algorithm>

// Shots 076 and 077: from above his left shoulder onto the tablet, which lies
// on the black keyboard beside the desk.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

CameraPose camera(double)
{
    auto tablet = jordanStudioStage().placeOf(JordanTabletPlace::DeskKeys).translation;
    return {.eye = tablet + Vec3 {-0.038f, 0.772f, -0.495f},
            .target = tablet + Vec3 {-0.196f, 0.182f, 0.233f},
            .roll = -40.5f,
            .fieldOfView = 34.f,
            .handheld = 0.3f};
}

// Bent over the desk, his head at the picture's top and his shoulder in its lower
// right. Both hands tap quickly; from 101.35 s they leave the tablet and his head
// swings to the picture's left.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    auto x = static_cast<float>(std::clamp((filmTime - 101.35) / 0.25, 0.0, 1.0));
    auto swing = x * x * (3.f - 2.f * x);
    auto jordan = jordanAtDesk(stage, {.shift = Vec3 {-0.08f, 0.285f, -0.37f} + Vec3 {0.06f, 0.02f, -0.02f} * swing});
    moveSeatUnder(pose, stage, jordan);

    const auto& tablet = stage.placeOf(JordanTabletPlace::DeskKeys);
    const auto& how = Performance::tabletPassage(Performance::TabletPassage::Desk);
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure, stage.tablet, tablet, jordan, filmTime, how, pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Desk);

    // The end card's lamp, before it turns dull and orange, and on the camera's side
    // of him: his ear, neck and shoulder are lit.
    auto key = stage.lightsOf(JordanStudioLights::Desk).key;
    auto lamp = Vec3 {1.5f, 2.1f, -0.1f};
    pose.place(key, at(lamp, aimAt(lamp, {1.62f, 0.85f, 0.95f})));
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Desk).group, 2.f);
    pose.scaleLight(key, 1.9f);
    pose.setLightColour(key, {1.f, 0.88f, 0.92f});

    placeTablet(pose, stage, JordanTabletPlace::DeskKeys);
    showTabletCable(pose, stage);
    showTabletScreen(pose, stage, IPadScreen::LeadViolet);

    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.7f;
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.85f;
    look.grade.lift = {0.05f, 0.046f, 0.044f};
    look.vignette = 0.15f;
    look.grain = 0.02f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/over-left-shoulder-close", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
