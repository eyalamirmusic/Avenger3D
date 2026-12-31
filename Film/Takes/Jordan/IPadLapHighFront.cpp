#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// Shots 003, 005, 006 and 007: on the low seat with the tablet on his lap, from
// high in front. One camera position under three ids, which differ in how the
// camera is turned about its view, and a little in where it points.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

constexpr auto eye = Vec3 {-0.0124f, 0.9216f, -0.8743f};

constexpr auto tabletOffset = TabletOffset {.shift = {0.208f, 0.031f, 0.003f}, .turn = {-20.2f, -11.5f, 12.1f}};

CameraPose cameraTurned(const Vec2& aim, float roll)
{
    auto tablet = offsetTablet(jordanStudioStage(), JordanTabletPlace::SeatLap, tabletOffset);
    auto pose = tabletCamera(tablet, {.eye = eye, .aim = aim, .roll = roll}, 32.f);
    pose.handheld = 0.6f;
    return pose;
}

CameraPose level(double)
{
    auto pose = cameraTurned({0.0152f, 0.4093f}, -1.91f);
    pose.fieldOfView = 34.5f;
    return pose;
}

// The picture turned clockwise.
CameraPose clockwise(double)
{
    return cameraTurned({-0.0264f, 0.5502f}, -37.87f);
}

CameraPose counterClockwise(double)
{
    return cameraTurned({0.0678f, 0.5634f}, 30.21f);
}

// In short emphatic phrases, with the hands lifted between them.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    auto tablet = offsetTablet(stage, JordanTabletPlace::SeatLap, tabletOffset);
    auto jordan = underTablet(stage, jordanOnLowSeat(stage), tablet);

    // The cameras hang on the tablet, so his lap comes to its height.
    jordan.place.translation.y += tablet.translation.y - lapTablet(stage, jordan).translation.y;
    moveSeatUnder(pose, stage, jordan);

    // More upright than usual, and over to his left.
    Characters::leanTorso(jordan.body, -7.f, 15.f);

    auto how = Performance::tabletPassage(Performance::TabletPassage::LapFront);
    how.screen = IPadScreen::KeysBlue;
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure, stage.tablet, tablet, jordan, filmTime, how, pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Floor);

    // The lamp over the camera, warmer than the stage's, and so close to him that
    // the wall behind stays dark.
    const auto& lights = stage.lightsOf(JordanStudioLights::Floor);
    pose.scaleLight(lights.group, 0.55f);
    pose.scaleLight(lights.key, 0.85f);
    pose.setLightColour(lights.key, {1.f, 0.92f, 0.88f});
    moveLamp(pose, lights.key, {1.42f, 1.95f, 0.4f}, {1.28f, 0.75f, 1.05f});
    placeTablet(pose, stage, JordanTabletPlace::SeatLap);
    pose.place(stage.tablet.root, offsetTablet(stage, JordanTabletPlace::SeatLap, tabletOffset));
    showTabletScreen(pose, stage, IPadScreen::KeysBlue, 6.f);

    // Its own blue would dye his face and goatee.
    pose.setLightColour(stage.tabletSpill, {0.82f, 0.87f, 1.f});
    pose.scaleLight(stage.tabletSpill, 0.5f);
    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.4f;
    look.environmentIntensity = 3.f;
    look.grade.contrast = 1.02f;
    look.grade.saturation = 0.76f;
    look.grade.lift = {0.075f, 0.07f, 0.068f};
    look.vignette = 0.2f;
    look.grain = 0.025f;
    return look;
}

Look softCorners()
{
    auto turned = look();
    turned.vignette = 0.4f;
    return turned;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/ipad-lap-high-front-level", jordanStudioStageId, blocking, level, look())
AVENGER_TAKE_BLOCKED("jordan/ipad-lap-high-front-roll36cw", jordanStudioStageId, blocking, clockwise, softCorners())
AVENGER_TAKE_BLOCKED("jordan/ipad-lap-high-front-roll31ccw", jordanStudioStageId, blocking, counterClockwise, look())
} // namespace Avenger
