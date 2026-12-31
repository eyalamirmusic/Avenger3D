#include "Film/Takes/Bassist/BassistBehind.h"
#include "Film/Takes/Bassist/BassShot.h"

#include <cmath>

// Shots 097 to 100: he walks through a standing picture of the shelf corner, from
// the birch door to the right, playing. One walk over all four shots.
namespace Avenger
{
namespace
{
// The shelf and the panels were seen from outside the model's room, through the
// entrance wall.
constexpr auto eye = Vec3 {1.984f, 1.175f, 0.885f};
constexpr auto target = Vec3 {2.571f, 1.157f, 0.076f};

// Metres from the lens to him.
constexpr auto away = 1.2f;

// He is shorter in the footage than our bassist; his feet are never seen.
constexpr auto sunk = 0.06f;

CameraPose camera(double)
{
    return {.eye = eye, .target = target, .fieldOfView = 39.5f};
}

// On the floor, so that he is at this share of the panel's width, which is 0.924
// of the picture's height.
Vec3 spotAt(float across, float nearer = 0.f)
{
    auto forward = normalize(Vec3 {target.x - eye.x, 0.f, target.z - eye.z});
    auto right = Vec3 {-forward.z, 0.f, forward.x};
    auto distance = away - nearer;
    auto perHeight = 2.f * std::tan(0.5f * 39.5f / 57.29578f);
    auto spot = eye + forward * distance + right * ((across - 0.5f) * 0.924f * perHeight * distance);
    return {spot.x, 0.f, spot.z};
}

Performance::BassWalk walk()
{
    return {.path = {{127.8, spotAt(0.12f), 16.f},
                     {128.6, spotAt(0.19f), 16.f},
                     {129.3, spotAt(0.42f), 18.f},
                     {129.9, spotAt(0.5f), 17.f},
                     {130.9, spotAt(0.61f), 12.f},
                     {131.3, spotAt(0.8f), 32.f},
                     {131.9, spotAt(1.4f), 54.f}},
            .step = 0.3f};
}

struct Walking
{
    Characters::FigurePose player;
    TRS bass;
};

Walking walking(const ControlRoomStage& stage, double filmTime, StagePose& pose)
{
    const auto& bassist = stage.performers.bassist;
    auto player = Performance::walkWithBass(bassist, walk(), filmTime);
    player.place.translation.y -= sunk;

    auto playing = Performance::BassPlaying {.frets = {2.f, 6.f},
                                             .energy = 0.6f,
                                             .nod = 0.6f,
                                             .look = Performance::BassLook::Ahead,
                                             .isOnStrap = true};
    auto held = Performance::holdBass(bassist,
                                      player,
                                      {.posture = Performance::BassPosture::Standing,
                                       .rise = 36.f,
                                       .tilt = 0.f,
                                       .forwards = 22.f,
                                       .height = -0.04f});
    return {Performance::playBass(bassist, stage.bass, held, player, filmTime, playing, pose),
            Performance::playedBassPlace(bassist, held, player, filmTime, playing)};
}

const auto strap = FittedBassStrap {
    [](const ControlRoomStage& stage, StagePose& scratch)
    {
        auto [player, bass] = walking(stage, 129.3, scratch);
        auto options = Performance::bassStrapOver(
            stage.performers.bassist, player, bass, stage.bass, Props::BassStrapStyle::PlainDark);

        // Grey-brown here, so that it shows on the black shirt.
        options.colour = Vec3 {0.14f, 0.12f, 0.105f};
        return options;
    }};

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    const auto& bassist = stage.performers.bassist;
    useLights(pose, stage, ControlRoomLights::Warm);
    pose.hide(stage.room.entranceWall);
    pose.hide(stage.stool.root);
    pose.hide(stage.amp.root);
    pose.hide(stage.keyboard.root);
    pose.show(stage.bass.root);

    auto [player, bass] = walking(stage, filmTime, pose);
    showBassist(pose, player, {});
    strap.wear(pose, player, bass);
    applyFigurePose(pose, bassist, player);
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/standing-walk", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::Warm, 0.95f, 0.75f))
} // namespace Avenger
