#include "Film/Takes/Vocalist/TabletShot.h"

// Shots 061, 063 and 065: canted, from his left and below; his head thrown back
// under the hanging microphone, a tablet with a blue sky held up before him.
namespace Avenger
{
namespace
{
constexpr auto mouth = Vec3 {4.5f, 1.54f, -2.3f};

// His head looks away from his body, which is turned towards the camera.
constexpr auto facing = 60.f;
constexpr auto headFacing = 40.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = -90.f,
                                                 .pitch = 22.f,
                                                 .roll = -42.f,
                                                 .fieldOfView = 50.f,
                                                 .point = mouth,
                                                 .pixel = {586.f, 236.f},
                                                 .depth = 0.47f});
    return made;
}

CameraPose camera(double)
{
    return view().camera();
}

// The footage has the banner and the cables on this side of the door.
void dressCorner(StagePose& pose, const LiveRoomStage& room)
{
    pose.place(room.banner, at(view().pixel(1000.f, 760.f, 0.95f), turnY(90.f)));

    // In the south wall's space, which looks the other way.
    auto cables = view().pixel(950.f, 150.f, 0.95f);
    pose.place(room.room.cupboardCables,
               at({6.95f - cables.x, cables.y, -1.4f - cables.z}, turnY(-90.f)));
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    dressCorner(pose, room);

    auto back = turnY(facing) * Vec3 {0.f, 0.f, -0.1f};
    auto singer =
        standSinger(pose,
                    room,
                    {.spot = {.feet = {mouth.x + back.x, 0.f, mouth.z + back.z},
                              .headingDegrees = facing},
                     .lean = 10.f,
                     .chinUp = 6.f,
                     .mouth = mouth});

    const auto& rig = room.microphones.silverHanging;
    auto capsule = view().pixel(462.f, 128.f, 0.44f);
    placeMicrophone(pose,
                    rig,
                    {.mouth = singer.mouth,
                     .facing = capsule - singer.mouth,
                     .distance = 0.165f});
    TabletShot::moveMicrophone(pose, rig, view(), view().pixel(461.f, 105.f, 0.42f), 42.f);
    pose.turn(rig.parts.popFilter.ring, turnY(40.f));
    lightSinger(pose, room, singer.mouth, singer.facing, 1.4f);

    // Nearer than it was, to stay clear of his chest.
    constexpr auto depth = 0.35f;
    const auto& tablet = room[Props::TabletArt::Sky];
    auto drift = 2.f * std::sin(static_cast<float>(filmTime) * 1.3f);
    auto place = TabletShot::tabletAt(tablet,
                                      view().pixel(323.f, 345.f + drift, depth),
                                      view().facingLens() * turnZ(-47.f),
                                      TabletShot::scaleAt(depth, 0.36f));
    TabletShot::showTablet(pose, tablet, place);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.01f};
    how.manner.look = singer.mouth + turnY(headFacing) * Vec3 {0.f, 0.3f, 2.f};
    how.manner.chinUp = 8.f;

    // His right fist shows beyond the tablet's lower edge, behind it.
    const auto& figure = room.performers.singer;
    auto sung = Performance::sing(figure, singer.pose, filmTime, how);
    TabletShot::reachBehind(
        figure,
        sung,
        Characters::Side::Right,
        {.hand = Characters::fistHand(),
         .inHand = {0.f, -0.02f, 0.08f},
         .point = place.translation + place.rotation * Vec3 {-0.03f, -0.04f, -0.035f},
         .fingers = place.rotation * Vec3 {-1.f, 0.f, 0.f},
         .palm = place.rotation * Vec3 {0.f, 1.f, -0.3f}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = 1.25f;
    look.grade.contrast = 1.15f;
    look.grade.saturation = 0.8f;
    look.grade.tint = {0.95f, 1.f, 1.05f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "vocalist/canted-upturned-tablet-sky", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
