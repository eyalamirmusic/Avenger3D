#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// Shots 023, 028, 031 and 053: two hands on the app's wide touch keys, from above
// the player's lap. The timeline turns the picture in the last three.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

CameraPose camera(double)
{
    // Fitted to the buttons, the lines around the keys and their corners in 023.
    return tabletCamera(jordanStudioStage().placeOf(JordanTabletPlace::DarkTable),
                        {.eye = {-0.0628f, 0.3318f, -0.2891f}, .aim = {0.0055f, 0.0077f}, .roll = -174.06f},
                        24.f);
}

// The hands are paler in shots 023 and 031 than in 028 and 053.
float handLight(double filmTime)
{
    if (filmTime < 34.0)
        return 4.2f;

    return filmTime > 39.0 && filmTime < 45.0 ? 2.8f : 1.2f;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Tablet);
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Tablet).group, handLight(filmTime));

    // The footage's hands are nearly grey here.
    pose.setLightColour(stage.lightsOf(JordanStudioLights::Tablet).group, {0.5f, 0.9f, 1.5f});
    placeTablet(pose, stage, JordanTabletPlace::DarkTable);
    pose.hide(stage.tableKeyboard);
    showTabletScreen(pose, stage, IPadScreen::KeysBlue);

    // Both hands from the lower edge, a finger on each lit key.
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure,
                                       stage.tablet,
                                       stage.placeOf(JordanTabletPlace::DarkTable),
                                       jordanHandsOnly(stage),
                                       filmTime,
                                       Performance::tabletPassage(Performance::TabletPassage::TouchKeys),
                                       pose));
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.2f;
    look.grade.saturation = 0.86f;
    look.grade.tint = {0.89f, 0.99f, 1.07f};
    look.grade.lift = {0.03f, 0.03f, 0.045f};
    look.bloom = 0.06f;
    look.grain = 0.012f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("ipad/touch-keys-hands", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
