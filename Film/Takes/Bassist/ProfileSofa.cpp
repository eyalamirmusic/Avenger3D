#include "Film/Takes/Bassist/BassistBehind.h"
#include "Film/Takes/Bassist/BassShot.h"

// Shot 081, half a second: bent over the bass, from his right side, the sofa
// behind the neck.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {0.5775f, 0.6732f, 0.1512f},
                                .yaw = 95.1f,
                                .lean = -8.4f,
                                .rise = 18.8f,
                                .eye = {1.2085f, 0.8943f, 0.3315f},
                                .target = {0.3606f, 0.9104f, -0.1985f},
                                .roll = 3.5f,
                                .fieldOfView = 39.5f};

// The amplifier at the sofa's end.
Vec3 spot()
{
    return controlRoomStage().places.ampBySofa.translation;
}

CameraPose camera(double)
{
    return shot.camera(spot());
}

BassistBehind player()
{
    return {.turn = 32.f,
            .lean = 60.f,
            .alongNeck = 0.14f,
            .raised = 0.1f,
            .headDown = 20.f,
            .playing = {.frets = {4.f, 8.f}, .pluckAt = 0.6f}};
}

// Only a black bit of it is seen, beyond the horn: the red-stitched one would show
// its pale back there.
const auto strap = strapBehind(shot, player(), Props::BassStrapStyle::PlainDark, 104.12);

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose, spot());
    pose.place(stage.amp.root, stage.places.ampBySofa);

    // There is no doll in this shot.
    pose.hide(stage.doll.root);
    pose.hide(stage.dollOnPiano);

    auto how = player();
    how.strap = &strap;
    playBehindBass(pose, filmTime, how);
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/profile-sofa", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::General, 1.15f, 0.7f))
} // namespace Avenger
