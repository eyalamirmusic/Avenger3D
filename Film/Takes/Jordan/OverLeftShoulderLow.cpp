#include "Film/Performance/Tablet.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

#include <algorithm>

// Shots 117 to 119, one handheld move: from beside his left shoulder down along
// the black keyboard, with the tablet held before and below it.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

// He holds it lower on the far side and turned a little towards the camera.
constexpr auto tabletOffset = TabletOffset {.shift = {0.01f, -0.012f, -0.201f}, .turn = {-20.f, 18.9f, -3.2f}};

const std::vector<TabletViewKey>& move()
{
    static const auto keys = std::vector<TabletViewKey> {
        {149.60, {{-1.2245f, 0.5594f, 0.3848f}, {1.2683f, -0.1372f}, -0.32f}},
        {150.30, {{-1.1286f, 0.5236f, 0.3709f}, {1.1048f, -0.1446f}, 1.17f}},
        {150.90, {{-1.0649f, 0.5168f, 0.3575f}, {0.9814f, -0.1138f}, 3.06f}},
        {151.50, {{-1.0707f, 0.5463f, 0.3405f}, {0.9848f, -0.0787f}, 1.55f}},
        {151.95, {{-1.0280f, 0.6573f, 0.3476f}, {1.0446f, -0.0898f}, -1.47f}},
        {152.30, {{-1.0389f, 0.7024f, 0.3555f}, {1.0110f, -0.0590f}, 0.35f}},
        {152.65, {{-1.0084f, 0.7049f, 0.3070f}, {0.9278f, -0.0270f}, 1.70f}},
        {152.90, {{-0.9875f, 0.6710f, 0.2435f}, {0.8032f, 0.0201f}, -0.06f}},
        {153.20, {{-0.9809f, 0.6011f, 0.1777f}, {0.6748f, 0.0459f}, 0.17f}},
        {153.60, {{-0.9891f, 0.5108f, 0.0918f}, {0.4432f, 0.0764f}, -1.19f}}};
    return keys;
}

CameraPose camera(double filmTime)
{
    auto tablet = offsetTablet(jordanStudioStage(), JordanTabletPlace::DeskLap, tabletOffset);
    auto pose = tabletCamera(tablet, tabletViewAt(move(), filmTime), 32.f);
    pose.handheld = 0.4f;
    return pose;
}

// On the low seat, head bowed over the tablet and sinking lower throughout, his
// back and upper arm in the panel's right half. Both hands play until 151.4 s; then
// the left holds the edge next to the camera.
void perform(double filmTime, StagePose& pose, const JordanStudioStage& stage)
{
    auto x = static_cast<float>(std::clamp((filmTime - 149.6) / 3.4, 0.0, 1.0));
    auto sunk = x * x * (3.f - 2.f * x);
    auto tablet = offsetTablet(stage, JordanTabletPlace::DeskLap, tabletOffset);
    auto jordan = jordanAtDesk(
        stage, {.shift = Vec3 {-0.318f, 0.038f, -0.145f} + Vec3 {0.025f, 0.f, 0.02f} * sunk, .lean = 40.f + 7.f * sunk});
    Characters::lookAt(stage.jordanFigure, jordan, tablet.translation, {.chest = 0.1f, .head = 0.9f});
    moveSeatUnder(pose, stage, jordan);

    const auto& how = Performance::tabletPassage(Performance::TabletPassage::DeskLap);
    showJordan(pose,
               stage,
               Performance::playTablet(stage.jordanFigure, stage.tablet, tablet, jordan, filmTime, how, pose));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Desk);
    auto key = stage.lightsOf(JordanStudioLights::Desk).key;
    pose.scaleLight(stage.lightsOf(JordanStudioLights::Desk).group, 1.5f);

    // On the camera's side of him, which is the one that is seen.
    moveLamp(pose, key, {1.3f, 2.2f, -0.2f}, {1.4f, 0.85f, 1.f});
    pose.scaleLight(key, 1.3f);
    pose.setLightColour(key, {1.f, 0.9f, 0.88f});

    placeTablet(pose, stage, JordanTabletPlace::DeskLap);
    pose.place(stage.tablet.root, offsetTablet(stage, JordanTabletPlace::DeskLap, tabletOffset));
    showTabletCable(pose, stage);
    showTabletScreen(pose, stage, IPadScreen::LeadBlue, 14.f);

    perform(filmTime, pose, stage);
}

Look look()
{
    auto look = Look {};
    look.exposure = 1.6f;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.72f;
    look.grade.lift = {0.15f, 0.145f, 0.145f};
    look.bloom = 0.08f;
    look.grain = 0.035f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("jordan/over-left-shoulder-low", jordanStudioStageId, blocking, camera, look())
} // namespace Avenger
