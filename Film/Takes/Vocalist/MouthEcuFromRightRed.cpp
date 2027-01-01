#include "Film/Takes/Vocalist/RedShirtShot.h"

// Shot 098, one second: his mouth from the front right, nose to chin, the edge of
// the pop filter and the top of the microphone slanting across the right.
namespace Avenger
{
namespace
{
const auto mouth = RedShirtShot::mouthBefore(1.4f);

const RedShirtShot::Lens& lens()
{
    static const auto made = RedShirtShot::lensOn(
        mouth,
        460.f,
        320.f,
        0.15f,
        {.heading = 90.f, .pitch = -40.f, .roll = -24.f, .fieldOfView = 35.f});
    return made;
}

CameraPose camera(double)
{
    return lens().camera();
}

// The shared score follows the other panel of this shot, where his lips are only
// parted. Here they are round and open until 129.4.
void openMouth(Characters::FacePose& face, double filmTime)
{
    auto open = static_cast<float>(std::clamp((129.56 - filmTime) / 0.2, 0.0, 1.0));
    MouthFit::fit(face,
                  filmTime,
                  {.open = 1.5f - 0.7f * open,
                   .least = 0.51f * open,
                   .round = open,
                   .wide = 1.f - open,
                   .lips = 1.f - open});
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    // Only his head is turned to the microphone: the chest and the far shoulder
    // are behind his mouth.
    auto singer = RedShirtShot::placeSinger(
        pose,
        room,
        lens(),
        {.mouth = mouth,
         .turn = 10.f,
         .lean = 35.f,
         .chinUp = 20.f,
         .light = 0.4f,
         .lightTurn = 20.f});
    RedShirtShot::raiseShoulder(singer.pose, Characters::Side::Left, 38.f);

    auto right = lens().right();
    auto up = lens().up();
    auto forward = lens().forward();
    RedShirtShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkUpright,
        {.capsule = lens().pixel(860.f, 540.f, 0.15f),
         .head = right * 0.55f + up * 0.83f,
         .front = right * -0.83f + up * 0.55f + forward * 0.2f,
         .standHeading = lens().heading + 180.f + 60.f,
         .filter = lens().pixel(735.f, 285.f, 0.145f),
         .filterNormal = lens().normalAt(735.f, 285.f, 84.f, -32.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.002f};
    how.movement = 0.3f;
    how.manner.look = singer.mouth
                      + turnY(lens().heading + 180.f + 55.f) * Vec3 {0.f, 0.65f, 1.f};
    auto singing =
        Performance::sing(room.performers.singer, singer.pose, filmTime, how);
    openMouth(singing.face, filmTime);
    showSinger(pose, room, singing);
}

Look look()
{
    auto look = RedShirtShot::look(0.22f);
    look.environmentIntensity *= 2.f;
    look.grade.contrast = 1.06f;
    look.grade.saturation = 0.84f;
    look.grade.tint = {0.94f, 1.f, 1.06f};
    look.grade.lift = {0.05f, 0.05f, 0.055f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/mouth-ecu-from-right-red",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
