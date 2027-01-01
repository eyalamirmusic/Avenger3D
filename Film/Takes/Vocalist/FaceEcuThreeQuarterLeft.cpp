#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Takes/Vocalist/WindowShot.h"

// Shots 080 to 086: his face from eyes to chin, turned to the picture's left, the
// plain grey door behind it.
namespace Avenger
{
namespace
{
constexpr auto lens = WindowShot::Lens {.eye = {6.6f, 1.55f, -4.2f},
                                        .heading = 180.f,
                                        .roll = 9.f,
                                        .fieldOfView = 24.f};

CameraPose camera(double)
{
    return lens.camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = WindowShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(375.f, 420.f, 0.25f),
                                           .turn = -26.f,
                                           .lean = 8.f,
                                           .light = 1.6f,
                                           .lightTurn = 38.f});
    pose.setLightColour(room.singerLight, {0.95f, 0.98f, 1.f});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.005f};
    how.movement = 0.4f;
    how.manner.look = lens.eye - lens.right() * 0.14f;
    how.manner.turn = -14.f;
    how.manner.frown = 0.7f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Around 105 he sings through his teeth, both rows of them seen.
    auto baring = smoothStep(104.6f, 104.8f, static_cast<float>(filmTime))
                  * smoothStep(105.6f, 105.4f, static_cast<float>(filmTime));
    auto through = sung.face;
    through.jawOpen = 0.03f + 0.1f * sung.face.jawOpen;
    through.mouthWide = 0.f;
    through.mouthRound = 0.15f;
    through.upperLipRaise = 0.f;
    through.lowerLipDrop = 0.45f;
    through.teethBared = 0.8f;
    sung.face = Characters::blend(sung.face, through, baring);
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = WindowShot::look(0.7f);
    look.grade.saturation = 0.5f;
    look.grade.tint = {0.95f, 1.f, 1.03f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-ecu-three-quarter-left",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
