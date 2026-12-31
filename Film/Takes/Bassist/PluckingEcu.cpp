#include "Film/Takes/Bassist/BassistInShot.h"

// Shots 103 to 106: the plucking hand over the end of the fretboard, from above
// the neck. No room to be seen, so the bass is simply where he sits.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {0.3f, 0.72f, 0.2f},
                                .yaw = 90.f,
                                .lean = -15.f,
                                .rise = 12.f,
                                .eye = {0.5253f, 1.0488f, -0.2592f},
                                .target = {0.3035f, 0.7375f, 0.2032f},
                                .roll = 19.7f,
                                .fieldOfView = 16.4f};

CameraPose camera(double)
{
    return shot.camera(bassSpotAtSofa());
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto spot = bassSpotAtSofa();
    useLights(pose, stage, ControlRoomLights::Warm);
    shot.placeInstrument(pose, spot);
    pose.place(stage.bench.root, at(spot + Vec3 {0.12f, 0.f, 0.2f}, turnY(90.f)));

    // Only the right hand and a scrap of the shirt are in the picture. The thumb
    // is anchored on the low B string beside the fretboard's end (40% across, 48%
    // down); two fingers pluck the E and A strings very fast.
    playBassShot(pose,
                 filmTime,
                 {.lean = 14.f,
                  .playing = {.lowestString = 1,
                              .highestString = 2,
                              .pluckAt = 1.62f,
                              .slant = 0.9f,
                              .busy = 2.f,
                              .energy = 1.f}});
}

// Dim and brown.
Look look()
{
    auto look = bassShotLook(ControlRoomLights::Warm, 0.78f, 0.75f);
    look.grade.contrast = 1.14f;
    look.grade.lift = {0.045f, 0.035f, 0.025f};
    look.grade.tint = {0.98f, 0.97f, 0.99f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/plucking-ecu", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
