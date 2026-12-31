#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// Shot 079: from beyond the panel at the treble end, level, to the desk with its
// monitor and the window to the live room.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Desk,
                                    .keyTopHeight = standingKeyHeight,
                                    .moved = {-0.331f, 0.f, -0.312f},
                                    .turned = -9.6f,
                                    .eye = {0.843f, 0.556f, -0.593f},
                                    .target = {0.27f, 0.273f, 0.041f},
                                    .roll = 2.9f,
                                    .fieldOfView = 32.5f};

CameraPose camera(double)
{
    return shot.camera();
}

// Over the keys, the head bobbing hard, the hair before the face.
KeysPlaying playing()
{
    // Looks down and back at himself, so that the hair hangs forward.
    return {.left = {.keys = {18.f, 22.f}, .part = KeysPart::Chords},
            .right = {.keys = {27.f, 31.f}, .part = KeysPart::Chords},
            .bodyMoments = {{.from = 101.0,
                             .to = 105.0,
                             .look = shot.inStage({0.05f, -0.2f, 0.3f})}},
            .posture = KeysPosture::Standing,
            .bend = 6.f,
            .headBow = 75.f,
            .headbang = 0.6f,
            .glances = 0.f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    pose.place(stage.officeChair.root, stage.places.chairByPiano);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(
        pose,
        stage,
        {.isSeated = false, .distance = 0.69f, .towardsBass = -0.06f, .lean = 55.f});

    // Down into the knees; his feet are not seen.
    base.place.translation.y -= 0.12f;
    applyFigurePose(
        pose, player, playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose));
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.8f;
    look.grade.saturation *= 0.78f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/front-right-bent-over", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
