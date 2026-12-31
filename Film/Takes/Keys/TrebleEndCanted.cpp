#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

#include <algorithm>
#include <array>
#include <cmath>

// Shot 063: rolled, from the treble end along the keys to the desk.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Desk,
                                    .keyTopHeight = standingKeyHeight,
                                    .moved = {-0.323f, 0.f, -0.137f},
                                    .turned = 32.3f,
                                    .eye = {0.925f, 0.428f, 0.091f},
                                    .target = {-0.022f, 0.143f, 0.236f},
                                    .roll = -24.5f,
                                    .fieldOfView = 53.8f};

CameraPose camera(double)
{
    return shot.camera();
}

// Read off the footage: where the head is lowest.
constexpr auto headLows = std::array {79.83, 80.35, 80.93, 81.43, 82.0};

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

// Bent over the keys, both hands fast, the hair thrown down on every quarter.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = {.keys = {21.f, 25.f}, .part = KeysPart::BrokenChords},
                            .right = {.keys = {33.5f, 37.5f}, .part = KeysPart::BrokenChords},
                            .posture = KeysPosture::Standing,
                            .bend = 2.f,
                            .headBow = 75.f,
                            .headbang = 0.5f,
                            .glances = 0.f};

    for (auto low: headLows)
        how.bodyMoments.push_back(
            {.from = low - 0.25, .to = low + 0.25, .bend = 12.f, .ease = 0.25});

    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    Props::lightDrawbars(pose, stage.keyboard);
    pose.place(stage.officeChair.root, stage.places.chairByPiano);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(
        pose,
        stage,
        {.isSeated = false, .distance = 0.66f, .towardsBass = -0.08f, .lean = 48.f});

    // playKeys() keeps a standing player's height, so the dips are made here.
    // His feet are out of the picture.
    base.place.translation.y -= 0.07f + 0.06f * dipAt(filmTime);
    applyFigurePose(
        pose, player, playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose));
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.85f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/treble-end-canted", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
