#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// Shots 029 to 031: high from beyond the panel at the bass end, the sofa square
// behind the treble end.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Sofa,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {0.762f, 0.f, 0.086f},
                                    .turned = -39.5f,
                                    .eye = {-0.646f, 0.833f, -0.346f},
                                    .target = {0.025f, 0.16f, 0.252f},
                                    .roll = -18.9f,
                                    .fieldOfView = 50.f};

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

// Read off the footage: spread, together, then the left hand over the right.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = chordsAt(21.f, {38.3, 38.6}),
                            .right = chordsAt(30.5f, {38.3}),
                            .over = Characters::Side::Left,
                            .bend = 3.f,
                            .headbang = 0.35f,
                            .glances = 0.f};

    how.passages = {
        {.from = 38.72, .to = 42.0, .left = chordsAt(27.f, {38.96, 39.3, 39.76})},
        {.from = 38.42, .to = 38.8, .right = chordsAt(27.f, {38.6})},
        {.from = 38.8, .to = 39.3, .right = chordsAt(22.5f, {38.96})},
        {.from = 39.3, .to = 42.0, .right = chordsAt(20.5f, {39.46, 39.9})}};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    dressSofa(pose, stage, SofaDressing::Laptop);

    pose.shift(stage.sofaDressings[static_cast<std::size_t>(SofaDressing::Laptop)], {0.53f, 0.f, 0.f});
    pose.hide(stage.room.greenBasket);

    // The office chair stands empty at the sofa's piano end, one arm in sight.
    const auto& sofa = stage.room.anchors.sofa.position;
    pose.place(stage.officeChair.root, at(sofa + Vec3 {0.52f, 0.f, -0.93f}, turnY(86.f)));

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(pose, stage, {.distance = 0.62f, .towardsBass = -0.1f, .lean = 11.f});
    applyFigurePose(
        pose, player, playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose));
}

Look look()
{
    return keyboardShotLook(ControlRoomLights::General);
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/high-front-left", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
