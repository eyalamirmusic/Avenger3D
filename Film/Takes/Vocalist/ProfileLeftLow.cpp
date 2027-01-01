#include "Film/Takes/Vocalist/BoothShot.h"

// Shots 027 to 030, 037 and 038: his left profile from below, leaning to the dark
// microphone, the cream ledge and its picture beyond.
namespace Avenger
{
namespace
{
// Higher than he stands: from this near and this low the ledge would be above
// the picture otherwise.
constexpr auto mouth = Vec3 {6.34f, 1.84f, -1.86f};
constexpr auto facing = 100.f;

const TabletShot::View& view()
{
    static const auto made = TabletShot::viewOf({.heading = 0.f,
                                                 .pitch = 14.f,
                                                 .fieldOfView = 45.f,
                                                 .point = mouth,
                                                 .pixel = {348.f, 282.f},
                                                 .depth = 0.36f});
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

    // Its near edge shows between the frame's side and his forehead.
    pose.place(room.picture, at({6.27f, 2.29f, -1.445f}, turnY(180.f) * turnX(3.f)));

    auto singer = BoothShot::placeSinger(
        pose, room, {.mouth = mouth, .headingDegrees = facing, .lean = 37.f});

    // From behind the lens and a little behind him: it still reaches the front of
    // his face. Lower than usual, to stay under the ceiling.
    auto lit = singer.mouth - Vec3 {0.f, 0.2f, 0.f};
    lightSinger(pose, room, lit, {-0.6f, 0.f, -0.8f}, 1.5f);
    pose.setLightColour(room.singerLight, {0.92f, 0.97f, 1.f});

    BoothShot::placeMicrophoneAndFilter(pose,
                                        room.microphones.darkUpright,
                                        view(),
                                        {.capsule = view().pixel(208.f, 306.f, 0.42f),
                                         .away = singer.facing,
                                         .lean = 6.f,
                                         .filter = {236.f, 225.f},
                                         .filterDepth = 0.43f,
                                         .off = 72.f,
                                         .towards = 170.f});

    pose.hide(room.microphones.darkUpright.parts.microphone.filterClamp);

    auto how = Performance::Singing {.mouth = singer.mouth, .mouthFreedom = 0.006f};
    how.movement = 0.5f;

    // Over to the far shoulder: he is seen from still further below.
    how.manner.tilt = -15.f;
    how.manner.chinUp = -4.f;
    auto sung = Performance::sing(room.performers.singer, singer.pose, filmTime, how);

    // Shot 030 opens wider; his lips never quite meet.
    MouthFit::fit(
        sung.face,
        filmTime,
        {.least = 0.14f, .round = 0.2f, .wide = 0.4f},
        {{.from = 38.95,
          .to = 39.3,
          .mouth = {.jawOpen = 0.8f, .mouthWide = 0.1f, .upperLipRaise = 0.25f}}});
    showSinger(pose, room, sung);
}

Look look()
{
    auto look = BoothShot::look(LiveRoomUse::Vocal, 1.05f);
    look.environmentIntensity *= 2.f;
    look.grade.contrast = 1.16f;
    look.grade.saturation = 0.64f;
    look.grade.tint = {0.98f, 1.f, 1.02f};
    look.grade.lift = {0.05f, 0.05f, 0.055f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("vocalist/profile-left-low",
                     liveRoomStageId,
                     blocking,
                     camera,
                     look())
} // namespace Avenger
