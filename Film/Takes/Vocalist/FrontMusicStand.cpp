#include "Film/Takes/Vocalist/WindowShot.h"

// Shots 094 to 103: square on, behind the dark microphone and the music stand
// with the tablet, the window's north end behind his shoulder.
namespace Avenger
{
namespace
{
// Looks down: the uprights behind him lean together towards the floor.
constexpr auto lens = WindowShot::Lens {.eye = {5.236f, 1.494f, -4.29f},
                                        .heading = -90.f,
                                        .pitch = -17.f,
                                        .fieldOfView = 55.f};

CameraPose camera(double)
{
    return lens.camera();
}

// Brings the tablet's middle to a point of the stage, desk and all. It is made
// smaller and nearer than it is, to stay clear of his chest.
void placeMusicStand(StagePose& pose, const LiveRoomStage& room, const Vec3& middle, float scale)
{
    // The tablet stands left of the desk's middle.
    constexpr auto aside = Vec3 {-0.055f, 0.f, 0.f};
    const auto& stand = room.musicStand;
    const auto& tablet = room[Props::TabletArt::Mist];
    pose.shift(tablet.root, aside);

    const auto& desk = pose.rest(stand.desk);
    const auto& rest = pose.rest(stand.rest);
    auto inRest = pose.rest(tablet.root).translation + aside
                  + Vec3 {0.f, 0.5f * tablet.size.y, 0.f};
    auto inStand =
        desk.translation + desk.rotation * (rest.translation + rest.rotation * inRest);
    auto turn = turnY(lens.heading + 180.f);
    pose.place(stand.root, at(middle - turn * (inStand * scale), turn, scale));
    pose.show(stand.root);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);

    auto singer = WindowShot::placeSinger(
        pose, room, lens, {.mouth = lens.pixel(495.f, 91.f, 0.7f), .light = 0.42f});

    constexpr auto measured = 0.735f;
    constexpr auto nearer = 0.62f;
    placeMusicStand(pose, room, lens.pixel(490.f, 445.f, nearer), 0.95f * nearer / measured);

    auto right = lens.right();
    auto up = lens.up();
    auto forward = lens.forward();
    WindowShot::placeMicrophoneAndFilter(
        pose,
        room.microphones.darkTilted,
        {.capsule = lens.pixel(505.f, 150.f, 0.58f),
         .head = right * 0.7f + up * 0.7f,
         .front = forward,
         .standHeading = lens.heading + 180.f,
         .filter = lens.pixel(496.f, 152.f, 0.62f),
         .filterNormal = lens.normalAt(496.f, 152.f, 33.f, -90.f)});

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.008f};
    how.movement = 0.5f;
    how.manner.look = lens.eye;
    how.manner.frown = 0.2f;

    // Shot 094 ends in a smile; shot 103 is a stare with a blink.
    auto smile = Performance::SingerManner {.smile = 0.5f};
    how.moments.add({.from = 121.6, .to = 122.6, .manner = smile});
    auto stare = Performance::SingerManner {.stare = 0.8f};
    how.moments.add({.from = 131.5, .to = 134.0, .ease = 0.2, .manner = stare});
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shot 094 is sung with the teeth showing; from 095 on his lips are slack.
    auto slack = filmTime > 123.6;
    MouthFit::fit(
        sung.face,
        filmTime,
        {.least = slack ? 0.16f : 0.f,
         .round = slack ? 0.3f : 0.f,
         .wide = slack ? 0.2f : 1.f},
        {{.from = 121.25, .to = 121.5, .mouth = MouthFit::shout(0.7f, 0.5f)}});
    showSinger(pose, room, sung);
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/front-music-stand",
                     liveRoomStageId,
                     blocking,
                     camera,
                     WindowShot::look(0.7f))
} // namespace Avenger
