#include "Film/Takes/Keys/ReachingHands.h"

// Shots 021 to 023: steeply down on both hands from over the treble end of the
// panel. Nothing of the room shows but the dark below the keys, so the keyboard
// stands where shot 025, a few seconds later, has it: in front of the black sofa.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Sofa,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {-0.068f, 0.f, 0.263f},
                                    .turned = 20.f,
                                    .eye = {0.48f, 0.431f, -0.033f},
                                    .target = {0.117f, -0.069f, 0.145f},
                                    .roll = -75.3f,
                                    .fieldOfView = 33.2f};

CameraPose camera(double)
{
    return shot.camera();
}

// Read off the footage: the hands go round each other, the left always on top.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = chordsAt(19.3f, {28.5, 28.8}),
                            .right = chordsAt(28.f,{28.5, 28.8, 29.08, 29.3}),
                            .over = Characters::Side::Left,
                            .bend = 2.f,
                            .headbang = 0.f,
                            .glances = 0.f};

    how.passages = {
        {.from = 29.0, .to = 29.68, .left = chordsAt(31.1f, {29.28, 29.52})},
        {.from = 29.68, .to = 30.25, .left = chordsAt(26.8f, {29.88, 30.12})},
        {.from = 30.25, .to = 31.14, .left = chordsAt(20.f, {30.5, 30.8, 31.04})},
        {.from = 31.14, .to = 31.9, .left = chordsAt(33.f, {31.44, 31.7})},
        {.from = 31.9, .to = 34.0, .left = chordsAt(29.f, {32.14, 32.4})},
        {.from = 29.4, .to = 29.95, .right = chordsAt(21.8f, {29.6, 29.84})},
        {.from = 29.95, .to = 30.7, .right = chordsAt(32.2f, {30.34, 30.6})},
        {.from = 30.7, .to = 31.58, .right = chordsAt(27.f, {30.9, 31.16, 31.44})},
        {.from = 31.58, .to = 34.0, .right = chordsAt(23.6f,{31.78, 32.08, 32.36})}};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);

    // It is black below the keys in the footage.
    pose.hide(stage.room.floor);

    static const auto how = playing();
    auto base = atKeyboard(pose, stage, {.distance = 0.6f, .towardsBass = -0.06f, .lean = 8.f});
    playReaching(pose, shot, base, filmTime, how, 0.027f);
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.53f;
    look.environmentIntensity *= 1.6f;
    look.grade.contrast = 1.17f;
    look.grade.saturation = 0.56f;
    look.grade.lift = {0.03f, 0.03f, 0.03f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/hands-high-front", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
