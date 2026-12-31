#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"
#include "Film/Takes/Keys/ReachingHands.h"

// Shot 085: steeply down over the synthesiser's knobs to the hands, the room
// behind them dark.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Piano,
                                    .keyTopHeight = seatedKeyHeight,
                                    .eye = {0.174f, 0.507f, -0.334f},
                                    .target = {0.185f, -0.142f, 0.29f},
                                    .roll = 30.7f,
                                    .fieldOfView = 19.9f};

CameraPose camera(double)
{
    return shot.camera();
}

// Calm chords; only the hands and the shirt are seen.
KeysPlaying playing()
{
    return {.left = {.keys = {20.f, 24.f}, .part = KeysPart::HeldChords},
            .right = {.keys = {29.5f, 34.5f}, .part = KeysPart::HeldChords},
            .bend = 2.f,
            .headbang = 0.1f,
            .glances = 0.f};
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::Pool);
    shot.placeInstrument(pose);

    static const auto how = playing();
    auto base = atKeyboard(pose, stage, {.distance = 0.68f, .towardsBass = -0.16f, .lean = 3.f});
    playReaching(pose, shot, base, filmTime, how, 0.03f);
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::Pool);
    look.exposure *= 0.68f;
    look.environmentIntensity *= 1.6f;
    look.grade.saturation *= 0.85f;

    // The one wide lamp leaves blotches on the keys and steps on the skin with
    // shadow maps; the hands move too little for traced shadows to trail.
    look.tracedShadows = true;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/hands-synth-knobs-dark", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
