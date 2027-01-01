#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shots 081, 083 and 085: his face very close from the front left, head hung over
// to his left, snarling past the pop filter at the silver microphone.
//
// Part of the lean is the camera's: it lifts his right shoulder as in the footage.
// The microphone and the filter are upright in the picture.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.4f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        470.f,
        346.f,
        0.265f,
        {.heading = 90.f, .pitch = 9.f, .roll = -33.f, .fieldOfView = 40.f});
    return made;
}

CameraPose camera(double)
{
    return lens().camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    pose.scaleLight(room.room.lights.vocal, 0.15f);
    RedShirtShot::standBoard(pose,
                             room,
                             lens(),
                             lens().pixel(60.f, 250.f, 0.85f),
                             RedShirtShot::BoardEdge::Left,
                             40.f);

    auto singer = RedShirtShot::placeSinger(pose,
                                            room,
                                            lens(),
                                            {.mouth = mouth,
                                             .turn = -22.f,
                                             .chinUp = 6.f,
                                             .light = 1.8f,
                                             .lightTurn = 5.f});
    RedShirtShot::raiseShoulder(singer.pose, Characters::Side::Right, 38.f);
    pose.setLightColour(room.singerLight, {0.92f, 0.97f, 1.f});

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverUpright,
        {.capsule = lens().pixel(205.f, 310.f, 0.265f),
         .head = up,
         .front = right - forward * 0.5f,
         .standHeading = lens().heading + 180.f - 60.f,
         .filter = lens().pixel(335.f, 335.f, 0.262f),
         .filterNormal = lens().normalAt(335.f, 335.f, 86.f, 180.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.004f};
    how.movement = 0.5f;
    how.intensity = 0.6f;
    how.manner.look = lens().eye - right * 0.08f;
    how.manner.tilt = 16.f;
    how.manner.frown = 0.7f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Through his teeth around 105, as in face-ecu-three-quarter-left beside it.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.lids = 0.18f, .brows = -0.3f},
                  {{.from = 104.75, .to = 105.45, .mouth = MouthFit::bared(0.6f)}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = RedShirtShot::look(0.95f);
    look.environmentIntensity *= 2.f;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.74f;
    look.grade.tint = {0.96f, 1.f, 1.f};
    look.grade.lift = {0.055f, 0.055f, 0.06f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-leaning-mic-left-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
