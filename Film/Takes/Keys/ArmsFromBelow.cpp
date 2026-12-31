#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

#include <utility>

// Shots 121 and 122: from low down beyond the treble end, up along the
// keyboard's front edge to the ceiling and the bright window. The keyboard has
// its bass end towards the piano wall, so that the window is behind the player.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Piano,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {0.8f, 0.f, -0.7f},
                                    .turned = 67.f,
                                    .eye = {0.63f, -0.346f, 0.176f},
                                    .target = {0.293f, -0.012f, 0.277f},
                                    .roll = 17.7f,
                                    .fieldOfView = 34.3f};

CameraPose camera(double)
{
    return shot.camera();
}

// Over the camera, the head bowed below the hands and rocking to and fro.
KeysPlaying playing()
{
    return {.left = {.keys = {21.f, 25.f}, .part = KeysPart::Chords},
            .right = {.keys = {32.f, 36.f}, .part = KeysPart::Chords},
            .bodyMoments = {{.from = 150.0,
                             .to = 165.0,
                             .look = shot.inStage({-0.1f, -0.35f, 0.25f})}},
            .bend = 2.f,
            .headbang = 0.6f,
            .glances = 0.f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::Window);
    shot.placeInstrument(pose);
    pose.hide(stage.officeChair.root);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& figure = stage.performers.keys;
    auto base = atKeyboard(pose, stage, {.distance = 0.95f,.towardsBass = -0.1f, .lean = 23.f});
    auto player = playKeys(figure, stage.keyboard, keyboard, base, filmTime, how, pose);

    // The elbows hang below the keys, the right one near the camera, so that its
    // forearm crosses before the face.
    for (auto [side, x]: {std::pair {Characters::Side::Left, -0.13f}, {Characters::Side::Right, 0.38f}})
        holdAt(figure,
               player,
               side,
               heldIn(figure, player, side),
               {},
               {.elbowHint = shot.inStage({x, -0.5f, 0.7f})});

    applyFigurePose(pose, figure, player);
}

Look look()
{
    // The ceiling is a pale grey in the footage, the window burnt out.
    auto look = keyboardShotLook(ControlRoomLights::Window);
    look.exposure *= 1.1f;
    look.environmentIntensity *= 3.6f;
    look.grade.contrast *= 0.86f;
    look.grade.saturation *= 0.85f;
    look.grade.tint = {1.02f, 1.f, 0.98f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/arms-from-below", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
