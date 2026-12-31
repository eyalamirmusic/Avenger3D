#include "Film/Takes/Keys/ReachingHands.h"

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

HandMoment toLap(Characters::Side side, double from)
{
    return {.side = side, .from = from, .to = 87.0, .action = HandAction::Lap, .ease = 0.42};
}

// One chord in each hand, pressed again now and then; then both hands leave the
// keys towards the player.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = {.keys = {17.3f, 21.4f},
                                     .part = KeysPart::HeldChords,
                                     .strikes = {84.3, 84.76}},
                            .right = {.keys = {24.5f, 29.6f},
                                      .part = KeysPart::HeldChords,
                                      .strikes = {84.3, 84.76}},
                            .bend = 2.f,
                            .headbang = 0.f,
                            .glances = 0.f};

    how.handMoments = {toLap(Characters::Side::Left, 85.11), toLap(Characters::Side::Right, 85.16)};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);

    static const auto how = playing();
    auto base = atKeyboard(pose, stage, {.distance = 0.6f, .towardsBass = -0.04f, .lean = 6.f});
    playReaching(pose, shot, base, filmTime, how, 0.036f);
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
