#include "Film/Takes/Vocalist/WindowShot.h"

// Shot 108: all of him before the corner by the grey door, arms flung open.
namespace Avenger
{
namespace
{
// Solved from the door's edges, where the floor meets the wall, and his height.
constexpr auto lens = WindowShot::Lens {.eye = {5.1f, 1.76f, -3.75f},
                                        .heading = 130.f,
                                        .pitch = -28.f,
                                        .fieldOfView = 55.f};

CameraPose camera(double)
{
    return lens.camera();
}

void raiseHand(const LiveRoomStage& room,
               Characters::FigurePose& singer,
               Characters::Side side,
               const Vec3& wrist,
               const Vec3& fingers,
               const Vec3& palm)
{
    using namespace Characters;
    singer.hand(side) = openHand(0.8f);
    holdAt(room.performers.singer,
           singer,
           side,
           at(wrist, handTurn(fingers, palm)),
           {},
           {.elbowHint = wrist - lens.up() * 0.6f, .collar = 0.4f});
}

void flingArms(const LiveRoomStage& room, Characters::FigurePose& singer, double filmTime)
{
    using Characters::Side;
    auto right = lens.right();
    auto up = lens.up();
    auto near = lens.forward() * -1.f;

    // Up within the first four pictures, then trembling a little.
    auto t = static_cast<float>(std::clamp((filmTime - 136.54) / 0.16, 0.0, 1.0));
    auto low = 1.f - t * t * (3.f - 2.f * t);
    auto beat = 0.006f * static_cast<float>(std::sin(filmTime * 9.0));
    auto down = up * (beat - 0.16f * low);

    raiseHand(room,
              singer,
              Side::Right,
              lens.pixel(384.f, 180.f, 1.3f) + down,
              right * -0.8f + up * 0.45f + near * 0.1f,
              up * 0.6f + near * 0.7f);
    raiseHand(room,
              singer,
              Side::Left,
              lens.pixel(615.f, 232.f, 0.98f) + down,
              right * -0.35f + up * 0.9f,
              right * -0.8f - near * 0.45f);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    pose.place(room.room.dressing.foldingChair, at({6.17f, 0.f, -4.94f}, turnY(-35.f)));
    pose.place(room.room.dressing.blackBag, at({6.72f, 0.f, -4.4f}, turnY(60.f)));

    auto singer = WindowShot::placeSinger(pose,
                                          room,
                                          lens,
                                          {.mouth = lens.pixel(516.f, 110.f, 1.14f),
                                           .turn = -30.f,
                                           .lean = -2.f,
                                           .light = 0.65f,
                                           .lightTurn = 15.f});
    pose.setLightColour(room.singerLight, {0.95f, 0.98f, 1.f});

    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkTilted,
        {.capsule = lens.pixel(437.f, 163.f, 0.98f),
         .head = right * 0.55f + up * 0.75f,
         .front = right * 0.6f + up * 0.1f + forward * 0.7f,
         .standHeading = lens.heading + 180.f + 30.f,
         .filter = lens.pixel(468.f, 158.f, 0.98f),
         .filterNormal = lens.normalAt(468.f, 158.f, 38.f, 200.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.01f};
    how.intensity = 1.25f;
    how.manner.look = lens.eye - right * 1.1f;
    how.manner.turn = -8.f;
    how.manner.frown = 0.6f;
    how.manner.lean = -3.f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);
    flingArms(room, sung, filmTime);
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/full-body-high",
                     liveRoomStageId,
                     blocking,
                     camera,
                     WindowShot::look(1.f))
} // namespace Avenger
