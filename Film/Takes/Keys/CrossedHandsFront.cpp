#include "Film/Takes/Keys/ReachingHands.h"

// Shot 019: across the keyboard to the player, the piano's bass end and the
// ribbed pillar behind.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Piano,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {-0.104f, 0.f, -0.072f},
                                    .turned = 19.7f,
                                    .eye = {0.f, 0.459f, -0.51f},
                                    .target = {0.17f, 0.14f, 0.125f},
                                    .roll = -16.4f,
                                    .fieldOfView = 41.2f};

CameraPose camera(double)
{
    return shot.camera();
}

// Crossed all the time, shouting into the lens; at the end the upper hand goes
// off to the treble and up from the keys.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = chordsAt(30.2f, {26.4, 26.9, 27.2}),
                            .right = chordsAt(25.8f, {26.4, 26.9, 27.2, 27.7}),
                            .over = Characters::Side::Left,
                            .bend = 0.f,
                            .headbang = 0.f,
                            .glances = 0.f,
                            .face = Characters::Expression::Scream,
                            .faceAmount = 0.7f};

    how.passages = {{.from = 27.45, .to = 29.0, .left = chordsAt(35.f, {27.76})}};
    how.handMoments = {{.side = Characters::Side::Left, .from = 27.76, .to = 29.0, .ease = 0.3}};
    how.bodyMoments = {{.from = 25.0, .to = 29.0, .look = shot.camera().eye}};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    pose.place(stage.officeChair.root, shot.seat(0.65f, -4.f, -0.22f));
    pose.hide(stage.bench.root);
    pose.hide(stage.room.greenBasket);

    static const auto how = playing();
    auto base = atKeyboard(pose,
                           stage,
                           {.distance = 0.68f,
                            .towardsBass = -0.26f,
                            .turn = -4.f,
                            .lean = 9.f,
                            .seat = ControlRoomSeat::OfficeChair,
                            .bringSeat = false});

    // The footage has him sunk lower than he sits; the seat is not seen.
    base.place.translation.y -= 0.13f;
    playReaching(pose, shot, base, filmTime, how, 0.012f);
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 0.72f;
    look.grade.saturation *= 0.82f;

    // Dark curls before a black piano: a softer picture with more light from
    // all round, or they are lost in it.
    look.environmentIntensity *= 2.2f;
    look.grade.contrast *= 0.9f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/crossed-hands-front", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
