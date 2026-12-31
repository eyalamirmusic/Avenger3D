#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

#include <algorithm>
#include <array>
#include <cmath>

// Shots 123, 127 and 130: one locked camera opposite the player, the sofa behind
// him, cropped three ways by the timeline.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Sofa,
                                    .keyTopHeight = standingKeyHeight,
                                    .moved = {0.449f, 0.f, 0.204f},
                                    .turned = 41.7f,
                                    .eye = {0.599f, 0.561f, -0.946f},
                                    .target = {0.316f, 0.298f, -0.133f},
                                    .roll = -13.1f,
                                    .fieldOfView = 43.4f};

CameraPose camera(double)
{
    return shot.camera();
}

// Read off the footage: where the head is thrown down in 123.
constexpr auto headLows = std::array {159.4, 160.03, 160.56};

// 1 there, and 0 from a quarter of a second away.
float dipAt(double filmTime)
{
    auto amount = 0.0;

    for (auto low: headLows)
    {
        auto away = std::min(std::abs(filmTime - low) / 0.25, 1.0);
        amount = std::max(amount, 1.0 - away * away * (3.0 - 2.0 * away));
    }

    return static_cast<float>(amount);
}

// 123: laughing, the hair swinging. 127: only the hands are seen. 130: a stern
// look at the keys, the left hand a fist beside the face, the right one lifted
// off the keys as the picture fades.
KeysPlaying playing()
{
    using Characters::Expression;
    using Characters::Side;

    auto how = KeysPlaying {.left = {.keys = {25.f, 29.f}, .part = KeysPart::Chords},
                            .right = {.keys = {32.f, 36.f}, .part = KeysPart::Chords},
                            .handMoments = {{.side = Side::Left,
                                             .from = 168.5,
                                             .to = 172.0,
                                             .action = HandAction::Fist},
                                            {.side = Side::Right,
                                             .from = 170.55,
                                             .to = 172.0,
                                             .action = HandAction::Lift,
                                             .ease = 0.7}},
                            .bodyMoments = {{.from = 158.0,
                                             .to = 162.0,
                                             .look = shot.camera().eye,
                                             .face = Expression::Laugh,
                                             .bend = 6.f,
                                             .sideways = 9.f,
                                             .shake = 0.5f},
                                            {.from = 168.5,
                                             .to = 172.0,
                                             .look = shot.inStage({0.4f, 0.2f, -0.5f}),
                                             .sideways = 13.f},
                                            {.from = 170.25,
                                             .to = 172.0,
                                             .bend = -4.f,
                                             .sideways = 6.f,
                                             .ease = 0.4}},
                            .posture = KeysPosture::Standing,
                            .bend = 2.f,
                            .headbang = 0.5f,
                            .glances = 0.f,
                            .faceAmount = 0.8f};

    // The right hand is one or two keys higher than in 127.
    how.passages = {
        {.from = 158.0,
         .to = 162.0,
         .right = HandPart {.keys = {33.f, 37.f}, .part = KeysPart::Chords}},
        {.from = 168.0,
         .to = 172.0,
         .right = HandPart {.keys = {34.f, 38.f}, .part = KeysPart::Chords}}};

    for (auto low: headLows)
        how.bodyMoments.push_back(
            {.from = low - 0.24, .to = low + 0.24, .bend = 19.f, .ease = 0.24});

    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::Warm);
    shot.placeInstrument(pose);
    dressSofa(pose, stage, SofaDressing::SoftwareBox);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;

    // Further back and upright in 130, with one hand on the keys.
    auto isLast = filmTime > 168.5;
    auto base = atKeyboard(pose,
                           stage,
                           {.isSeated = false,
                            .distance = isLast ? 0.76f : 0.52f,
                            .towardsBass = isLast ? -0.2f : -0.16f,
                            .lean = isLast ? 3.f : 8.f});

    // Lower than he stands by himself, and up and down with the head in 123, as
    // playKeys() keeps a standing player's height. The feet, out of the picture,
    // go into the floor for it.
    auto isFirst = filmTime < 164.0;
    auto sunk = isLast ? 0.1f : 0.06f;
    base.place.translation.y -= isFirst ? std::lerp(-0.03f, 0.08f, dipAt(filmTime)) : sunk;

    auto played = playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose);

    if (isLast)
        for (auto& lid: played.face.lids)
            lid = std::max(lid, 0.4f);

    applyFigurePose(pose, player, played);
}

Look look()
{
    auto look = keyboardShotLook(ControlRoomLights::Warm);
    look.exposure *= 0.92f;
    look.grade.saturation *= 0.85f;
    return look;
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/sofa-front-standing", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
