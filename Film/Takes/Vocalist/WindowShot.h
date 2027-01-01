#pragma once

#include "Film/Core/Take.h"
#include "Film/Performance/Vocals.h"
#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Vocalist/MouthFit.h"

#include <algorithm>
#include <cmath>
#include <numbers>

// The green-shirted singer in front of the control room's window, laid out by
// what is measured in the footage: points of the frame at a depth from the lens.
// The cameras are solved from the window's white casing.
//
// Points of the frame are pixels of a 960x540 copy of the native picture.
namespace Avenger::WindowShot
{
inline constexpr auto toRadians = std::numbers::pi_v<float> / 180.f;

struct Lens
{
    Vec3 eye;

    // Degrees: the way it looks about +Y from +Z, up, and as CameraPose::roll.
    float heading = -90.f;
    float pitch = 0.f;
    float roll = 0.f;
    float fieldOfView = 45.f;

    Quat turn() const { return turnY(heading + 180.f) * turnX(pitch) * turnZ(-roll); }

    // To the right and up in the picture, and into it.
    Vec3 right() const { return turn() * Vec3 {1.f, 0.f, 0.f}; }
    Vec3 up() const { return turn() * Vec3 {0.f, 1.f, 0.f}; }
    Vec3 forward() const { return turn() * Vec3 {0.f, 0.f, -1.f}; }

    Vec3 pixel(float x, float y, float depth) const
    {
        auto size = 2.f * depth * std::tan(0.5f * fieldOfView * toRadians) / 540.f;
        return eye + forward() * depth + right() * ((x - 480.f) * size)
               + up() * ((270.f - y) * size);
    }

    // Of a disc seen there as an ellipse: `off` degrees from being seen flat, its
    // front turned towards `towards` degrees anticlockwise from the picture's right.
    Vec3 normalAt(float x, float y, float off, float towards) const
    {
        auto ray = normalize(pixel(x, y, 1.f) - eye);
        auto side = right() * std::cos(towards * toRadians)
                    + up() * std::sin(towards * toRadians);
        side = normalize(side - ray * dot(side, ray));
        return side * std::sin(off * toRadians) - ray * std::cos(off * toRadians);
    }

    CameraPose camera(float handheld = 0.f) const
    {
        return {.eye = eye,
                .target = eye + forward(),
                .roll = roll,
                .fieldOfView = fieldOfView,
                .handheld = handheld};
    }
};

struct SingerPlan
{
    Vec3 mouth;

    // Degrees that he is turned from the lens to the picture's right.
    float turn = 0.f;
    float lean = 4.f;

    // Of the light in his face, and degrees it comes from the picture's right of
    // the way he faces.
    float light = 0.75f;
    float lightTurn = 0.f;
};

inline float headingOf(const Lens& lens, const SingerPlan& plan)
{
    return lens.heading + 180.f + plan.turn;
}

inline PlacedSinger
    placeSinger(StagePose& pose, const LiveRoomStage& room, const Lens& lens, const SingerPlan& plan)
{
    auto heading = headingOf(lens, plan);
    auto back = turnY(heading) * Vec3 {0.f, 0.f, -0.1f};
    auto singer =
        standSinger(pose,
                    room,
                    {.spot = {.feet = {plan.mouth.x + back.x, 0.f, plan.mouth.z + back.z},
                              .headingDegrees = heading},
                     .lean = plan.lean,
                     .mouth = plan.mouth});
    lightSinger(pose,
                room,
                singer.mouth,
                turnY(heading + plan.lightTurn) * Vec3 {0.f, 0.f, 1.f},
                plan.light);
    return singer;
}

struct MicrophonePlan
{
    // The middle of the grille, the way from the plug to that end, and the way
    // the grille's front looks.
    Vec3 capsule;
    Vec3 head;
    Vec3 front;

    // The way he faces the stand: where its foot goes.
    float standHeading = 0.f;

    // The pop filter's middle, the way its microphone side faces, and its size
    // against the stage's own.
    Vec3 filter;
    Vec3 filterNormal;
    float filterScale = 1.f;
};

// The microphone and the pop filter each to its measured place. The stand comes
// along under the microphone.
inline void placeMicrophoneAndFilter(StagePose& pose,
                                     const MicrophoneRig& rig,
                                     const MicrophonePlan& plan)
{
    constexpr auto distance = 0.14f;
    const auto& microphone = rig.parts.microphone;
    auto away = turnY(plan.standHeading) * Vec3 {0.f, 0.f, 1.f};
    placeMicrophone(pose,
                    rig,
                    {.mouth = plan.capsule - away * (distance + microphone.capsuleDepth),
                     .facing = away,
                     .distance = distance});

    const auto& locals = pose.getPose().locals;
    auto rigPlace = locals[rig.root.index];
    auto intoRig = rigPlace.rotation.conjugate();

    auto body = locals[microphone.root.index];
    auto before = body.translation;
    auto head = normalize(plan.head);
    auto front = normalize(plan.front - head * dot(plan.front, head));
    body.rotation = intoRig * Characters::handTurn(front, head * -1.f);
    body.translation = intoRig * (plan.capsule - rigPlace.translation)
                       - body.rotation * microphone.capsulePosition;
    pose.place(microphone.root, body);

    // The boom's tip stays at the holder's joint.
    auto moved = body.translation - before;
    auto stand = locals[rig.parts.stand.root.index];
    stand.translation = stand.translation + Vec3 {moved.x, 0.f, moved.z};
    pose.place(rig.parts.stand.root, stand);
    auto column = locals[rig.parts.stand.column.index];
    column.translation = column.translation + Vec3 {0.f, moved.y, 0.f};
    pose.place(rig.parts.stand.column, column);

    const auto& filter = rig.parts.popFilter;
    const auto& ring = pose.rest(filter.ring);
    auto clamp = locals[filter.root.index];
    auto now = clamp.rotation * ring.rotation * Vec3 {0.f, 0.f, 1.f};
    auto wanted = normalize(intoRig * plan.filterNormal);
    auto axis = cross(now, wanted);

    if (length(axis) > 1e-4f)
        clamp.rotation = Quat::fromAxisAngle(normalize(axis),
                                             std::acos(std::clamp(dot(now, wanted), -1.f, 1.f)))
                         * clamp.rotation;

    clamp.scale = Vec3 {1.f, 1.f, 1.f} * plan.filterScale;
    clamp.translation = intoRig * (plan.filter - rigPlace.translation)
                        - clamp.rotation * (ring.translation * plan.filterScale);
    pose.place(filter.root, clamp);
}

inline Look look(float exposure)
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = exposure;
    look.grade.contrast = 1.12f;
    look.grade.saturation = 0.78f;
    look.grade.tint = {0.98f, 1.f, 0.98f};
    return look;
}
} // namespace Avenger::WindowShot
