#include "Film/Takes/Bassist/BassistInShot.h"

// Shots 110, 115 and 120: seated, from above his left hand. The camera lies on
// its side, so the native frame's left is up; the panels turn it back. The seat
// is the piano bench, seen from a short end with its knob, not the round stool.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {-0.0548f, 0.6889f, 0.2103f},
                                .yaw = -119.9f,
                                .lean = -11.9f,
                                .rise = 18.8f,
                                .eye = {-0.7791f, 1.1733f, 0.6666f},
                                .target = {-0.2793f, 0.8808f, 0.5095f},
                                .roll = 62.4f,
                                .fieldOfView = 38.1f};

CameraPose camera(double)
{
    return shot.camera(bassSpotAtShelf());
}

// The head is bent over the neck; the left hand jumps between low and middle
// positions and is on frets 7 to 10 at 146.4 s.
BassistInShot player()
{
    return {.lean = 37.f,
            .leanLeft = 4.f,
            .headDown = -5.f,
            .playing = {.frets = {5.f, 10.f}, .pluckAt = 0.5f, .busy = 1.4f}};
}

const auto strap = strapInShot(shot, player(), 146.44);

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    auto spot = bassSpotAtShelf();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose, spot);
    pose.place(stage.bench.root, at(spot + Vec3 {0.024f, 0.f, 0.477f}, turnY(228.f)));

    auto how = player();
    how.fittedStrap = &strap;
    playBassShot(pose, filmTime, how);
}

// Pale and soft; much light from all around, for the bent face.
Look look()
{
    auto look = bassShotLook(ControlRoomLights::General, 1.8f, 0.75f);
    look.environmentIntensity *= 1.8f;
    look.grade.contrast = 1.2f;
    look.grade.lift = {0.025f, 0.025f, 0.025f};
    look.grade.tint = {1.f, 1.f, 1.02f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/on-piano-stool", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
