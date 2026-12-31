#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// Shots 001 and 002: the app's start screen fills the frame, and a finger starts
// and stops a recording and then drags the sample's end. The film's first picture.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

// "stop" shows between these.
constexpr auto recordingStarts = 5.24;
constexpr auto recordingStops = 8.26;

CameraPose camera(double)
{
    // Fitted to seventeen of the screen's buttons and lines in shot 001.
    return tabletCamera(jordanStudioStage().placeOf(JordanTabletPlace::DarkTable),
                        {.eye = {0.0349f, 0.2933f, -0.0876f}, .aim = {0.0019f, -0.0109f}, .roll = 156.59f},
                        29.f);
}

bool isRecording(double filmTime)
{
    return filmTime >= recordingStarts && filmTime < recordingStops;
}

void showApp(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    if (isRecording(filmTime))
    {
        showTabletScreen(pose, stage, IPadScreen::Recording);
        showLiveWaveform(pose, stage.tablet, filmTime);
        pose.lightingCue(1);
        return;
    }

    showTabletScreen(pose, stage, IPadScreen::Start);
    pose.lightingCue(filmTime < recordingStarts ? 0 : 2);

    // The marker as the finger drags it, in shares of the waveform's box.
    static const auto dragged = std::vector<LevelKey> {
        {9.4, 1.f}, {9.8, 0.91f}, {10.2, 0.72f}, {10.6, 0.47f}, {11.f, 0.29f}};

    if (filmTime >= recordingStops)
        showSampleEnd(pose, stage.tablet, levelAt(dragged, filmTime));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Tablet);
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Tablet).group, 2.5f);

    // The footage's skin is olive here.
    pose.setLightColour(stage.lightsOf(JordanStudioLights::Tablet).group, {0.7f, 0.98f, 0.74f});
    placeTablet(pose, stage, JordanTabletPlace::DarkTable);
    showApp(filmTime, pose, stage);

    // One bare hand from the lower left: the forefinger on the button, the others
    // curled, and later only its tip on the marker.
    auto how = Performance::tabletPassage(Performance::TabletPassage::StartScreen);
    how.screen = isRecording(filmTime) ? IPadScreen::Recording : IPadScreen::Start;

    // The other hand waits well outside the picture, not over the glass.
    how.right.away = Vec3 {0.22f, 0.03f, 0.3f};
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure,
                                       stage.tablet,
                                       stage.placeOf(JordanTabletPlace::DarkTable),
                                       jordanHandsOnly(stage),
                                       filmTime,
                                       how,
                                       pose));
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.3f;
    look.bloom = 0.08f;
    look.grain = 0.012f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("ipad/start-screen", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
