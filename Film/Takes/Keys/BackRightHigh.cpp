#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

#include <algorithm>
#include <array>
#include <cmath>

// Shot 090: from high behind the player's right shoulder, over the keys to the
// desk, the window to the live room and the open birch door.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Desk,
                                    .keyTopHeight = standingKeyHeight,
                                    .moved = {-0.205f, 0.f, -0.162f},
                                    .turned = 30.7f,
                                    .eye = {1.021f, 1.17f, 1.464f},
                                    .target = {0.448f, 0.727f, 0.93f},
                                    .roll = 4.6f,
                                    .fieldOfView = 30.f};

// Where the door's free edge stands in the picture.
constexpr auto doorAngle = 69.f;

CameraPose camera(double)
{
    return shot.camera();
}

// Read off the footage: where the head is thrown down.
constexpr auto headLows = std::array {113.62, 114.17, 114.73, 115.27};

// 1 there, and 0 from a quarter of a second away.
float dipAt(double filmTime)
{
    auto amount = 0.0;

    for (auto low: headLows)
    {
        auto away = std::min(std::abs(filmTime - low) / 0.25, 1.0);
        amount = std::max(amount, 1.0 - away * away * (3.0 - 2.0 * away));
    }

    return static_cast<float>(amount);
}

// Laughing over the right shoulder into the lens, up and down with the beat.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = {.keys = {22.f, 26.f}, .part = KeysPart::Chords},
                            .right = {.keys = {30.f, 34.f}, .part = KeysPart::Chords},
                            .bodyMoments = {{.from = 113.35,
                                             .to = 117.0,
                                             .look = shot.camera().eye,
                                             .chest = 0.4f,
                                             .shake = 0.25f},
                                            {.from = 112.5,
                                             .to = 117.0,
                                             .face = Characters::Expression::Laugh}},
                            .posture = KeysPosture::Standing,
                            .bend = 2.f,
                            .headbang = 0.6f,
                            .glances = 0.f};

    for (auto low: headLows)
        how.bodyMoments.push_back(
            {.from = low - 0.25, .to = low + 0.25, .bend = 17.f, .ease = 0.25});

    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    Props::lightDrawbars(pose, stage.keyboard);
    pose.turn(stage.room.liveRoomDoor, turnY(doorAngle));
    pose.place(stage.officeChair.root, stage.places.chairByPiano);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(
        pose,
        stage,
        {.isSeated = false, .distance = 0.64f, .towardsBass = 0.f, .lean = 12.f});

    // The footage has him a little lower, and his knees give with every throw of
    // the head; his feet are not seen.
    base.place.translation.y -= 0.03f + 0.06f * dipAt(filmTime);
    applyFigurePose(
        pose, player, playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose));
}

// Darker, for the face not to clip.
Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.72f;
    look.environmentIntensity *= 1.4f;
    look.grade.contrast = 1.15f;
    look.grade.saturation = 0.7f;
    look.grade.lift = {0.03f, 0.03f, 0.04f};
    look.grade.tint = {0.96f, 0.98f, 1.08f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/back-right-high", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
