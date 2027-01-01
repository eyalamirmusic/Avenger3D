#include "Film/Kit/Materials/FloatImage.h"
#include "Film/Takes/Vocalist/TabletShot.h"

// Shots 059 to 066: from below, he shouts up into the hanging microphone and
// holds a tablet with a warrior under his chin. Only an upright strip in the
// middle of the frame is ever seen.
namespace Avenger
{
namespace
{
// Before the birch door, whose southern trim is on the left.
// He is lower than he stands, for the door to end at the top of the picture.
constexpr auto mouth = Vec3 {4.3f, 1.36f, -1.84f};

// His head looks away from his body, which is turned towards the camera.
constexpr auto facing = 64.f;
constexpr auto headFacing = 44.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = -90.f,
                                                 .pitch = 15.f,
                                                 .fieldOfView = 50.f,
                                                 .point = mouth,
                                                 .pixel = {526.f, 137.f},
                                                 .depth = 0.54f});
    return made;
}

CameraPose camera(double)
{
    return view().camera();
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    pose.hide(room.room.cupboards);
    pose.hide(room.banner);

    auto back = turnY(facing) * Vec3 {0.f, 0.f, -0.1f};
    auto singer =
        standSinger(pose,
                    room,
                    {.spot = {.feet = {mouth.x + back.x, 0.f, mouth.z + back.z},
                              .headingDegrees = facing},
                     .lean = 11.f,
                     .chinUp = 2.f,
                     .mouth = mouth});

    const auto& rig = room.microphones.silverHanging;
    auto capsule = view().pixel(398.f, 98.f, 0.5f);
    placeMicrophone(pose,
                    rig,
                    {.mouth = singer.mouth,
                     .facing = capsule - singer.mouth,
                     .distance = 0.2f});
    TabletShot::moveMicrophone(pose, rig, view(), view().pixel(389.f, 91.f, 0.44f), 50.f);

    // The filter's face to the camera, as in the footage.
    pose.turn(rig.parts.popFilter.ring, turnY(40.f));

    // The door behind him is dimmer than he is.
    pose.scaleLight(room.room.lights.vocal, 0.2f);

    // From beside the camera, clear of the filter.
    lightSinger(pose, room, singer.mouth, turnY(85.f) * Vec3 {0.f, 0.f, 1.f}, 0.88f);

    // Nearer than it was, to stay clear of his chest.
    constexpr auto depth = 0.4f;
    constexpr auto scale = TabletShot::scaleAt(depth, 0.525f);
    const auto& tablet = room[Props::TabletArt::Crouch];
    auto drift = 1.5f * std::sin(static_cast<float>(filmTime) * 1.1f);
    auto place = TabletShot::tabletAt(tablet,
                                      view().pixel(549.f, 373.f + drift, depth),
                                      view().facingLens() * turnZ(3.f),
                                      scale);
    TabletShot::showTablet(pose, tablet, place);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.01f};
    how.manner.look = singer.mouth + turnY(headFacing) * Vec3 {0.f, 0.15f, 2.f};
    how.manner.chinUp = 5.f;
    how.manner.tilt = -12.f;
    how.manner.frown = 0.3f;

    // His right fist shows beyond the tablet's left edge, behind it.
    const auto& figure = room.performers.singer;
    auto sung = Performance::sing(figure, singer.pose, filmTime, how);

    // He shouts here, the mouth as far open as it goes and more tall than wide.
    auto shout = smoothStep(0.2f, 0.5f, sung.face.jawOpen);
    sung.face.jawOpen *= 1.f + 1.1f * shout;
    sung.face.mouthRound = std::max(sung.face.mouthRound, 0.25f);
    sung.face.mouthWide *= 0.4f;
    sung.face.upperLipRaise += 0.25f * shout;
    TabletShot::reachBehind(figure,
                            sung,
                            Characters::Side::Right,
                            {.hand = Characters::fistHand(),
                             .inHand = {0.f, -0.02f, 0.08f},
                             .point = view().pixel(432.f, 385.f + drift, 0.46f),
                             .fingers = view().up,
                             .palm = view().right + view().forward * 0.3f});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = 0.85f;
    look.grade.contrast = 1.12f;
    look.grade.saturation = 0.65f;
    look.grade.tint = {0.95f, 1.f, 1.06f};
    look.grade.lift = {0.03f, 0.03f, 0.035f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "vocalist/face-low-tablet-warrior", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
