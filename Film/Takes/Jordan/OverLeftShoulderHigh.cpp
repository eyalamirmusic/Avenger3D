#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

#include <algorithm>
#include <cmath>

// Shot 132, the end card's inset, for the film's last 24 seconds: from high over
// his left shoulder onto the tablet, which lies on the black keyboard by the desk.
namespace Avenger
{
namespace
{
constexpr auto tabletOffset = TabletOffset {.shift = {0.024f, 0.f, -0.014f}, .turn = {0.f, -2.6f, 0.f}};

// Followed in the footage on the tablet and the computer keyboard: it pushes in
// and to the left until about 178 s, and then drifts.
const std::vector<TabletViewKey>& move()
{
    static const auto keys = std::vector<TabletViewKey> {
        {172.76, {{-0.5104f, 1.0222f, 0.2260f}, {0.3362f, 0.2219f}, -32.55f}},
        {173.40, {{-0.4915f, 0.9913f, 0.2053f}, {0.3421f, 0.1973f}, -31.61f}},
        {174.00, {{-0.4735f, 0.9588f, 0.1918f}, {0.3396f, 0.1755f}, -31.71f}},
        {174.80, {{-0.4543f, 0.9265f, 0.1684f}, {0.3410f, 0.1325f}, -29.70f}},
        {175.60, {{-0.4400f, 0.8963f, 0.1472f}, {0.2980f, 0.0845f}, -27.86f}},
        {176.40, {{-0.4279f, 0.8644f, 0.1362f}, {0.2411f, 0.0847f}, -26.98f}},
        {177.20, {{-0.4141f, 0.8297f, 0.1154f}, {0.2224f, 0.0795f}, -25.02f}},
        {178.40, {{-0.4002f, 0.7917f, 0.0956f}, {0.1668f, 0.0707f}, -23.22f}},
        {179.60, {{-0.3821f, 0.7463f, 0.0832f}, {0.1702f, 0.0773f}, -22.08f}},
        {180.60, {{-0.3680f, 0.6996f, 0.1002f}, {0.1521f, 0.1204f}, -22.11f}},
        {181.60, {{-0.3643f, 0.6611f, 0.1057f}, {0.1272f, 0.1168f}, -21.12f}},
        {182.60, {{-0.3661f, 0.6313f, 0.0999f}, {0.1279f, 0.0885f}, -19.08f}},
        {183.80, {{-0.3706f, 0.6099f, 0.1065f}, {0.1147f, 0.0900f}, -18.19f}},
        {185.40, {{-0.3713f, 0.6089f, 0.1019f}, {0.1398f, 0.0536f}, -16.92f}},
        {187.40, {{-0.3784f, 0.6184f, 0.1091f}, {0.1477f, 0.0661f}, -17.04f}},
        {190.00, {{-0.3917f, 0.6365f, 0.1127f}, {0.1791f, 0.0684f}, -16.73f}},
        {193.00, {{-0.3958f, 0.6458f, 0.1177f}, {0.1754f, 0.0861f}, -16.88f}},
        {195.00, {{-0.3944f, 0.6512f, 0.1195f}, {0.1610f, 0.1006f}, -16.95f}},
        {196.76, {{-0.3943f, 0.6569f, 0.1184f}, {0.1371f, 0.1095f}, -16.88f}}};
    return keys;
}

// The camera's automatic exposure, read off the white computer keyboard; 1 is as
// at 184.8 s. It covers the lamp and the screen alike.
float cameraGain(double filmTime)
{
    static const auto keys = std::vector<LevelKey> {
        {174.0, 6.f},    {176.0, 3.3f},   {176.8, 2.8f},   {177.6, 2.6f},   {178.0, 1.83f},
        {178.4, 1.13f},  {178.8, 0.77f},  {179.2, 0.6f},   {180.0, 0.6f},   {181.0, 0.71f},
        {181.6, 1.6f},   {182.0, 2.2f},   {182.6, 1.65f},  {183.2, 1.35f},  {184.0, 0.85f},
        {184.8, 1.f},    {185.6, 0.92f},  {186.4, 2.4f},   {187.0, 2.8f},   {188.0, 1.75f},
        {189.0, 0.8f},   {190.0, 1.3f},   {192.0, 1.f},    {194.0, 1.2f},   {195.4, 2.f},
        {196.4, 0.87f}};
    return levelAt(keys, filmTime);
}

CameraPose camera(double filmTime)
{
    auto tablet = offsetTablet(jordanStudioStage(), JordanTabletPlace::DeskKeys, tabletOffset);
    return tabletCamera(tablet, tabletViewAt(move(), filmTime), 34.f);
}

void light(double filmTime, StagePose& pose, const JordanStudioStage& stage, float gain)
{
    useLights(pose, stage, JordanStudioLights::Desk);

    // Warm white, and from about 178 s a dull orange, which leaves him dark: the
    // lamp turns away from him to the desk.
    auto orange = std::clamp(static_cast<float>((filmTime - 175.5) / 3.0), 0.f, 1.f);
    auto towards = [&](const Vec3& early, const Vec3& late) { return early * (1.f - orange) + late * orange; };
    moveLamp(pose,
             stage.lightsOf(JordanStudioLights::Desk).key,
             towards({1.5f, 2.4f, 0.1f}, {2.55f, 2.3f, 1.2f}),
             towards({1.75f, 0.8f, 0.9f}, {2.4f, 0.7f, 0.85f}));

    // What is left on him then is the cool rim from behind.
    auto rim = 1.f + 2.f * orange;
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Desk).group, gain * rim);
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Desk).key, std::sqrt(gain) * (1.f + 0.1f * orange));
    pose.setLightColour(stage.lightsOf(JordanStudioLights::Desk).key,
                        Vec3 {1.f, 0.82f, 0.76f} * (1.f - orange) + Vec3 {1.f, 0.58f, 0.52f} * orange);
}

float smoothStep(double from, double to, double time)
{
    auto share = std::clamp(static_cast<float>((time - from) / (to - from)), 0.f, 1.f);
    return share * share * (3.f - 2.f * share);
}

// On the low seat, bent far over the tablet: his back fills the picture's right
// at first, and his head stays along its upper edge.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    auto tablet = offsetTablet(stage, JordanTabletPlace::DeskKeys, tabletOffset);

    // His head is over the tablet's middle, 0.55 m above it, and comes down as the
    // camera pushes in.
    auto down = smoothStep(173.0, 180.0, filmTime);
    auto jordan = jordanAtDesk(stage, {.shift = {-0.07f, 0.18f - 0.1f * down, -0.23f}, .lean = 40.f + 3.f * down});
    moveSeatUnder(pose, stage, jordan);

    auto how = Performance::tabletPassage(Performance::TabletPassage::EndCard);
    how.screen = endCardScreen(filmTime);

    // The left hand rests only from here on: before, both play.
    how.moments.front().from = 177.0;
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure, stage.tablet, tablet, jordan, filmTime, how, pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    auto gain = cameraGain(filmTime);
    light(filmTime, pose, stage, gain);

    placeTablet(pose, stage, JordanTabletPlace::DeskKeys);
    pose.place(stage.tablet.root, offsetTablet(stage, JordanTabletPlace::DeskKeys, tabletOffset));
    showTabletCable(pose, stage);

    // Clipped to white before the exposure falls, and bright after it.
    showEndCardScreen(pose, stage, filmTime, 5.f * std::pow(gain, 1.3f));

    // The clipped keys light him, and they are white in either colour.
    pose.setLightColour(stage.tabletSpill, {0.85f, 0.86f, 1.f});

    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.5f;
    look.environmentIntensity = 3.f;
    look.grade.contrast = 1.02f;
    look.grade.saturation = 0.66f;
    look.grade.lift = {0.055f, 0.053f, 0.054f};
    look.bloom = 0.1f;
    look.vignette = 0.15f;
    look.grain = 0.02f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/over-left-shoulder-high", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
