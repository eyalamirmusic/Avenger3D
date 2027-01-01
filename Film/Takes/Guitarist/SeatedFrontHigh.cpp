#include "Film/Takes/Guitarist/SeatedFrontHighRiff.h"

// Shot 002: down on the guitarist with headphones and the sunburst guitar, his
// head bowed, foam all around.
namespace Avenger
{
namespace
{
using SeatedFrontHigh::riff;
using SeatedFrontHigh::seated;

CameraPose camera(double)
{
    return SeatedFrontHigh::shot.camera(seated().guitar.translation);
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
                  .energy = 0.6f},
         .look = Performance::GuitarLook::Point,
         .lookPoint = guitar.translation
                      + guitar.rotation * room.held.guitar.fretboard.openPoint(3, 18.f),
         .bow = 6.f,
         .rock = 0.5f,
         .trace = &riff(),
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
