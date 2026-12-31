#include "Film/Takes/Bassist/BassistBehind.h"
#include "Film/Takes/Bassist/BassShot.h"

// Shot 061: from the front at chest height, the foam wall behind him, the piano's
// end at the right.
namespace Avenger
{
namespace
{
constexpr auto shot = BassShot {.bass = {-0.0092f, 0.8647f, 0.2046f},
                                .yaw = 82.7f,
                                .lean = -27.2f,
                                .rise = 26.2f,
                                .eye = {0.7699f, 1.0055f, -0.0546f},
                                .target = {-0.229f, 1.0358f, -0.0908f},
                                .roll = -1.8f,
                                .fieldOfView = 33.8f};

CameraPose camera(double)
{
    return shot.camera(bassSpotAtSofa());
}

void blocking(double filmTime, StagePose& pose)
{
    useLights(pose, controlRoomStage(), ControlRoomLights::General);
    shot.placeInstrument(pose, bassSpotAtSofa());

    // The piano comes further into the picture than from its usual place.
    pose.shift(controlRoomStage().piano.root, {0.f, 0.f, 0.55f});

    // The top of his head is cut off. He looks at his left hand and smiles, and
    // bows to the neck in the middle of the shot.
    playBehindBass(pose,
                   filmTime,
                   {.lean = 17.f,
                    .alongNeck = 0.17f,
                    .highestSeat = 0.64f,
                    .headDown = 14.f,
                    .playing = {.frets = {3.f, 7.f},
                                .pluckAt = 0.8f,
                                .moments = {{.act = Performance::BassAct::Smile,
                                             .from = 76.4,
                                             .to = 79.2,
                                             .amount = 0.7f},
                                            {.act = Performance::BassAct::Bow,
                                             .from = 77.1,
                                             .to = 78.3,
                                             .amount = 0.6f}}}});
}
} // namespace

AVENGER_TAKE_BLOCKED("bassist/seated-front", controlRoomStageId, blocking, camera, bassShotLook(ControlRoomLights::General, 1.15f, 0.7f))
} // namespace Avenger
