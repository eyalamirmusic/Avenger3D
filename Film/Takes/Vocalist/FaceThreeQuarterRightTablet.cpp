#include "Film/Takes/Vocalist/TabletShot.h"

// Shots 032 to 043: his face from the front right before the control room's
// window, against which someone in there presses a tablet and an open hand.
namespace Avenger
{
namespace
{
// Before the window, a little north of its middle.
constexpr auto mouth = Vec3 {4.12f, 1.52f, -3.64f};
constexpr auto depth = 0.5f;
constexpr auto facing = 130.f;

// Just behind the glass.
constexpr auto behindGlass = 3.655f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = -90.f,
                                                 .fieldOfView = 24.f,
                                                 .point = mouth,
                                                 .pixel = {842.f, 288.f},
                                                 .depth = depth});
    return made;
}

CameraPose camera(double)
{
    return view().camera();
}

Vec3 onGlass(float x, float y)
{
    return view().pixel(x, y, view().eye.x - behindGlass);
}

void showHelper(StagePose& pose, const LiveRoomStage& room)
{
    using namespace Characters;
    const auto& tablet = room[Props::TabletArt::Ember];
    auto middle = onGlass(158.f, 158.f) - Vec3 {0.5f * tablet.size.z, 0.f, 0.f};
    TabletShot::showTablet(
        pose, tablet, TabletShot::tabletAt(tablet, middle, turnY(90.f) * turnZ(0.7f)));

    const auto& helper = room.performers.drummer;
    auto hand = onGlass(364.f, 102.f);

    // Raised, for the tablet to hide his face.
    auto person = standAt(helper,
                          {.position = {3.2f, 0.07f,middle.z + 0.12f}, .facing = 90.f});
    dress(person, CastMember::Drummer, "black-slogan", "none");
    person.hand(Side::Left) = openHand(0.35f);
    touchWith(helper,
              person,
              Side::Left,
              Finger::Middle,
              hand,
              {1.f, 0.f, 0.f},
              {.fingers = Vec3 {0.f, 1.f, 0.f}});
    applyFigurePose(pose, helper, person);
    pose.show(helper.root);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    showHelper(pose, room);

    // The control room is dim, and the light on him comes from the upper right.
    pose.scaleLight(room.room.backdrop, 0.12f);
    pose.scaleLight(room.room.lights.vocal, 0.45f);

    auto back = turnY(facing) * Vec3 {0.f, 0.f, -0.1f};
    auto singer =
        standSinger(pose,
                    room,
                    {.spot = {.feet = {mouth.x + back.x, 0.f, mouth.z + back.z},
                              .headingDegrees = facing},
                     .mouth = mouth});
    bringMicrophone(pose,
                    room,
                    room.microphones.darkUpright,
                    singer,
                    {.toHisLeft = -22.f,.down = 24.f, .distance = 0.145f, .light = 0.f});
    TabletShot::moveMicrophone(
        pose, room.microphones.darkUpright, view(), view().pixel(972.f, 470.f, 0.41f));
    lightSinger(pose, room, singer.mouth, turnY(facing + 12.f) * Vec3 {0.f, 0.f, 1.f}, 0.62f);

    pose.hide(room.microphones.darkUpright.parts.microphone.filterClamp);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.008f};
    how.movement = 0.6f;
    how.manner.frown = 0.4f;
    how.manner.look = view().eye + view().right * 0.34f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shot 032 begins through his teeth; in 034 he looks down, in 036 he is nearly
    // silent.
    MouthFit::fit(
        sung.face,
        filmTime,
        {.lids = 0.12f, .brows = -0.1f},
        {{.from = 40.3, .to = 40.65, .mouth = MouthFit::bared(0.6f)},
         {.from = 42.3, .to = 42.7, .mouth = {.jawOpen = 0.05f}, .lids = 0.4f},
         {.from = 44.1,
          .to = 44.45,
          .mouth = {.jawOpen = 0.1f, .mouthRound = 0.15f, .lowerLipDrop = 0.1f}}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = 0.83f;
    look.grade.contrast = 1.14f;
    look.grade.saturation = 0.72f;
    look.grade.tint = {0.96f, 1.f, 1.02f};
    look.grade.lift = {0.035f, 0.04f, 0.045f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/face-three-quarter-right-tablet",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
