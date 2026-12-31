#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// Shots 111 to 116, one handheld clip: from above and behind him down past his
// head to the tablet, then close on its keys. The timeline turns the picture in 112
// and 113.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

constexpr auto tabletOffset = TabletOffset {.shift = {0.35f, 0.005f, 0.309f}, .turn = {-1.6f, -52.1f, 1.5f}};

// Followed in the footage on the app's buttons and keys. At 144.96 s the camera
// dips to a raking view for a moment.
const std::vector<TabletViewKey>& move()
{
    static const auto keys = std::vector<TabletViewKey> {
        {140.12, {{-0.5253f, 0.5565f, -0.4371f}, {0.1076f, 0.1844f}, -177.10f}},
        {140.50, {{-0.4036f, 0.4346f, -0.3364f}, {-0.0279f, 0.0387f}, -177.48f}},
        {140.90, {{-0.3496f, 0.3353f, -0.2404f}, {-0.0482f, 0.0161f}, -173.79f}},
        {141.30, {{-0.2776f, 0.2770f, -0.1892f}, {-0.0477f, 0.0160f}, -171.20f}},
        {141.70, {{-0.2266f, 0.2277f, -0.1665f}, {-0.0593f, 0.0029f}, -172.59f}},
        {142.10, {{-0.1935f, 0.2185f, -0.1514f}, {-0.0465f, 0.0073f}, -173.25f}},
        {142.50, {{-0.1713f, 0.2184f, -0.1519f}, {-0.0257f, 0.0094f}, -174.72f}},
        {142.90, {{-0.1723f, 0.2235f, -0.1574f}, {-0.0153f, 0.0205f}, -175.02f}},
        {143.30, {{-0.1690f, 0.2253f, -0.1661f}, {-0.0015f, 0.0215f}, -174.89f}},
        {143.70, {{-0.1481f, 0.2085f, -0.1611f}, {-0.0016f, 0.0077f}, -174.58f}},
        {144.10, {{-0.1311f, 0.1860f, -0.1483f}, {-0.0128f, 0.0008f}, -175.69f}},
        {144.50, {{-0.1200f, 0.1887f, -0.1307f}, {-0.0121f, 0.0190f}, -177.92f}},
        {144.70, {{-0.1175f, 0.1794f, -0.1453f}, {-0.0020f, 0.0292f}, -179.13f}},
        {144.84, {{-0.1390f, 0.1640f, -0.1483f}, {0.0027f, 0.0354f}, -174.30f}},
        {144.96, {{-0.1740f, 0.1027f, -0.1604f}, {-0.0130f, 0.0205f}, -165.66f}},
        {145.08, {{-0.1456f, 0.1570f, -0.1557f}, {-0.0105f, 0.0240f}, -171.89f}},
        {145.20, {{-0.1107f, 0.2145f, -0.1255f}, {-0.0104f, 0.0222f}, -178.98f}},
        {145.36, {{-0.1235f, 0.2077f, -0.1389f}, {-0.0209f, 0.0244f}, -181.09f}},
        {145.60, {{-0.1447f, 0.2154f, -0.1530f}, {-0.0347f, 0.0252f}, -180.12f}},
        {146.00, {{-0.1495f, 0.2002f, -0.1593f}, {-0.0243f, 0.0179f}, -176.55f}},
        {146.40, {{-0.1452f, 0.2029f, -0.1597f}, {-0.0133f, 0.0242f}, -177.03f}},
        {146.70, {{-0.1715f, 0.1585f, -0.1618f}, {-0.0077f, 0.0271f}, -169.78f}},
        {147.00, {{-0.1225f, 0.2162f, -0.1436f}, {-0.0103f, 0.0331f}, -180.66f}},
        {147.40, {{-0.1446f, 0.2151f, -0.1598f}, {-0.0139f, 0.0433f}, -181.17f}},
        {147.80, {{-0.1551f, 0.2083f, -0.1723f}, {-0.0191f, 0.0288f}, -178.46f}},
        {148.00, {{-0.1385f, 0.2115f, -0.1805f}, {-0.0171f, 0.0122f}, -179.75f}},
        {148.20, {{-0.1213f, 0.2117f, -0.1743f}, {-0.0242f, -0.0055f}, -183.24f}},
        {148.40, {{-0.1164f, 0.1726f, -0.1607f}, {-0.0365f, -0.0128f}, -182.00f}},
        {148.60, {{-0.1171f, 0.1706f, -0.1288f}, {-0.0509f, -0.0231f}, -178.94f}},
        {148.80, {{-0.1201f, 0.1351f, -0.1406f}, {-0.0575f, -0.0475f}, -176.08f}},
        {149.08, {{-0.0969f, 0.1171f, -0.1202f}, {-0.0373f, -0.0420f}, -173.14f}}};
    return keys;
}

TRS tabletPlace()
{
    return offsetTablet(jordanStudioStage(), JordanTabletPlace::SeatLap, tabletOffset);
}

CameraPose camera(double filmTime)
{
    auto pose = tabletCamera(tabletPlace(), tabletViewAt(move(), filmTime), 29.f);
    pose.nearPlane = 0.02f;
    return pose;
}

void blocking(double filmTime, StagePose& pose)
{
    // The camera's exposure falls as the screen fills its picture.
    static const auto gain = std::vector<LevelKey> {{141.55, 1.f}, {141.8, 0.f}};
    auto open = levelAt(gain, filmTime);

    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Tablet);
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Tablet).key, 0.08f + 2.2f * open);
    pose.setLightColour(stage.lightsOf(JordanStudioLights::Tablet).key, {1.f, 0.92f, 0.98f});
    placeTablet(pose, stage, JordanTabletPlace::SeatLap);
    pose.place(stage.tablet.root, tabletPlace());
    showTabletCable(pose, stage);
    showTabletScreen(pose, stage, IPadScreen::LeadBlue, 1.8f + 9.f * open);
    pose.setLightColour(stage.tabletSpill, {0.35f, 0.5f, 1.f});

    // The left hand holds the edge at the cable, the right one plays.
    auto seated = underTablet(stage, jordanOnLowSeat(stage), tabletPlace());
    moveSeatUnder(pose, stage, seated);
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure,
                                       stage.tablet,
                                       tabletPlace(),
                                       seated,
                                       filmTime,
                                       Performance::tabletPassage(Performance::TabletPassage::CloseUp),
                                       pose));
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.2f;
    look.environmentIntensity = 3.f;
    look.grade.contrast = 1.02f;
    look.grade.saturation = 1.06f;
    look.grade.tint = {0.91f, 0.97f, 1.09f};
    look.grade.lift = {0.014f, 0.012f, 0.018f};
    look.bloom = 0.1f;
    look.grain = 0.02f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/ipad-closeup-handheld", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
