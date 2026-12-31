#include "Film/Takes/Bassist/BassistInShot.h"

// Shots 045 and 046: straight down on head and neck. The sofa is at the top,
// the piano's keys at the right edge, the pedals on the floor under the nut.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {0.0567f, 0.7048f, -0.1146f},
                                .yaw = 78.4f,
                                .lean = -40.7f,
                                .rise = 19.4f,
                                .eye = {0.0625f, 1.4834f, -0.4028f},
                                .target = {0.0171f, 0.8852f, -0.4041f},
                                .roll = 0.4f,
                                .fieldOfView = 44.7f};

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
    pose.place(stage.bench.root, at(spot + Vec3 {-0.024f, 0.f, -0.271f}, turnY(90.f)));

    // The sofa's end is up against the piano in this session. Its own +X points
    // there.
    auto sofa = pose.rest(stage.sofa.root);
    sofa.translation.x += 0.6f;
    pose.place(stage.sofa.root, sofa);

    // Their switches to the player; the cables stay with their old places.
    pose.hide(stage.pedalCables);
    pose.place(stage.bluePedal.root, at(spot + Vec3 {0.35f, 0.f, -1.05f}, turnY(72.f)));
    pose.place(stage.redPedal.root, at(spot + Vec3 {0.52f, 0.f, -1.13f}, turnY(84.f)));

    // Bent forward, the crown right below the lens at 38% across, 33% down. The
    // head bobs.
    playBassShot(pose,
                 filmTime,
                 {.lean = 8.5f,
                  .alongNeck = 0.2f,
                  .seatRaise = -0.2f,
                  .hasStrap = true,
                  .playing = {.frets = {2.f, 6.f}, .lowestString = 1, .busy = 1.2f}});
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/overhead", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::General, 1.25f, 0.65f))
} // namespace Avenger
