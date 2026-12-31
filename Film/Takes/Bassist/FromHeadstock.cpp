#include "Film/Takes/Bassist/BassistInShot.h"

// Shots 068 and 075: from beside the headstock down the neck to the body, the
// birch door leaning at the left.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {-0.0366f, 0.6921f, 0.1926f},
                                .yaw = -131.5f,
                                .lean = -8.4f,
                                .rise = 25.6f,
                                .eye = {-0.7376f, 1.0459f, 0.6915f},
                                .target = {-0.2143f, 0.8649f, 0.4603f},
                                .roll = 24.5f,
                                .fieldOfView = 31.f};

CameraPose camera(double)
{
    return shot.camera(bassSpotAtShelf());
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto spot = bassSpotAtShelf();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose, spot);
    pose.place(stage.bench.root, at(spot + Vec3 {0.06f, 0.f, 0.44f}, turnY(228.f)));

    // Leaning back a little, the glasses at the picture's top left. The left hand
    // is the largest thing in the frame.
    playBassShot(pose,
                 filmTime,
                 {.lean = 20.f,
                  .hasStrap = true,
                  .wearing = {.accessories = "sunglasses"},
                  .playing = {.frets = {2.f, 5.f},
                              .lowestString = 1,
                              .highestString = 2,
                              .pluckAt = 1.2f,
                              .thumb = Performance::BassThumb::Pickup,
                              .nod = 0.6f,
                              .sway = 0.6f}});
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/from-headstock", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::General, 1.35f, 0.65f))
} // namespace Avenger
