#include "Film/Takes/Vocalist/FittedShot.h"

// Shot 127: his left side close up while he waits, the headphones' cup large at
// the right and the microphone hanging at the left edge.
namespace Avenger
{
namespace
{
// Towards the foam of the east wall.
constexpr auto mouth = Vec3 {6.05f, 1.52f, -3.3f};

const WindowShot::Lens& lens()
{
    static const auto made = FittedShot::lensSeeing(
        {.heading = 90.f, .fieldOfView = 30.f}, mouth, {432.f, 378.f}, 0.4f);
    return made;
}

CameraPose camera(double)
{
    return lens().camera(0.1f);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = FittedShot::placeSinger(
        pose, room, lens(), {.mouth = mouth, .turn = -88.f, .outfit = "navy"});
    FittedShot::lightFrom(pose, room, lens(), singer.mouth, {-1.f, 0.35f, 0.5f}, 1.1f);

    auto right = lens().right();
    auto up = lens().up();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.silverHanging,
        {.capsule = lens().pixel(165.f, 455.f, 0.42f),
         .head = right * 0.24f - up,
         .front = right,
         .standHeading = lens().heading + 90.f,
         .filter = lens().pixel(295.f, 385.f, 0.45f),
         .filterNormal = lens().normalAt(295.f, 385.f, 80.f, 167.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.004f};
    how.movement = 0.3f;
    how.intensity = 0.4f;
    how.manner.chinUp = -7.f;
    how.isWaiting = true;
    showSinger(pose,
               room,
               Performance::sing(room.performers.singer, singer.pose, filmTime, how));
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/profile-left-ear-cup-navy",
                     liveRoomStageId,
                     blocking,
                     camera,
                     FittedShot::look(LiveRoomUse::Vocal, 1.05f, 1.5f))
} // namespace Avenger
