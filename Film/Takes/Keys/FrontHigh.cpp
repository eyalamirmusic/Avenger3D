#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// Shots 037 to 039: from well back and above, opposite the player, the piano,
// the window and the rack behind him.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Piano,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {-0.147f, 0.f, 0.195f},
                                    .turned = -0.8f,
                                    .eye = {0.377f, 0.956f, -1.55f},
                                    .target = {0.083f, 0.283f, 0.221f},
                                    .roll = -2.f,
                                    .fieldOfView = 23.5f};

CameraPose camera(double)
{
    return shot.camera();
}

HandPart chordsAt(float middleKey, std::vector<double> times)
{
    return {.keys = {middleKey - 2.f, middleKey + 2.f},
            .part = KeysPart::HeldChords,
            .strikes = std::move(times)};
}

// Read off the footage: the hands go round each other, the left always on top.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = chordsAt(18.f, {44.6}),
                            .right = chordsAt(25.f, {44.6, 45.12}),
                            .over = Characters::Side::Left,
                            .bend = 2.f,
                            .headbang = 0.35f,
                            .glances = 0.f};

    how.passages = {
        {.from = 44.9, .to = 45.5, .left = chordsAt(31.f, {45.14})},
        {.from = 45.5, .to = 46.3, .left = chordsAt(27.5f, {45.68, 46.08})},
        {.from = 46.3, .to = 47.0, .left = chordsAt(19.5f, {46.48, 46.8})},
        {.from = 47.0, .to = 47.85, .left = chordsAt(31.f, {47.24, 47.6})},
        {.from = 47.85, .to = 50.0, .left = chordsAt(28.f, {48.0, 48.6})},
        {.from = 45.3, .to = 46.05, .right = chordsAt(21.f, {45.5, 45.8})},
        {.from = 46.05, .to = 46.6, .right = chordsAt(31.5f, {46.24})},
        {.from = 46.6, .to = 47.4, .right = chordsAt(25.f, {46.8, 47.16})},
        {.from = 47.4, .to = 48.4, .right = chordsAt(21.f, {47.58, 48.0})},
        {.from = 48.4, .to = 50.0, .right = chordsAt(34.f, {48.58, 48.78})}};
    how.handMoments = {{.side = Characters::Side::Left, .from = 48.86, .to = 50.0}};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    placeDoll(pose, stage, DollPlace::PianoLid);
    const auto& piano = stage.room.anchors.piano.position;
    pose.place(stage.officeChair.root, at(piano + Vec3 {-0.48f, 0.f, 0.68f}, turnY(166.f)));

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(pose, stage, {.distance = 0.58f, .towardsBass = -0.06f, .lean = 9.f});
    applyFigurePose(
        pose, player, playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose));
}

Look look()
{
    // His skin neither clipped nor yellow.
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.8f;
    look.environmentIntensity *= 1.5f;
    look.grade.contrast = 1.17f;
    look.grade.saturation = 0.68f;
    look.grade.lift = {0.025f, 0.025f, 0.03f};
    look.grade.tint = {0.99f, 0.97f, 1.05f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/front-high", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
