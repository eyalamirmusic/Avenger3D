#include "Film/Core/Take.h"
#include "Film/Stages/JordanStudioCast.h"
#include "Film/Takes/IPad/TabletCamera.h"

// The room without its performer: two wides, one take for each set of lights,
// and five cameras fitted to the film to compare the room with it. And the
// performer in each place he plays at.
namespace Avenger
{
namespace
{
using Props::IPadScreen;

Look makeLook(float exposure)
{
    auto look = Look {};
    look.exposure = exposure;
    look.grade.contrast = 1.05f;
    look.grade.saturation = 0.92f;
    return look;
}

Look screenLook()
{
    auto look = Look {};
    look.bloom = 0.08f;
    return look;
}

// The usual cameras' corner, and the opposite one.
CameraPose wideA(double)
{
    return {.eye = {-1.75f, 2.f, 2.3f}, .target = {0.2f, 0.95f, -0.95f}, .fieldOfView = 58.f};
}

CameraPose wideB(double)
{
    return {.eye = {1.5f, 2.2f, -1.9f}, .target = {-0.05f, 0.7f, 0.95f}, .fieldOfView = 66.f};
}

// Shot 020, fitted to the keys, the lanyard, the monitor and the window.
CameraPose standing(double)
{
    return {.eye = {-0.462f, 1.603f, 0.894f},
            .target = {-0.107f, 1.42f, -0.552f},
            .roll = 0.8f,
            .fieldOfView = 35.3f};
}

// Shot 124, which shows the middle 0.62 of the width.
CameraPose kneeling(double)
{
    return {.eye = {-0.353f, 1.185f, 1.31f},
            .target = {-0.094f, 0.811f, -0.119f},
            .roll = -1.f,
            .fieldOfView = 46.f};
}

// Shot 074 at 97.1 s, fitted to the synth's keys and the tablet.
CameraPose overSynth(double)
{
    return {.eye = {-1.376f, 1.689f, 0.706f},
            .target = {-2.068f, 0.56f, 1.411f},
            .roll = 22.f,
            .fieldOfView = 35.1f};
}

// The end card's inset once it has settled, fitted to the tablet.
CameraPose endCard(double)
{
    return {.eye = {1.637f, 1.246f, 0.442f},
            .target = {1.598f, 0.265f, 1.577f},
            .roll = -23.8f,
            .fieldOfView = 36.f};
}

CameraPose synthCorner(double)
{
    return {.eye = {-0.15f, 1.75f, 0.1f}, .target = {-1.85f, 0.85f, 1.3f}, .fieldOfView = 46.f};
}

// Shots 003 to 007, level.
CameraPose lowSeat(double)
{
    return {.eye = {0.95f, 1.75f, -0.35f}, .target = {1.05f, 0.65f, 0.95f}, .fieldOfView = 50.f};
}

// Shot 001, as in the tablet's gallery, over the dark table.
CameraPose startScreen(double)
{
    auto tablet = jordanStudioStage().placeOf(JordanTabletPlace::DarkTable).translation;
    return {.eye = tablet + Vec3 {0.0282f, Props::ipadGlassHeight + 0.2487f, -0.0745f},
            .target = tablet + Vec3 {0.0019f, Props::ipadGlassHeight, -0.0122f},
            .roll = 156.8f,
            .fieldOfView = 29.6f};
}

// Shots 023 to 053: from the player's side, near top-down.
CameraPose handsOnly(double)
{
    auto tablet = jordanStudioStage().placeOf(JordanTabletPlace::DarkTable).translation;
    return {.eye = tablet + Vec3 {0.02f, 0.46f, 0.17f},
            .target = tablet + Vec3 {0.f, 0.f, 0.01f},
            .roll = 3.f,
            .fieldOfView = 35.f};
}

void shelves(double, StagePose& pose)
{
    openCupboard(pose, jordanStudioStage());
}

void lightFromRight(double, StagePose& pose)
{
    useLights(pose, jordanStudioStage(), JordanStudioLights::WorkstationRight);
}

void synthPlayed(double, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Synth);
    placeTablet(pose, stage, JordanTabletPlace::SynthKeys);
    showTabletScreen(pose, stage, IPadScreen::LeadViolet);
}

void seated(double, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Floor);
    placeTablet(pose, stage, JordanTabletPlace::SeatLap);
    showTabletScreen(pose, stage, IPadScreen::LeadBlue);
}

void deskPlayed(double filmTime, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Desk);
    placeTablet(pose, stage, JordanTabletPlace::DeskKeys);
    showTabletCable(pose, stage);
    showEndCardScreen(pose, stage, filmTime, 3.5f);
}

// Shots 076 and 077: the same lamp, six times as strong and whiter.
void deskBright(double, StagePose& pose)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Desk);
    auto key = stage.lightsOf(JordanStudioLights::Desk).key;
    pose.scaleLight(key, 6.f);
    pose.setLightColour(key, {1.f, 0.9f, 0.78f});
    placeTablet(pose, stage, JordanTabletPlace::DeskKeys);
    showTabletCable(pose, stage);
    showTabletScreen(pose, stage, IPadScreen::LeadViolet);
}

void onDarkTable(StagePose& pose, IPadScreen screen)
{
    const auto& stage = jordanStudioStage();
    useLights(pose, stage, JordanStudioLights::Tablet);
    placeTablet(pose, stage, JordanTabletPlace::DarkTable);
    showTabletScreen(pose, stage, screen);
}

void start(double, StagePose& pose)
{
    onDarkTable(pose, IPadScreen::Start);
}

void keysAlone(double, StagePose& pose)
{
    onDarkTable(pose, IPadScreen::KeysBlue);
    pose.hide(jordanStudioStage().tableKeyboard);
}

// The performer in each of his places, seen as the fitted take of that name has
// the room, its lights and its tablet.
using PoseMaker = Characters::FigurePose (*)(const JordanStudioStage&, const JordanOptions&);

CameraFunction cameraOf(const std::string& take)
{
    return [take](double filmTime) { return cameraAt(*findTake(take), filmTime); };
}

Blocking performing(const std::string& take, PoseMaker poseOf)
{
    return [take, poseOf](double filmTime, StagePose& pose)
    {
        const auto& stage = jordanStudioStage();
        findTake(take)->blocking(filmTime, pose);
        showJordan(pose, stage, poseOf(stage, {}));
    };
}

// The fitted cameras hang on the tablet, so he moves under it.
Blocking underFittedTablet(const std::string& take,
                           PoseMaker poseOf,
                           JordanTabletPlace place,
                           const TabletOffset& offset)
{
    return [=](double filmTime, StagePose& pose)
    {
        const auto& stage = jordanStudioStage();
        findTake(take)->blocking(filmTime, pose);
        auto jordan = underTablet(stage, poseOf(stage, {}), offsetTablet(stage, place, offset));
        auto tablet = lapTablet(stage, jordan);
        placeTabletAt(pose, stage, tablet);
        showJordan(pose, stage, jordan);

        if (place == JordanTabletPlace::SeatLap)
            moveSeatUnder(pose, stage, jordan);
    };
}

// The offsets of the two takes.
constexpr auto seatOffset = TabletOffset {.shift = {0.208f, 0.031f, 0.003f}, .turn = {-20.2f, -11.5f, 12.1f}};
constexpr auto carpetOffset = TabletOffset {.turn = {0.f, -19.4f, 4.8f}};

constexpr auto standingTake = "jordan/profile-standing-wide";
constexpr auto kneelingTake = "jordan/kneeling-profile";
constexpr auto lowSeatTake = "jordan/ipad-lap-high-front-level";
constexpr auto carpetTake = "jordan/floor-ipad-lap";
constexpr auto deskTake = "jordan/over-left-shoulder-high";
constexpr auto synthTake = "jordan/over-right-shoulder-synth";
constexpr auto handsTake = "ipad/touch-keys-hands";
} // namespace

AVENGER_TAKE("stages/jordan-studio-wide-a", jordanStudioStageId, wideA, makeLook(1.6f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-wide-b", jordanStudioStageId, seated, wideB, makeLook(1.8f))

AVENGER_TAKE_BLOCKED("stages/jordan-studio-light-workstation-left", jordanStudioStageId, shelves, standing, makeLook(1.2f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-light-workstation-right", jordanStudioStageId, lightFromRight, wideA, makeLook(1.2f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-light-tablet", jordanStudioStageId, keysAlone, handsOnly, screenLook())
AVENGER_TAKE_BLOCKED("stages/jordan-studio-light-synth", jordanStudioStageId, synthPlayed, synthCorner, makeLook(1.4f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-light-floor", jordanStudioStageId, seated, lowSeat, makeLook(1.2f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-light-desk", jordanStudioStageId, deskBright, endCard, makeLook(1.2f))

AVENGER_TAKE_BLOCKED("stages/jordan-studio-shot-020", jordanStudioStageId, lightFromRight, standing, makeLook(1.2f))
AVENGER_TAKE("stages/jordan-studio-shot-124", jordanStudioStageId, kneeling, makeLook(1.2f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-shot-074", jordanStudioStageId, synthPlayed, overSynth, makeLook(1.2f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-end-card", jordanStudioStageId, deskPlayed, endCard, makeLook(1.f))
AVENGER_TAKE_BLOCKED("stages/jordan-studio-shot-001", jordanStudioStageId, start, startScreen, screenLook())

AVENGER_TAKE_BLOCKED("stages/jordan-cast-standing", jordanStudioStageId, performing(standingTake, jordanStanding), cameraOf(standingTake), makeLook(1.05f))
AVENGER_TAKE_BLOCKED("stages/jordan-cast-kneeling", jordanStudioStageId, performing(kneelingTake, jordanKneeling), cameraOf(kneelingTake), makeLook(1.35f))
AVENGER_TAKE_BLOCKED("stages/jordan-cast-low-seat", jordanStudioStageId, underFittedTablet(lowSeatTake, jordanOnLowSeat, JordanTabletPlace::SeatLap, seatOffset), cameraOf(lowSeatTake), makeLook(1.4f))
AVENGER_TAKE_BLOCKED("stages/jordan-cast-carpet", jordanStudioStageId, underFittedTablet(carpetTake, jordanOnCarpet, JordanTabletPlace::CarpetLap, carpetOffset), cameraOf(carpetTake), makeLook(1.3f))
AVENGER_TAKE_BLOCKED("stages/jordan-cast-desk", jordanStudioStageId, performing(deskTake, jordanAtDesk), cameraOf(deskTake), makeLook(1.5f))
AVENGER_TAKE_BLOCKED("stages/jordan-cast-synth", jordanStudioStageId, performing(synthTake, jordanAtSynth), cameraOf(synthTake), makeLook(1.2f))
AVENGER_TAKE_BLOCKED("stages/jordan-cast-hands-only", jordanStudioStageId, performing(handsTake, jordanHandsOnly), cameraOf(handsTake), makeLook(1.f))
} // namespace Avenger
