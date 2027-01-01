#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/HandsTopDownTrace.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// Shot 066: the hands from straight above, a little from the panel's side.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Piano,
                                    .keyTopHeight = seatedKeyHeight,
                                    .eye = {0.094f, 0.601f, -0.365f},
                                    .target = {0.041f, -0.086f, 0.214f},
                                    .roll = -4.8f,
                                    .fieldOfView = 14.9f};

CameraPose camera(double)
{
    return shot.camera();
}

HandMoment offTheKeys(Characters::Side side, double from)
{
    return {
        .side = side, .from = from, .to = 87.0, .action = HandAction::OverLap, .ease = 0.21};
}

// Every finger where the footage has it; then both hands leave the keys towards
// the player, the left one first.
KeysPlaying playing()
{
    return {.leftTrace = HandsTopDownTrace::left(),
            .rightTrace = HandsTopDownTrace::right(),
            .handMoments = {offTheKeys(Characters::Side::Left, 85.18),
                            offTheKeys(Characters::Side::Right, 85.25)},
            .bend = 2.f,
            .headbang = 0.f,
            .glances = 0.f};
}

// Its keys were lifted from their own height, and playKeys() has to know.
TRS keyboardPlace()
{
    auto place = shot.keyboard();
    place.translation.y += shot.keyTopHeight - controlRoomStage().keyboard.keyTopHeight;
    return place;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);

    static const auto how = playing();
    auto base = atKeyboard(pose, stage, {.distance = 0.6f, .towardsBass = -0.04f, .lean = 6.f});
    const auto& player = stage.performers.keys;
    applyFigurePose(
        pose,
        player,
        playKeys(player, stage.keyboard, keyboardPlace(), base, filmTime, how, pose));
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.25f;
    look.grade.contrast *= 1.05f;
    look.grade.saturation = 0.42f;
    look.grade.lift = {0.02f, 0.02f, 0.025f};
    look.grade.tint = {0.99f, 0.98f, 1.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/hands-top-down", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
