#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Guitarist/SeatedGuitar.h"

// Shot 002: down on the guitarist with headphones and the sunburst guitar, his
// head bowed, foam all around.
namespace Avenger
{
namespace
{
constexpr auto shot = SeatedGuitarShot {.yaw = -88.f,
                                        .rise = 15.3f,
                                        .faceUp = 20.f,
                                        .eye = {-0.645f, 0.64f, 0.052f},
                                        .heading = 90.f,
                                        .down = 28.f,
                                        .fieldOfView = 40.f,
                                        .forward = 11.f,
                                        .lean = 21.f};

// His back to the wall of nothing but foam.
constexpr auto chair = Vec3 {6.45f, 0.465f, -3.9f};

const SeatedGuitarist& seated()
{
    static const auto player = []
    {
        const auto& room = liveRoomStage();
        return sitWithGuitar(room.performers.guitarist,
                             room.held.guitar,
                             shot,
                             chair);
    }();
    return player;
}

CameraPose camera(double)
{
    return shot.camera(seated().guitar.translation);
}

// Steady picking from the wrist, the left hand on the middle of the neck.
void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    const auto& player = room.performers.guitarist;
    const auto& guitar = seated().guitar;
    useLiveRoom(pose, room, LiveRoomUse::Guitar);
    pose.show(room.held.guitarHold);
    pose.place(room.held.guitarHold, guitar);
    pose.hide(room.held.strap);
    pose.show(room.held.pick);

    auto playing = Performance::playGuitar(
        player,
        room.held.guitar,
        guitar,
        seated().base,
        filmTime,
        {.part = {.style = Performance::GuitarStyle::SingleNotes,
                  .fret = 6.f,
                  .wander = 1.5f,
                  .energy = 0.6f,
                  .fill = 1.f},
         .look = Performance::GuitarLook::Point,
         .lookPoint = guitar.translation
                      + guitar.rotation * room.held.guitar.fretboard.openPoint(3, 18.f),
         .bow = 6.f,
         .rock = 0.5f,
         .pick = room.held.pick},
        pose);
    Characters::dress(playing, Characters::CastMember::Guitarist, "emblem-shorts", "headphones");
    pose.show(player.root);
    applyFigurePose(pose, player, playing);
}

Look look()
{
    auto result = liveRoomLook(LiveRoomUse::Guitar);
    result.exposure = 1.15f;
    result.environmentIntensity *= 1.6f;
    result.grade.contrast = 1.1f;
    result.grade.saturation = 0.62f;
    result.grade.tint = {0.94f, 1.f, 1.07f};
    result.vignette = 0.5f;
    result.grain = 0.02f;
    return result;
}
} // namespace

AVENGER_TAKE_BLOCKED("guitarist/seated-front-high", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
