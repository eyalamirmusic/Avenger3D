#pragma once

#include "Film/Characters/BodyIK.h"
#include "Film/Performance/Drums.h"
#include "Film/Stages/LiveRoomCast.h"

#include <algorithm>
#include <optional>

// The drummer of the close views of the snare: seated, playing in time with the
// track, both sticks in his hands. The left one he holds the traditional way, the
// palm up and the stick between thumb and index finger.
namespace Avenger::CloseKit
{
// 0 before, 1 after.
inline float eased(double t, double from, double to)
{
    auto x = std::clamp(static_cast<float>((t - from) / (to - from)), 0.f, 1.f);
    return x * x * (3.f - 2.f * x);
}

// How a hand's stick lies on the snare, against the way the performance has them.
struct SnareHand
{
    // Metres along the head, in the kit's space: x to his left, z away from him.
    float toLeft = 0.f;
    float away = 0.f;

    // Degrees to his left, about where the stick lands.
    float turn = 0.f;

    // Degrees that the hand is higher about the tip.
    float steeper = 0.f;
};

struct SnareHands
{
    SnareHand right;
    SnareHand left;

    // Instead of all that, in the stage's space.
    std::optional<TRS> rightStick;
    std::optional<TRS> leftStick;

    // The left hand holds its stick as the right one does, the palm down.
    bool isLeftOverhand = false;
};

// Against how the stage seats him.
struct Seating
{
    // Metres that hips and torso are nearer to the kit; the feet stay.
    float forward = 0.f;

    // Degrees that the left toes point further outwards, about the ball.
    float leftToesOut = 0.f;

    // How far out the left knee leans, against the foot's own place.
    float leftKneeOut = 1.35f;
};

// Degrees and metres. The tip is in the kit's space.
struct StickOnHead
{
    Vec3 tip;

    // 0 points away from him, 90 to his left.
    float heading = 0.f;

    // Below level, when it lies on the head.
    float pitch = 9.f;

    // How far the tip is up from there, about the hand, and the hand itself.
    float lift = 0.f;
    float handUp = 0.f;
};

inline TRS stickOnHead(const StickOnHead& stick)
{
    const auto& room = liveRoomStage();
    auto heading = turnY(room.positions.drummer.headingDegrees + stick.heading);
    auto reach = room.held.sticks.right.reach;
    auto grip = fromDrumKit(stick.tip)
                - heading * turnX(stick.pitch) * Vec3 {0.f, 0.f, reach}
                + Vec3 {0.f, stick.handUp, 0.f};
    return at(grip, heading * turnX(stick.pitch - stick.lift));
}

inline TRS movedOnSnare(const TRS& stick, Characters::Side side, const SnareHand& hand)
{
    const auto& room = liveRoomStage();
    const auto& head = room.drumKit[Props::Drum::Snare].head;
    auto aside = side == Characters::Side::Left ? 0.034f : -0.034f;
    auto inStage = [](const Vec3& way) { return fromDrumKit(way) - fromDrumKit({}); };

    auto normal = normalize(inStage(head.normal));
    auto alongHead = [&](const Vec3& way) { return way - normal * dot(way, normal); };
    auto landing = fromDrumKit(head.point) + alongHead(inStage({aside, 0.f, -0.018f}));
    constexpr auto radians = 3.14159265f / 180.f;
    auto turn = Quat::fromAxisAngle(normal, hand.turn * radians);
    auto shift = alongHead(inStage({hand.toLeft, 0.f, hand.away}));
    auto place = landing + shift + turn * (stick.translation - landing);
    auto rotation = turn * stick.rotation;

    auto toTip = rotation * Vec3 {0.f, 0.f, room.held.sticks.right.reach};
    auto down = Quat::fromAxisAngle(normalize(cross(normal, toTip)),
                                    hand.steeper * radians);
    return at(place + toTip - down * toTip, down * rotation);
}

// The left hand under the stick, its frame as stickInHand() has it.
inline TRS stickInOpenHand(const Characters::HandSkeleton& skeleton)
{
    // Nearer to the butt than the other hand has it.
    auto along = normalize(Vec3 {0.82f, -0.42f, 0.40f});
    return at(Vec3 {-0.030f, -0.014f, 0.070f} * skeleton.scale + along * 0.05f,
              Characters::handTurn(along, {1.f, 0.f, 0.f}));
}

inline Characters::HandPose openStickHand()
{
    auto pose = Characters::HandPose {};
    pose.fingers = {Characters::FingerPose {{24.f, 34.f, 18.f}, 2.f},
                    Characters::FingerPose {{34.f, 42.f, 24.f}, 0.f},
                    Characters::FingerPose {{58.f, 62.f, 30.f}, -1.f},
                    Characters::FingerPose {{64.f, 64.f, 32.f}, -2.f}};
    pose.thumb = {.opposition = 34.f, .spread = 20.f, .curl = {0.f, 12.f, 14.f}};
    return pose;
}

// The foot turns about its ball, which stays on the pedal.
inline void turnLeftFoot(Characters::FigurePose& played, const Seating& seating)
{
    const auto& figure = liveRoomStage().performers.drummer;
    const auto& skeleton = figure.body.skeleton;
    auto joints = Characters::placementsOf(skeleton, played.body);
    const auto& foot = joints[Characters::indexOf(Characters::Joint::LeftFoot)];

    auto toBody = played.place.rotation.conjugate();
    auto ball = toBody
                * (Characters::pointsOf(figure, played).soles[0].translation
                   - played.place.translation);
    auto fromAnkle = foot.rotation.conjugate() * (ball - foot.translation);
    fromAnkle.y = 0.f;

    auto turn = turnY(seating.leftToesOut) * foot.rotation;
    Characters::placeFoot(skeleton,
                          played.body,
                          Characters::Side::Left,
                          {.position = ball - turn * fromAnkle,
                           .rotation = turn,
                           .kneeHint = Vec3 {seating.leftKneeOut * ball.x, 1.1f, 0.6f}});
}

inline void drum(StagePose& pose,
                 double filmTime,
                 const DrummerPlace& place = {},
                 const Performance::DrumsPlaying& how = {},
                 const SnareHands& hands = {},
                 const Seating& seating = {})
{
    using Characters::Side;
    const auto& room = liveRoomStage();
    const auto& figure = room.performers.drummer;
    auto kitPlace =
        at(fromDrumKit({}), turnY(room.positions.drummer.headingDegrees));

    auto seated = drummerAtKit(room, place);
    seated.place.translation = seated.place.translation
                               + kitPlace.rotation * Vec3 {0.f, 0.f, seating.forward};

    auto played = Performance::playDrums(
        figure, room.drumKit, kitPlace, seated, filmTime, how, pose);

    if (seating.leftToesOut != 0.f)
        turnLeftFoot(played, seating);

    // As far as the fingers have let the sticks rock.
    auto right = hands.rightStick.value_or(
        movedOnSnare(Performance::drumStickIn(figure, played, Side::Right),
                     Side::Right,
                     hands.right));
    auto left = hands.leftStick.value_or(
        movedOnSnare(Performance::drumStickIn(figure, played, Side::Left),
                     Side::Left,
                     hands.left));

    // The arm takes all of it, the fingers stay closed.
    auto rightInHand = Characters::stickInHand(figure.right.skeleton);
    played.right = Characters::stickHand(figure.right.skeleton);
    Characters::holdAt(
        figure, played, Side::Right, right, rightInHand, {.elbowRaise = 8.f});

    auto leftInHand = Characters::stickInHand(figure.left.skeleton);
    played.left = Characters::stickHand(figure.left.skeleton);

    if (!hands.isLeftOverhand)
    {
        // The palm turns up about the stick.
        constexpr auto palmUp = 35.f;
        auto level = Characters::handTurn(left.rotation * Vec3 {0.f, 0.f, 1.f},
                                          {0.f, -1.f, 0.f});
        left.rotation = level * turnZ(palmUp);
        leftInHand = stickInOpenHand(figure.left.skeleton);
        played.left = openStickHand();
    }

    Characters::holdAt(
        figure, played, Side::Left, left, leftInHand, {.elbowRaise = 8.f});

    showDrummer(pose, room, played);
    pose.place(room.held.rightStickHold,
               Characters::heldIn(figure, played, Side::Right, rightInHand));
    pose.place(room.held.leftStickHold,
               Characters::heldIn(figure, played, Side::Left, leftInHand));
}
} // namespace Avenger::CloseKit
