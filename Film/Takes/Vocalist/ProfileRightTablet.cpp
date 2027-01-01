#include "Film/Takes/Vocalist/TabletShot.h"

// Shots 033, 035 and 040: his right profile at the dark microphone, a tablet on
// the music stand beyond it, foam behind.
namespace Avenger
{
namespace
{
// Before the socket wall, so that the grey door is behind the stand.
constexpr auto mouth = Vec3 {5.87f, 1.52f, -4.25f};
constexpr auto facing = 80.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = 180.f,
                                                 .fieldOfView = 30.5f,
                                                 .point = mouth,
                                                 .pixel = {402.f, 318.f},
                                                 .depth = 0.385f});
    return made;
}

CameraPose camera(double)
{
    return view().camera();
}

void showStand(StagePose& pose, const LiveRoomStage& room)
{
    const auto& tablet = room[Props::TabletArt::Wing];
    auto middle = view().pixel(776.f, 150.f, 0.72f);
    auto turn = turnY(-6.f) * turnZ(4.f);
    auto place = TabletShot::tabletAt(tablet, middle, turn);
    TabletShot::showTablet(pose, tablet, place);

    // The stand goes under it, its desk as upright as the tablet; its foot is
    // off the floor, far below the picture. The desk's hinge is 0.12 over its lip,
    // and the tablet at the desk's left end.
    const auto& stand = room.musicStand;
    auto hinge = pose.rest(stand.desk).translation;
    auto lip = Vec3 {-0.1f, -0.119f, 0.0248f + 0.0105f};
    pose.place(stand.desk, at(hinge));
    pose.place(stand.root, at(place.translation - turn * (hinge + lip), turn));
    pose.show(stand.root);
    pose.hide(room[Props::TabletArt::Mist].root);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    showStand(pose, room);

    auto singer = standSinger(pose,
                              room,
                              {.spot = {.feet = {mouth.x - 0.1f, 0.f, mouth.z},
                                        .headingDegrees = facing},
                               .mouth = mouth});
    bringMicrophone(pose,
                    room,
                    room.microphones.darkUpright,
                    singer,
                    {.toHisLeft = -4.f, .down = 2.f, .distance = 0.12f, .light = 0.45f});

    // In the footage the microphone is beside its filter, which leans away.
    const auto& rig = room.microphones.darkUpright;
    TabletShot::moveMicrophone(pose, rig, view(), view().pixel(558.f, 395.f, 0.35f));
    pose.turn(rig.parts.popFilter.ring, turnX(20.f));

    pose.hide(room.microphones.darkUpright.parts.microphone.filterClamp);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.006f};
    how.movement = 0.5f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Twice through his teeth.
    MouthFit::fit(sung.face,
                  filmTime,
                  {.open = 1.2f, .lids = 0.1f},
                  {{.from = 41.4, .to = 41.65, .mouth = MouthFit::bared(0.7f)},
                   {.from = 49.3, .to = 49.6, .mouth = MouthFit::bared(0.8f)}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = 1.05f;
    look.grade.contrast = 1.1f;
    look.grade.saturation = 0.78f;
    look.grade.tint = {0.98f, 1.f, 0.97f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "vocalist/profile-right-tablet", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
