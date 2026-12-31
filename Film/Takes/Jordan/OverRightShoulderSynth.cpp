#include "Film/Core/Take.h"
#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"

#include <algorithm>

// Shot 074: over his right shoulder onto the tablet, which lies on the lower
// keyboard below the analogue synthesiser.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

// The camera drifts by a few centimetres of picture until the shot's end.
float drift(double filmTime)
{
    constexpr auto start = 94.92;
    constexpr auto end = 98.06;
    auto x = static_cast<float>(std::clamp((filmTime - start) / (end - start), 0.0, 1.0));
    return x * x * (3.f - 2.f * x);
}

CameraPose camera(double filmTime)
{
    // Fitted at 97.1 s, when he has left the tablet clear.
    auto station = jordanStudioStage().set.synth.position;
    auto moved = Vec3 {-0.052f, 0.021f, -0.017f} * (drift(filmTime) - drift(97.1));
    return {.eye = station + Vec3 {0.524f, 1.689f, -0.494f},
            .target = station + Vec3 {-0.168f, 0.56f, 0.211f} + moved,
            .roll = 22.f,
            .fieldOfView = 35.1f,
            .handheld = 0.3f};
}

// At the synthesiser, head and back in the picture's left third. His right hand taps
// and slides on the tablet; from 96.7 s he pulls away backwards, to the picture's left.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    auto x = static_cast<float>(std::clamp((filmTime - 96.7) / 0.45, 0.0, 1.0));
    auto away = x * x * (3.f - 2.f * x);
    auto jordan = jordanAtSynth(stage, {.shift = Vec3 {0.135f, 0.13f, -0.13f} + Vec3 {0.09f, 0.02f, 0.07f} * away});

    const auto& tablet = stage.placeOf(JordanTabletPlace::SynthKeys);
    const auto& how = Performance::tabletPassage(Performance::TabletPassage::Synth);
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure, stage.tablet, tablet, jordan, filmTime, how, pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Synth);

    // Higher and further round than built, so that his head does not shade the right
    // shoulder, and strong enough to make the brown shirt look tan.
    auto key = stage.lightsOf(JordanStudioLights::Synth).key;
    auto lamp = Vec3 {-0.45f, 2.5f, 0.95f};
    pose.place(key, at(lamp, aimAt(lamp, {-1.6f, 0.95f, 1.12f})));
    pose.scaleLight(key, 1.35f);
    placeTablet(pose, stage, JordanTabletPlace::SynthKeys);
    showTabletScreen(pose, stage, IPadScreen::LeadViolet);

    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.2f;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.85f;
    look.grade.lift = {0.012f, 0.012f, 0.013f};
    look.vignette = 0.2f;
    look.grain = 0.02f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/over-right-shoulder-synth", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
