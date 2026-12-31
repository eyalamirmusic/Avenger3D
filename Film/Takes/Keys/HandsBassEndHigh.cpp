#include "Film/Takes/Keys/ReachingHands.h"

// Shot 053: down along the keys from over the treble end to the bass end, with
// the dark of the piano beyond it: the keyboard stands as in shot 025.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Sofa,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {-0.068f, 0.f, 0.263f},
                                    .turned = 20.f,
                                    .eye = {1.036f, 0.766f, 0.138f},
                                    .target = {-0.018f, 0.026f, 0.093f},
                                    .roll = 2.4f,
                                    .fieldOfView = 21.2f};

CameraPose camera(double)
{
    return shot.camera();
}

// Read off the footage: the hands go round each other, the left always on top.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = chordsAt(17.f, {65.9, 66.12}),
                            .right = chordsAt(27.f,{65.9, 66.2, 66.5}),
                            .over = Characters::Side::Left,
                            .bend = 2.f,
                            .headbang = 0.f,
                            .glances = 0.f};

    how.passages = {
        {.from = 66.3, .to = 66.92, .left = chordsAt(30.6f, {66.6, 66.82})},
        {.from = 66.92, .to = 67.64, .left = chordsAt(25.f, {67.12, 67.4})},
        {.from = 67.64, .to = 68.42, .left = chordsAt(20.5f, {67.8, 68.06, 68.3})},
        {.from = 68.42, .to = 69.18, .left = chordsAt(31.2f, {68.7, 69.0})},
        {.from = 69.18, .to = 71.0, .left = chordsAt(28.8f, {69.36, 69.6})},
        {.from = 66.62, .to = 67.28, .right = chordsAt(20.3f, {66.84, 67.1})},
        {.from = 67.28, .to = 68.02, .right = chordsAt(30.8f, {67.6, 67.9})},
        {.from = 68.02, .to = 68.8, .right = chordsAt(26.4f, {68.22, 68.52})},
        {.from = 68.8, .to = 71.0, .right = chordsAt(22.f, {69.02, 69.34})}};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);

    // It is black beside the keys in the footage.
    pose.hide(stage.room.floor);

    static const auto how = playing();
    auto base = atKeyboard(pose, stage, {.distance = 0.6f, .towardsBass = -0.06f, .lean = 8.f});
    playReaching(pose, shot, base, filmTime, how, 0.027f);
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.48f;
    look.grade.contrast *= 1.1f;
    look.grade.saturation *= 0.58f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/hands-bass-end-high", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
