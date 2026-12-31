#pragma once

#include "Film/Performance/Drums.h"
#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Drummer/CloseKitDrummer.h"

// The drummer of the wide views of the kit: seated, playing in time with the
// track, both sticks in his hands.
namespace Avenger::WideKit
{
enum class LeftGrip
{
    // As the right hand.
    Matched,

    // The traditional way, as in the close views: palm up, the stick between
    // thumb and index finger.
    Open
};

// What playDrums() gave, with the sticks as far as the fingers have let them rock.
inline void showPlaying(StagePose& pose,
                        Characters::FigurePose played,
                        LeftGrip grip = LeftGrip::Matched)
{
    using Characters::Side;
    const auto& room = liveRoomStage();
    const auto& figure = room.performers.drummer;
    auto right = Performance::drumStickIn(figure, played, Side::Right);
    auto left = Performance::drumStickIn(figure, played, Side::Left);

    if (grip == LeftGrip::Open)
    {
        constexpr auto palmUp = 35.f;
        auto level = Characters::handTurn(left.rotation * Vec3 {0.f, 0.f, 1.f},
                                          {0.f, -1.f, 0.f});
        left.rotation = level * turnZ(palmUp);
        auto inHand = CloseKit::stickInOpenHand(figure.left.skeleton);
        played.left = CloseKit::openStickHand();
        Characters::holdAt(
            figure, played, Side::Left, left, inHand, {.elbowRaise = 8.f});
        left = Characters::heldIn(figure, played, Side::Left, inHand);
    }

    showDrummer(pose, room, played);
    pose.place(room.held.rightStickHold, right);
    pose.place(room.held.leftStickHold, left);
}

struct Sitting
{
    LeftGrip grip = LeftGrip::Matched;

    // Metres off the stool, in the kit's space: x to his left, z away from him.
    Vec3 moved;
};

inline void drum(StagePose& pose,
                 double filmTime,
                 const DrummerPlace& place = {},
                 const Performance::DrumsPlaying& how = {},
                 const Sitting& sitting = {})
{
    const auto& room = liveRoomStage();
    auto kitPlace =
        at(fromDrumKit({}), turnY(room.positions.drummer.headingDegrees));

    auto seated = drummerAtKit(room, place);
    seated.place.translation =
        seated.place.translation + fromDrumKit(sitting.moved) - fromDrumKit({});

    auto played = Performance::playDrums(room.performers.drummer,
                                         room.drumKit,
                                         kitPlace,
                                         seated,
                                         filmTime,
                                         how,
                                         pose);
    showPlaying(pose, played, sitting.grip);
}
} // namespace Avenger::WideKit
