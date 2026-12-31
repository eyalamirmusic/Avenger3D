#include "Film/Core/Take.h"
#include "Film/Stages/LiveRoomStage.h"
#include "Film/Takes/Drummer/CloseKitLight.h"
#include "Film/Takes/Drummer/WideKitDrummer.h"

#include <vector>

// Shots 024 and 025: another session. One cymbal, the rolled-up carpet and a music
// stand in the corner by the sockets; the kit is not there.
namespace Avenger
{
namespace
{
constexpr auto pitch = -15.f;
constexpr auto fieldOfView = 40.f;

// East of north, the way the camera looks: +X of -Z.
constexpr auto heading = 18.f;

// The way the drummer faces, against the camera: 0 is into it, -90 to image left.
constexpr auto towardsTheRide = -68.f;

Quat facingCamera()
{
    return turnY(-heading);
}

Vec3 eye()
{
    // North of the middle of the room, 1.5 m from the socket wall.
    return liveRoomStage().positions.vocalFoam.feet + Vec3 {0.35f, 1.5f, -0.35f};
}

// So far ahead of the camera, level, and to its right; at this height.
Vec3 ahead(float distance, float right, float height)
{
    auto point = eye() + facingCamera() * Vec3 {right, 0.f, -distance};
    return {point.x, height, point.z};
}

CameraPose camera(double)
{
    return {.eye = eye(),
            .target = eye() + facingCamera() * (turnX(pitch) * Vec3 {0.f, 0.f, -1.f}),
            .fieldOfView = fieldOfView};
}

TRS ridePlace()
{
    return at(ahead(0.91f, -0.32f, 1.18f),
              facingCamera() * turnX(14.f)
                  * Quat::fromAxisAngle({0.f, 0.f, 1.f}, -0.2f));
}

// The ride alone of the whole kit.
void showOnlyTheRide(StagePose& pose, const LiveRoomStage& room)
{
    const auto& nodes = findStage(liveRoomStageId)->getModel().nodes;
    auto ride = room.drumKit[Props::Cymbal::Ride].cymbal;

    for (auto parent: {room.drums, room.drumKit.root})
        for (auto child: nodes[parent.index].children)
            if (child != ride.index && child != room.drumKit.root.index)
                pose.hide({child});

    pose.place(room.drums, {});
    pose.place(ride, ridePlace());
}

// At the right of the picture, turned to the cymbal, his eyes at 84% across and 21%
// down. His feet, far below the picture, are not on the floor.
Characters::FigurePose drummerByTheRide(const LiveRoomStage& room)
{
    const auto& figure = room.performers.drummer;
    auto drummer = Characters::standAt(figure,
                                       {.position = ahead(0.765f, 0.4f, 0.f),
                                        .facing = towardsTheRide - heading,
                                        .lean = 4.f});
    Characters::dress(drummer, Characters::CastMember::Drummer, "blue-plain");

    auto points = Characters::pointsOf(figure, drummer);
    auto eyes = (points.eyes[0] + points.eyes[1]) * 0.5f;
    drummer.place.translation =
        drummer.place.translation + ahead(0.765f, 0.29f, 1.46f) - eyes;
    return drummer;
}

// The left stick rests on the near edge, but for a tap in each shot.
std::vector<Performance::DrumHit> taps()
{
    auto taps = std::vector<Performance::DrumHit> {};

    for (auto time: {32.65, 33.02, 33.28, 33.68, 34.08, 34.50, 34.88, 35.45, 35.85})
        taps.push_back({time, Characters::Side::Right, Performance::DrumVoice::Ride, 0.5f});

    for (auto time: {32.97, 34.72})
        taps.push_back({time, Characters::Side::Left, Performance::DrumVoice::Ride, 0.4f});

    return taps;
}

void tapTheRide(StagePose& pose, const LiveRoomStage& room, double filmTime)
{
    auto played = Performance::playDrums(
        room.performers.drummer,
        room.drumKit,
        {},
        drummerByTheRide(room),
        filmTime,
        {.passages = {{.from = 32.0, .to = 36.5, .style = Performance::DrumStyle::Rest}},
         .hits = taps(),
         .looks = {{.from = 33.f, .to = 33.95f, .point = ahead(0.f, -0.3f, 1.45f)}},
         .faces = {{.from = 32.0,
                    .to = 36.5,
                    .expression = Characters::Expression::Smile,
                    .amount = 0.4f}},
         .loneCymbal = ridePlace()},
        pose);
    WideKit::showPlaying(pose, played, WideKit::LeftGrip::Open);
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& room = liveRoomStage();
    useLiveRoom(pose, room, LiveRoomUse::Drums);
    pose.hide(room.room.dressing.yellowTag);
    showOnlyTheRide(pose, room);

    constexpr auto coolWhite = Vec3 {0.92f, 0.95f, 1.f};
    CloseKit::whitenLights(pose, room, coolWhite);

    // Mostly on the cymbal and the wall, he at its edge: his skin and shirt are so
    // much paler than those.
    pose.scaleLight(room.room.lights.drums, 0.6f);
    CloseKit::addLamp(pose,
                      room,
                      ahead(-1.2f, -0.5f, 2.2f),
                      ahead(1.1f, -0.8f, 1.1f),
                      2.5f,
                      coolWhite);

    // The bright ceiling of that session, which the brass reflected. Times its own
    // yellow.
    pose.setGlow(room.drumKit.brass, {0.40f, 0.50f, 0.62f});

    auto carpet = pose.rest(room.room.dressing.carpetRoll);
    carpet.translation = ahead(1.3f, -0.035f, 0.f);
    carpet.scale = {0.8f, 0.83f, 0.8f};
    pose.place(room.room.dressing.carpetRoll, carpet);
    pose.show(room.room.dressing.carpetRoll);

    // Raised, its top just in the picture under the cymbal.
    pose.place(room.amplifierCorner, at(ahead(1.12f, -0.33f, 0.25f), facingCamera()));

    // Smaller and higher than it was built; its feet are out of the picture.
    pose.place(room.musicStand.root,
               at(ahead(1.2f, 0.07f, 0.47f),
                  facingCamera() * turnZ(-7.f) * turnY(-32.f),
                  0.8f));
    pose.show(room.musicStand.root);
    pose.hide(room[Props::TabletArt::Mist].root);

    placeMicrophone(pose,
                    room.microphones.pencil,
                    {.mouth = ahead(0.75f, -0.25f, 1.28f),
                     .facing = facingCamera() * Vec3 {-1.f, 0.4f, -0.2f},
                     .distance = 0.02f});
    pose.hide(room.microphones.pencil.parts.popFilter.root);

    tapTheRide(pose, room, filmTime);
}

Look look()
{
    auto look = liveRoomLook(LiveRoomUse::Drums);
    look.exposure = 2.2f;
    look.environmentIntensity *= 0.6f;
    look.grade.saturation = 0.6f;
    look.grade.tint = {0.97f, 0.99f, 1.04f};
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED(
    "drummer/cymbal-tap-blue-shirt", liveRoomStageId, blocking, camera, look())
} // namespace Avenger
