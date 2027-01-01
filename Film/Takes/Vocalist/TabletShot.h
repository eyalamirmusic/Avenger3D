#pragma once

#include "Film/Core/Take.h"
#include "Film/Performance/Vocals.h"
#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Vocalist/MouthFit.h"

#include <cmath>
#include <numbers>

// The singer with a tablet that shows a picture, laid out by what is measured in
// the footage: where his mouth is in the frame, how far from the lens, and then
// everything else as points of the frame at a depth.
//
// Points of the frame are pixels of a 960x540 copy of the native picture.
namespace Avenger::TabletShot
{
struct View
{
    Vec3 pixel(float x, float y, float depth) const
    {
        auto size = metresPerPixel(depth);
        return eye + forward * depth + right * ((x - 480.f) * size)
               + up * ((270.f - y) * size);
    }

    float metresPerPixel(float depth) const
    {
        return 2.f * depth * std::tan(0.5f * fieldOfView * toRadians) / 540.f;
    }

    CameraPose camera(float handheld = 0.f) const
    {
        return {.eye = eye,
                .target = eye + forward,
                .roll = roll,
                .fieldOfView = fieldOfView,
                .handheld = handheld};
    }

    // Of a thing whose +Z looks into the lens and whose +Y is up in the picture.
    Quat facingLens() const { return turnY(heading + 180.f) * turnX(pitch) * turnZ(-roll); }

    static constexpr auto toRadians = std::numbers::pi_v<float> / 180.f;

    // Degrees: the way it looks about +Y from +Z, up, and as CameraPose::roll.
    float heading = 0.f;
    float pitch = 0.f;
    float roll = 0.f;
    float fieldOfView = 40.f;

    Vec3 eye, right, up, forward;
};

struct ViewPlan
{
    float heading = 0.f;
    float pitch = 0.f;
    float roll = 0.f;
    float fieldOfView = 40.f;

    // A point of the stage, where it is in the frame, and how deep.
    Vec3 point;
    Vec2 pixel;
    float depth = 0.5f;
};

inline View viewOf(const ViewPlan& plan)
{
    auto view = View {.heading = plan.heading,
                      .pitch = plan.pitch,
                      .roll = plan.roll,
                      .fieldOfView = plan.fieldOfView};
    auto axes = view.facingLens();
    view.right = axes * Vec3 {1.f, 0.f, 0.f};
    view.up = axes * Vec3 {0.f, 1.f, 0.f};
    view.forward = axes * Vec3 {0.f, 0.f, -1.f};
    view.eye = plan.point - (view.pixel(plan.pixel.x, plan.pixel.y, plan.depth) - view.eye);
    return view;
}

// The tablet's middle there. `turn` is applied in the tablet's own axes.
inline TRS tabletAt(const Props::TabletParts& tablet,
                    const Vec3& middle,
                    const Quat& rotation,
                    float scale = 1.f)
{
    return at(middle - rotation * Vec3 {0.f, 0.5f * scale * tablet.size.y, 0.f},
              rotation,
              scale);
}

inline void showTablet(StagePose& pose, const Props::TabletParts& tablet, const TRS& place)
{
    pose.place(tablet.root, place);
    pose.show(tablet.root);
}

// Moves the microphone's capsule to a point of the stage and turns it about that,
// anticlockwise in the picture. After bringMicrophone() or placeMicrophone(); the
// stand and the pop filter stay.
inline void moveMicrophone(StagePose& pose,
                           const MicrophoneRig& rig,
                           const View& view,
                           const Vec3& target,
                           float degrees = 0.f)
{
    const auto& locals = pose.getPose().locals;
    const auto& microphone = rig.parts.microphone;
    auto placed = locals[microphone.root.index];
    auto intoRig = locals[rig.root.index].rotation.conjugate();
    auto axis = intoRig * (view.forward * -1.f);
    auto turn = Quat::fromAxisAngle(axis, degrees * View::toRadians);
    auto capsule = placed.translation + placed.rotation * microphone.capsulePosition;
    placed.translation = intoRig * (target - locals[rig.root.index].translation)
                         + turn * (placed.translation - capsule);
    placed.rotation = turn * placed.rotation;
    pose.place(microphone.root, placed);
}

struct Grip
{
    // Degrees at the fingers' joints, and all the rest of the hand.
    Characters::HandPose hand;

    // A point of the hand from its wrist (+Z along the fingers, -Y out of the
    // palm) and the point of the stage that it goes to.
    Vec3 inHand;
    Vec3 point;

    Vec3 fingers;
    Vec3 palm;
};

// Unlike Characters::holdAt() it keeps the point where it belongs when the wrist
// cannot turn that far. After sing(), which moves the shoulders.
inline void reachBehind(const Characters::FigureParts& figure,
                        Characters::FigurePose& pose,
                        Characters::Side side,
                        const Grip& grip)
{
    auto intoRoot = pose.place.rotation.conjugate();
    pose.hand(side) = grip.hand;
    auto point = intoRoot * (grip.point - pose.place.translation);
    auto turn = Characters::handTurn(normalize(grip.fingers), normalize(grip.palm));
    Characters::reachWrist(figure.body.skeleton,
                           pose.body,
                           side,
                           {.position = point,
                            .rotation = intoRoot * turn,
                            .grip = grip.inHand});
}

// The tablet's picture as it is brought nearer to the lens to stay clear of the
// chest: as large and in the same place, but smaller.
constexpr float scaleAt(float depth, float realDepth)
{
    return depth / realDepth;
}
} // namespace Avenger::TabletShot
