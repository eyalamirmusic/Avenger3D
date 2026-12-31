#include "Film/Takes/Vocalist/FittedShot.h"

// Shot 113: his left profile in the held scream, only foam behind him.
namespace Avenger
{
namespace
{
// Towards the foam of the east wall.
constexpr auto mouth = Vec3 {5.75f, 1.52f, -3.3f};

const WindowShot::Lens& lens()
{
    static const auto made =
        FittedShot::lensSeeing({.heading = 90.f, .pitch = 3.f, .fieldOfView = 32.f},
                               mouth,
                               {475.f, 408.f},
                               0.405f);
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

    auto singer = FittedShot::placeSinger(
        pose, room, lens(), {.mouth = mouth, .turn = -86.f, .lean = 8.f});
    FittedShot::lightFrom(pose, room, lens(), singer.mouth, {-1.f, 0.3f, 0.3f}, 0.9f);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.012f};
    how.intensity = 1.2f;
    how.manner.frown = 0.4f;
    how.manner.chinUp = -12.f;
    showSinger(pose,
               room,
               Performance::sing(room.performers.singer, singer.pose, filmTime, how));
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/profile-left-scream",
                     liveRoomStageId,
                     blocking,
                     camera,
                     FittedShot::look(LiveRoomUse::Vocal, 1.15f, 1.5f))
} // namespace Avenger
