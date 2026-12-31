#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

// Shots 109 and 115: rolled, close to the keys from beyond the panel, up past
// the player to the window wall and the open birch door.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Desk,
                                    .keyTopHeight = standingKeyHeight,
                                    .moved = {0.102f, 0.f, -0.003f},
                                    .turned = -43.5f,
                                    .eye = {0.378f, 0.338f, -0.248f},
                                    .target = {-0.172f, 0.296f, 0.463f},
                                    .roll = -19.2f,
                                    .fieldOfView = 68.2f};

// Where the door's free edge stands in the picture.
constexpr auto doorAngle = 39.f;

CameraPose camera(double)
{
    return shot.camera();
}

// Runs, then in shot 115 the left hand comes over the right one, stays there and
// leaves the keys.
KeysPlaying playing()
{
    auto how = KeysPlaying {.left = {.keys = {7.f, 13.f}, .part = KeysPart::Runs},
                            .right = {.keys = {15.f, 21.f}, .part = KeysPart::Runs},
                            // Looks back at himself, so that the hair hangs forward.
                            .bodyMoments = {{.from = 136.0,
                                             .to = 150.0,
                                             .look = shot.inStage({-0.1f, -0.2f, 0.3f})}},
                            .over = Characters::Side::Left,
                            .posture = KeysPosture::Standing,
                            .bend = 14.f,
                            .headBow = 60.f,
                            .bodyMotion = 1.3f,
                            .headbang = 0.5f,
                            .glances = 0.f,
                            .tapFoot = {}};

    how.passages = {{.from = 146.55,
                     .to = 147.3,
                     .left = HandPart {.keys = {18.f, 22.f},
                                       .part = KeysPart::HeldChords,
                                       .strikes = {146.74, 147.04}},
                     .right = HandPart {.keys = {14.f, 18.f},
                                        .part = KeysPart::HeldChords,
                                        .strikes = {146.74, 147.04}}}};
    how.handMoments = {{.side = Characters::Side::Left, .from = 147.2, .to = 149.0}};
    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    pose.turn(stage.room.liveRoomDoor, turnY(doorAngle));
    pose.place(stage.officeChair.root, stage.places.chairByPiano);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;
    auto base = atKeyboard(
        pose, stage, {.isSeated = false, .distance = 0.48f, .towardsBass = -0.06f, .lean = 41.f});

    // The footage has his shoulders higher than he stands; his feet are not seen.
    base.place.translation.y += 0.05f;
    auto playing = playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose);

    // And his head hanging lower from them than the look at himself brings it.
    using Characters::Joint;
    playing.body[Joint::Neck] = playing.body[Joint::Neck] * turnX(12.f);
    playing.body[Joint::Head] = playing.body[Joint::Head] * turnX(10.f);
    applyFigurePose(pose, player, playing);
}

// Flat and bright, the blue shirt well lit.
Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::General);
    look.exposure *= 1.15f;
    look.grade.contrast *= 0.88f;
    look.grade.saturation *= 0.95f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/front-right-canted", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
