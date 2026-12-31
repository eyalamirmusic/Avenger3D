#include "Film/Performance/Keys.h"
#include "Film/Stages/ControlRoomCast.h"
#include "Film/Takes/Keys/KeyboardShot.h"

#include <algorithm>

// Shots 011 and 016 to 018, the last three turned a quarter by the timeline:
// from beyond the panel at the bass end, heavily rolled, to the sofa.
namespace Avenger
{
namespace
{
using namespace Performance;

constexpr auto shot = KeyboardShot {.place = KeyboardPlace::Sofa,
                                    .keyTopHeight = seatedKeyHeight,
                                    .moved = {0.149f, 0.f, -0.032f},
                                    .turned = -9.2f,
                                    .eye = {-0.376f, 0.578f, -0.623f},
                                    .target = {0.036f, 0.239f, 0.182f},
                                    .roll = -35.6f,
                                    .fieldOfView = 51.5f};

CameraPose camera(double)
{
    return shot.camera();
}

// Into the lens all the time: clenched teeth, then a shout, in both uses.
KeysPlaying playing()
{
    using Characters::Expression;
    auto lens = shot.camera().eye;

    auto how =
        KeysPlaying {.left = {.keys = {23.f, 27.f}, .part = KeysPart::Chords},
                     .right = {.keys = {31.f, 35.f}, .part = KeysPart::Chords},
                     .bodyMoments = {{.from = 16.5,
                                      .to = 27.5,
                                      .look = lens,
                                      .chest = 0.15f,
                                      .sideways = -4.f,
                                      .shake = 0.35f},
                                     {.from = 16.5, .to = 18.85, .face = Expression::Snarl},
                                     {.from = 18.6, .to = 20.5, .face = Expression::Scream},
                                     {.from = 23.0, .to = 24.7, .face = Expression::Scream},
                                     {.from = 24.5, .to = 27.5, .face = Expression::Snarl}},
                     .bend = 0.f,
                     .headbang = 0.7f,
                     .glances = 0.f};

    // Read off the footage: where the head is thrown down.
    for (auto low: {17.5, 18.06, 18.66, 19.16, 23.95, 24.61, 25.28})
        how.bodyMoments.push_back(
            {.from = low - 0.24, .to = low + 0.24, .bend = 10.f, .ease = 0.24});

    return how;
}

void blocking(double filmTime, StagePose& pose)
{
    const auto& stage = controlRoomStage();
    useLights(pose, stage, ControlRoomLights::General);
    shot.placeInstrument(pose);
    dressSofa(pose, stage, SofaDressing::BagAndMicrophone);
    pose.shift(stage.sofaDressings[static_cast<std::size_t>(SofaDressing::BagAndMicrophone)], {0.3f, 0.f, 0.f});
    pose.hide(stage.bench.root);
    pose.hide(stage.room.greenBasket);

    static const auto how = playing();
    auto keyboard = shot.keyboard();
    keyboard.translation.y += shot.keyTopHeight - stage.keyboard.keyTopHeight;
    const auto& player = stage.performers.keys;

    // Just off the chair, which stays behind him: he sits on a higher one, and
    // then it goes back to where it is seen.
    constexpr auto offTheChair = Vec3 {0.f, 0.17f, 0.f};
    auto chair = shot.seat(0.9f, 0.f, 0.09f);
    pose.place(stage.officeChair.root, at(chair.translation + offTheChair, chair.rotation));
    auto base = atKeyboard(pose,
                           stage,
                           {.distance = 0.54f,
                            .towardsBass = -0.23f,
                            .lean = 3.f,
                            .seat = ControlRoomSeat::OfficeChair,
                            .bringSeat = false});
    pose.place(stage.officeChair.root, chair);

    auto played = playKeys(player, stage.keyboard, keyboard, base, filmTime, how, pose);

    for (auto& lid: played.face.lids)
        lid = std::max(lid, 0.35f);

    applyFigurePose(pose, player, played);
}

Look look()
{
    return keyboardShotLook(ControlRoomLights::General);
}
} // namespace

AVENGER_TAKE_BLOCKED("keys/sofa-front-left-canted", controlRoomStageId, blocking, camera, look())
} // namespace Avenger
