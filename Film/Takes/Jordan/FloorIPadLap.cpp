#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// Shots 120 and 121: cross-legged on the carpet with the tablet on his lap, from
// in front, standing.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

// Turned about the vertical, which brings the red cloth to the upper left.
constexpr auto tabletOffset = TabletOffset {.turn = {0.f, -19.4f, 4.8f}};

CameraPose camera(double)
{
    auto pose = tabletCamera(offsetTablet(jordanStudioStage(), JordanTabletPlace::CarpetLap, tabletOffset),
                             {.eye = {0.5494f, 0.8811f, -0.8842f}, .aim = {-0.2245f, 0.5299f}, .roll = 7.61f},
                             32.f);
    pose.handheld = 0.6f;
    return pose;
}

// His hands are off the keys at first, then both play; from 156.12 s the right
// one plays alone, the left lifted.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    auto tablet = offsetTablet(stage, JordanTabletPlace::CarpetLap, tabletOffset);
    auto jordan = underTablet(stage, jordanOnCarpet(stage), tablet);

    // The camera hangs on the tablet, so his lap comes to its height.
    jordan.place.translation.y += tablet.translation.y - lapTablet(stage, jordan).translation.y;

    // Sitting back, and turned a little to picture right.
    Characters::leanTorso(jordan.body, -11.f, 1.f, 15.f);

    // The footage has his right hand on the keys to the end.
    auto how = Performance::tabletPassage(Performance::TabletPassage::Floor);
    std::erase_if(how.moments,
                  [](const auto& moment) { return moment.role == Performance::TabletRole::Holds; });
    how.screen = IPadScreen::KeysBlue;
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure, stage.tablet, tablet, jordan, filmTime, how, pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Floor);

    // Here the lamp over the carpet is the one that counts.
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Floor).group, 2.2f);
    placeTablet(pose, stage, JordanTabletPlace::CarpetLap);
    pose.place(stage.tablet.root, offsetTablet(stage, JordanTabletPlace::CarpetLap, tabletOffset));
    showTabletScreen(pose, stage, IPadScreen::KeysBlue, 5.f);
    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.45f;
    look.environmentIntensity = 4.f;
    look.grade.contrast = 1.04f;
    look.grade.saturation = 0.74f;
    look.grade.tint = {1.f, 0.96f, 0.99f};
    look.grade.lift = {0.09f, 0.08f, 0.075f};
    look.grain = 0.03f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/floor-ipad-lap", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
