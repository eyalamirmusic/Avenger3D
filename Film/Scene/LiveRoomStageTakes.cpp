#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomCast.h"

// The assembled live room, from its corners, in each of its uses, and where five
// of the film's setups were filmed, without people; then the people, each at a
// setup of theirs.
namespace Avenger
{
namespace
{
using Sets::fromBible;

template <LiveRoomUse use>
void usedFor(double, StagePose& pose)
{
    useLiveRoom(pose, liveRoomStage(), use);
}

// ------------------------------------------------------------ the whole room

// By the cupboards, towards the grey door.
CameraPose wideA(double)
{
    return {.eye = fromBible(4.05f, 1.95f, 1.85f),
            .target = fromBible(6.f, 0.85f, 4.2f),
            .fieldOfView = 66.f};
}

// By the grey door, towards the birch one.
CameraPose wideB(double)
{
    return {.eye = fromBible(6.75f, 1.95f, 4.85f),
            .target = fromBible(4.6f, 0.9f, 2.6f),
            .fieldOfView = 66.f};
}

void put(StagePose& pose, const MicrophoneRig& rig, const LiveRoomSpot& spot)
{
    placeMicrophone(pose, rig, {.mouth = spot.mouth, .facing = spot.facing()});
}

// Half of the singer's things at once, each where it is by default, and the
// other half.
void vocalThingsA(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    const auto& microphones = room.microphones;
    const auto& positions = room.positions;
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    put(pose, microphones.silverSlung, positions.vocalWindow);
    put(pose, microphones.silverHanging, positions.vocalDoor);
    put(pose, microphones.darkTilted, positions.vocalWindowNorth);
    put(pose, microphones.darkUpright, positions.vocalCorner);
    pose.show(room.musicStand.root);
    placeTabletAtWindow(pose, room, Props::TabletArt::Ember);
}

void vocalThingsB(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    const auto& microphones = room.microphones;
    const auto& positions = room.positions;
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    put(pose, microphones.silverUpright, positions.vocalBanner);
    put(pose, microphones.silverEndOn, positions.vocalWindow);
    put(pose, microphones.darkLevel, positions.vocalFoam);
    put(pose, microphones.pencil, positions.vocalCorner);
    pose.show(room[Props::TabletArt::Sky].root);

    for (auto node: {room.held.guitarHold, room.held.pick})
        pose.show(node);
}

// ------------------------------------------------------------- five setups

// Shot 112, drummer/kit-high-front-left. Solved from the outlines of the drum
// heads and the splash in the picture.
CameraPose drumsFrontLeft(double)
{
    return {.eye = fromDrumKit({0.907f, 1.991f, 0.713f}),
            .target = fromDrumKit({0.277f, 1.225f, 0.58f}),
            .roll = -4.7f,
            .fieldOfView = 32.2f};
}

// Shot 076, guitarist/standing-front-full, of which the panel shows the middle
// 32% of the width. Solved from the amplifier, the sockets, the wall's foot and
// the guitarist.
CameraPose guitarByAmp(double)
{
    return {.eye = fromBible(5.55f, 1.83f, 2.17f),
            .target = fromBible(5.55f, 1.445f, 3.09f),
            .fieldOfView = 40.f};
}

// Shot 116, vocalist/front-window. The window's size and place in the picture
// give the camera, and it the singer's.
CameraPose singerAtWindow(double)
{
    return {.eye = fromBible(5.5f, 1.375f, 3.46f),
            .target = fromBible(3.75f, 1.375f, 3.46f),
            .fieldOfView = 45.f};
}

void atWindow(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    placeMicrophone(pose,
                    room.microphones.silverSlung,
                    {.mouth = room.positions.vocalWindow.mouth,
                     .facing = {1.f, -0.25f, -0.85f},
                     .distance = 0.13f});
}

// Shot 094, vocalist/front-music-stand, the middle 32% of the width.
CameraPose singerWithMusicStand(double)
{
    return {.eye = fromBible(5.55f, 1.2f, 4.56f),
            .target = fromBible(3.75f, 1.2f, 4.56f),
            .fieldOfView = 55.f};
}

void withMusicStand(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    const auto& singer = room.positions.vocalWindowNorth;
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    placeMicrophone(pose,
                    room.microphones.darkTilted,
                    {.mouth = singer.mouth, .facing = {1.f, -0.35f, -0.2f}});
    pose.show(room.musicStand.root);
}

// Shot 091, the second panel, vocalist/low-front-navy-close: from below, the
// silver microphone large in front. The bright strip at the right is the window's
// upper edge, which the singer hides on the left.
CameraPose lowBehindMicrophone(double)
{
    return {.eye = fromBible(5.15f, 1.2f, 3.3f),
            .target = fromBible(4.15f, 1.83f, 3.3f),
            .fieldOfView = 60.f};
}

void lowSinger(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::VocalBacklit);
    placeMicrophone(pose,
                    room.microphones.silverSlung,
                    {.mouth = fromBible(4.6f, 1.47f, 3.27f),
                     .facing = {1.f, -0.3f, -0.1f},
                     .distance = 0.2f});
}

// ---------------------------------------------------------------- the people

// Shot 010, drummer/kit-head-height-front-left, with the camera of its take.
CameraPose drummerFrontLeft(double filmTime)
{
    return findTake("drummer/kit-head-height-front-left")->camera(filmTime);
}

void drummerSeated(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    seatDrummer(pose, room);
}

// Shot 116 again, with him.
void singerInWindow(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    auto singer = standSinger(
        pose,
        room,
        {.spot = room.positions.vocalWindow, .mouth = room.positions.vocalWindow.mouth});
    bringMicrophone(pose,
                    room,
                    room.microphones.silverSlung,
                    singer,
                    {.toHisLeft = 52.f, .down = 14.f});
    placeTabletAtWindow(pose, room, Props::TabletArt::Ember);
}

// Shot 027, vocalist/profile-left-low, of which the panel shows the right 64%.
LiveRoomSpot profileSpot()
{
    return liveRoomStage().positions.vocalFoam;
}

CameraPose singerProfile(double)
{
    auto spot = profileSpot();
    auto face = Vec3 {spot.feet.x, 1.5f, spot.feet.z};
    auto toHisLeft = turnY(spot.headingDegrees) * Vec3 {1.f, 0.f, 0.f};
    return {.eye = face + toHisLeft * 0.4f + spot.facing() * 0.12f + Vec3 {0.f, -0.24f, 0.f},
            .target = face + spot.facing() * 0.12f + Vec3 {0.f, 0.02f, 0.f},
            .roll = 7.f,
            .fieldOfView = 50.f};
}

void singerInProfile(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    auto spot = profileSpot();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    auto singer = standSinger(pose,
                              room,
                              {.spot = spot,
                               .lean = 14.f,
                               .mouth = Vec3 {spot.feet.x, 1.45f, spot.feet.z}
                                        + spot.facing() * 0.12f});
    bringMicrophone(pose,
                    room,
                    room.microphones.darkUpright,
                    singer,
                    {.down = 15.f, .distance = 0.12f});
}

// Shot 108, vocalist/full-body-high, the left 35% of the width.
CameraPose singerWhole(double)
{
    const auto& spot = liveRoomStage().positions.vocalCorner;
    auto from = turnY(spot.headingDegrees + 38.f) * Vec3 {0.f, 0.f, 2.1f};
    return {.eye = spot.feet + from + Vec3 {0.f, 1.85f, 0.f},
            .target = spot.feet + Vec3 {0.f, 0.95f, 0.f},
            .fieldOfView = 50.f};
}

void singerArmsOpen(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Vocal);
    auto singer = standSinger(pose,
                              room,
                              {.spot = room.positions.vocalCorner,
                               .lean = -5.f,
                               .chinUp = 8.f});
    bringMicrophone(pose,
                    room,
                    room.microphones.darkUpright,
                    singer,
                    {.down = 24.f, .distance = 0.24f});
    openArms(room, singer.pose);
    singer.pose.face = Characters::expression(Characters::Expression::Scream);
    showSinger(pose, room, singer.pose);
}

// Shot 076 again, with him.
void guitaristStanding(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Guitar);
    standGuitarist(pose, room, {.spot = room.positions.guitarByAmp});
}

CameraPose guitaristSeatedView(double)
{
    const auto& spot = liveRoomStage().positions.guitarByWindow;
    return {.eye = spot.feet + turnY(spot.headingDegrees + 12.f) * Vec3 {0.f, 1.35f, 1.7f},
            .target = spot.feet + Vec3 {0.f, 0.8f, 0.f},
            .fieldOfView = 48.f};
}

void guitaristSeated(double, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Guitar);
    seatGuitarist(pose, room, {.spot = room.positions.guitarByWindow});
}

Look wideLook()
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = 1.2f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("stages/live-room-wide-a",
                     liveRoomStageId,
                     usedFor<LiveRoomUse::Drums>,
                     wideA,
                     liveRoomLook(LiveRoomUse::Drums))
AVENGER_TAKE_BLOCKED(
    "stages/live-room-wide-b", liveRoomStageId, vocalThingsA, wideB, wideLook())

AVENGER_TAKE_BLOCKED("stages/live-room-use-drums",
                     liveRoomStageId,
                     usedFor<LiveRoomUse::Drums>,
                     wideB,
                     liveRoomLook(LiveRoomUse::Drums))
AVENGER_TAKE_BLOCKED("stages/live-room-use-guitar",
                     liveRoomStageId,
                     usedFor<LiveRoomUse::Guitar>,
                     wideA,
                     liveRoomLook(LiveRoomUse::Guitar))
AVENGER_TAKE_BLOCKED("stages/live-room-use-vocal",
                     liveRoomStageId,
                     vocalThingsB,
                     wideA,
                     liveRoomLook(LiveRoomUse::Vocal))
AVENGER_TAKE_BLOCKED("stages/live-room-use-vocal-backlit",
                     liveRoomStageId,
                     usedFor<LiveRoomUse::VocalBacklit>,
                     wideB,
                     liveRoomLook(LiveRoomUse::VocalBacklit))

AVENGER_TAKE_BLOCKED("stages/live-room-shot-112",
                     liveRoomStageId,
                     usedFor<LiveRoomUse::Drums>,
                     drumsFrontLeft,
                     liveRoomLook(LiveRoomUse::Drums))
AVENGER_TAKE_BLOCKED("stages/live-room-shot-076",
                     liveRoomStageId,
                     usedFor<LiveRoomUse::Guitar>,
                     guitarByAmp,
                     liveRoomLook(LiveRoomUse::Guitar))
AVENGER_TAKE_BLOCKED("stages/live-room-shot-116",
                     liveRoomStageId,
                     atWindow,
                     singerAtWindow,
                     liveRoomLook(LiveRoomUse::Vocal))
AVENGER_TAKE_BLOCKED("stages/live-room-shot-094",
                     liveRoomStageId,
                     withMusicStand,
                     singerWithMusicStand,
                     liveRoomLook(LiveRoomUse::Vocal))
AVENGER_TAKE_BLOCKED("stages/live-room-shot-091",
                     liveRoomStageId,
                     lowSinger,
                     lowBehindMicrophone,
                     liveRoomLook(LiveRoomUse::VocalBacklit))

AVENGER_TAKE_BLOCKED("stages/live-room-drummer",
                     liveRoomStageId,
                     drummerSeated,
                     drummerFrontLeft,
                     liveRoomLook(LiveRoomUse::Drums))
AVENGER_TAKE_BLOCKED("stages/live-room-singer-window",
                     liveRoomStageId,
                     singerInWindow,
                     singerAtWindow,
                     liveRoomLook(LiveRoomUse::Vocal))
AVENGER_TAKE_BLOCKED("stages/live-room-singer-profile",
                     liveRoomStageId,
                     singerInProfile,
                     singerProfile,
                     liveRoomLook(LiveRoomUse::Vocal))
AVENGER_TAKE_BLOCKED("stages/live-room-singer-arms-open",
                     liveRoomStageId,
                     singerArmsOpen,
                     singerWhole,
                     liveRoomLook(LiveRoomUse::Vocal))
AVENGER_TAKE_BLOCKED("stages/live-room-guitarist-standing",
                     liveRoomStageId,
                     guitaristStanding,
                     guitarByAmp,
                     liveRoomLook(LiveRoomUse::Guitar))
AVENGER_TAKE_BLOCKED("stages/live-room-guitarist-seated",
                     liveRoomStageId,
                     guitaristSeated,
                     guitaristSeatedView,
                     liveRoomLook(LiveRoomUse::Guitar))
} // namespace Avenger
