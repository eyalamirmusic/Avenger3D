#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// Shots 107 to 110, one handheld move: on the low seat with the tablet on his lap,
// from his left front. A quick pan right at 136.7 s, then a push-in that speeds up
// from 139.2 s. The timeline shows these panels whole.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

// He is turned to the desk by half a right angle.
constexpr auto tabletOffset = TabletOffset {.shift = {0.333f, 0.064f, 0.116f}, .turn = {-5.2f, -48.9f, 8.7f}};

// Followed in the footage on the tablet's screen.
const std::vector<TabletViewKey>& move()
{
    static const auto keys = std::vector<TabletViewKey> {
        {136.30, {{-0.6041f, 0.7370f, -0.7151f}, {0.3175f, 0.4474f}, 1.93f}},
        {136.60, {{-0.6585f, 0.7451f, -0.7253f}, {0.1441f, 0.4873f}, -1.38f}},
        {136.75, {{-0.6712f, 0.7174f, -0.6793f}, {0.1632f, 0.4946f}, -0.99f}},
        {136.95, {{-0.6838f, 0.7256f, -0.6792f}, {0.1287f, 0.5596f}, -1.09f}},
        {137.40, {{-0.6655f, 0.7020f, -0.7144f}, {0.1319f, 0.5901f}, -1.60f}},
        {137.90, {{-0.6444f, 0.6827f, -0.7245f}, {0.1511f, 0.5814f}, -1.52f}},
        {138.40, {{-0.6431f, 0.6954f, -0.7046f}, {0.1613f, 0.5561f}, -1.42f}},
        {138.90, {{-0.6406f, 0.6674f, -0.6819f}, {0.1316f, 0.5234f}, -0.61f}},
        {139.30, {{-0.5945f, 0.6856f, -0.6205f}, {0.1445f, 0.4843f}, -1.06f}},
        {139.60, {{-0.5611f, 0.6520f, -0.5645f}, {0.1715f, 0.4549f}, -0.80f}},
        {139.80, {{-0.5323f, 0.6039f, -0.4900f}, {0.1557f, 0.3659f}, -0.04f}},
        {140.00, {{-0.4930f, 0.5619f, -0.4369f}, {0.0954f, 0.2732f}, -0.01f}},
        {140.12, {{-0.4765f, 0.5921f, -0.4578f}, {0.0356f, 0.2337f}, -1.96f}}};
    return keys;
}

TRS tabletPlace()
{
    return offsetTablet(jordanStudioStage(), JordanTabletPlace::SeatLap, tabletOffset);
}

CameraPose camera(double filmTime)
{
    return tabletCamera(tabletPlace(), tabletViewAt(move(), filmTime), 32.f);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Floor);

    // A pale lamp from behind him, which leaves the wall there dark, and enough
    // soft light from above to see his shirt by.
    const auto& lights = stage.lightsOf(JordanStudioLights::Floor);
    pose.scaleLight(lights.group, 0.7f);
    pose.scaleLight(lights.key, 3.f);
    pose.setLightColour(lights.key, {1.f, 0.88f, 0.84f});
    moveLamp(pose, lights.key, {1.f, 2.5f, 1.75f}, {1.35f, 0.6f, 0.8f});
    placeTablet(pose, stage, JordanTabletPlace::SeatLap);
    pose.place(stage.tablet.root, tabletPlace());
    showTabletCable(pose, stage);
    showTabletScreen(pose, stage, IPadScreen::LeadBlue, 16.f);

    // Bent over it, seen from his left front: the right hand plays, the left holds
    // the edge at the cable.
    auto seated = underTablet(stage, jordanOnLowSeat(stage, {.lean = 16.f}), tabletPlace());
    moveSeatUnder(pose, stage, seated);
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure,
                                       stage.tablet,
                                       tabletPlace(),
                                       seated,
                                       filmTime,
                                       Performance::tabletPassage(Performance::TabletPassage::LapSide),
                                       pose));
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.4f;
    look.environmentIntensity = 3.f;
    look.grade.contrast = 1.f;
    look.grade.saturation = 0.8f;
    look.grade.lift = {0.1f, 0.092f, 0.09f};
    look.vignette = 0.2f;
    look.grain = 0.025f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/ipad-lap-side-pushin", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
