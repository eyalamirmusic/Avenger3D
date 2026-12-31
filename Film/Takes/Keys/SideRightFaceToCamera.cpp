#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// Shots 025 and 035, the second turned a quarter by the timeline: from the
// treble end along the keyboard. The piano faces the camera behind the bass
// end, so the keyboard stood square to it, the player's back to the sofa.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Sofa,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {-0.068f, 0.f, 0.263f},
                                    .turned = 20.f,
                                    .eye = {1.368f, 0.827f, 0.182f},
                                    .target = {-0.091f, 0.262f, 0.272f},
                                    .roll = 2.8f,
                                    .fieldOfView = 20.2f};

CameraPose camera(double)
{
    return shot.camera();
}

// Smiling into the lens the whole time.
KeysPlaying playing()
{
    return {.left = {.keys = {4.f, 8.f}, .part = KeysPart::Chords},
            .right = {.keys = {16.f, 20.f}, .part = KeysPart::Chords},
            .bodyMoments = {{.from = 33.0,
                             .to = 46.0,
                             .look = shot.camera().eye,
                             .chest = 0.05f}},
            .bend = 2.f,
            .headbang = 0.15f,
            .glances = 0.f,
            .face = Characters::Expression::Smile,
            .faceAmount = 0.6f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::Pool);
    shot.placeInstrument(pose);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(pose, stage, {.distance = 0.64f, .towardsBass = 0.18f, .lean = 6.f});
    applyFigurePose(
        pose, player, playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose));
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::Pool);
    look.exposure *= 1.75f;
    look.environmentIntensity *= 5.f;
    look.grade.contrast = 1.12f;
    look.grade.saturation = 0.69f;
    look.grade.lift = {0.035f, 0.035f, 0.035f};
    look.grade.tint = {0.98f, 0.99f, 1.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/side-right-face-to-camera", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
