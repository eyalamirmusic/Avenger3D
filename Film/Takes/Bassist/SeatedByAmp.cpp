#include "Film/Takes/Bassist/BassistBehind.h"
#include "Film/Takes/Bassist/BassShot.h"

// Shots 088, 092, 093, 125 and 129: from above his left hand, the amplifier in
// front of him. The camera lies on its side: his head is at the native frame's
// left edge, and the amplifier fills the right third.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {-0.0202f, 0.6577f, 0.0539f},
                                .yaw = -103.9f,
                                .lean = 0.9f,
                                .rise = 18.8f,
                                .eye = {-0.9655f, 0.9908f, 0.733f},
                                .target = {-0.0962f, 0.6205f, 0.4058f},
                                .roll = 61.3f,
                                .fieldOfView = 37.7f};

// From the same spot, fitted with the bass.
constexpr auto ampPosition = Vec3 {0.024f, 0.f, 0.428f};
constexpr auto ampYaw = -113.1f;

CameraPose camera(double)
{
    return shot.camera(bassSpotAtShelf());
}

BassistBehind player()
{
    return {.lean = 14.f,
            .leanLeft = 8.f,
            .alongNeck = 0.13f,
            .raised = 0.07f,
            .headDown = 14.f,
            .playing = {.frets = {5.f, 9.f}, .pluckAt = 1.f, .energy = 0.6f}};
}

const auto strap = strapBehind(shot, player(), Props::BassStrapStyle::RedStitched, 111.3);

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto spot = bassSpotAtShelf();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose, spot);
    pose.place(stage.amp.root, at(spot + ampPosition, turnY(ampYaw)));

    // The pale cabinet in the corner behind the amplifier: its front and the end
    // that faces the room.
    auto cabinet = at({3.375f, 0.f, 0.f}, turnY(90.f));
    cabinet.scale = {0.21f, 0.38f, 8.f};
    pose.show(stage.room.cupboardSide);
    pose.place(stage.room.cupboardSide, cabinet);

    auto how = player();
    how.strap = &strap;
    playBehindBass(pose, filmTime, how);
}

// Soft, the black clothes and the amplifier dark grey.
Look look()
{
    auto look = bassShotLook(ControlRoomLights::General, 1.3f, 0.72f);
    look.environmentIntensity *= 1.8f;
    look.grade.contrast = 1.13f;
    look.grade.lift = {0.045f, 0.04f, 0.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/seated-by-amp", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
