#include "Film/Takes/Bassist/BassistInShot.h"

// Shots 026, 030, 031 and 038: from just behind the bridge up the strings over
// the pickups, the piano square on behind.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {0.0261f, 0.7259f, -0.1283f},
                                .yaw = 83.8f,
                                .lean = -17.3f,
                                .rise = 18.3f,
                                .eye = {0.201f, 0.7281f, 0.1929f},
                                .target = {0.1132f, 0.7829f, -0.3981f},
                                .roll = -0.6f,
                                .fieldOfView = 38.8f};

CameraPose camera(double)
{
    return shot.camera(bassSpotAtSofa());
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto spot = bassSpotAtSofa();

    // Not the Pool set: the wall and the body are as bright here as in any take.
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose, spot);
    pose.place(stage.bench.root, at(spot + Vec3 {-0.15f, 0.f, -0.13f}, turnY(84.f)));

    // The dark seat at the picture's right edge.
    pose.place(stage.officeChair.root, at(spot + Vec3 {0.81f, 0.f, -0.7f}, turnY(180.f)));

    // The right hand comes from above, at 43% across, 40% down; the left one is
    // small behind it. The thigh is along the picture's bottom from 40% across.
    playBassShot(pose,
                 filmTime,
                 {.lean = 22.f,
                  .alongNeck = 0.14f,
                  .thighUp = 19.f,
                  .playing = {.frets = {1.f, 6.f},
                              .elbowRaise = 62.f,
                              .busy = 1.4f,
                              .energy = 1.f,
                              .sway = 0.6f}});
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/pickups-ecu-piano", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::General, 1.3f, 0.8f))
} // namespace Avenger
