#include "Film/Takes/Bassist/BassistInShot.h"

// Shots 011 and 015 to 018: low at the bridge, along the strings to the
// headstock, the sofa at the left and the open piano behind the neck.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {-0.0935f, 0.7267f, 0.0701f},
                                .yaw = 73.9f,
                                .lean = -15.7f,
                                .rise = 19.6f,
                                .eye = {0.2989f, 0.8285f, 0.5628f},
                                .target = {-0.0301f, 0.8211f, 0.0611f},
                                .roll = 2.4f,
                                .fieldOfView = 35.2f};

CameraPose camera(double)
{
    return shot.camera(bassSpotAtSofa());
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto spot = bassSpotAtSofa();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose, spot);
    pose.place(stage.bench.root, at(spot + Vec3 {-0.26f, 0.f, 0.f}, turnY(80.f)));

    // The right forearm comes over the upper bout; the chin is cut by the top
    // edge at 65% across. No strap to be seen.
    playBassShot(pose,
                 filmTime,
                 {.lean = 32.f,
                  .alongNeck = 0.2f,
                  .thighUp = 18.f,
                  .playing = {.frets = {1.f, 4.f}, .elbowRaise = 36.f, .slant = 1.f, .sway = 0.6f}});
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/low-from-bridge", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::General, 0.95f, 0.8f))
} // namespace Avenger
