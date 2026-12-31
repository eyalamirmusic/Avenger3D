#pragma once

#include "Film/Takes/Vocalist/TabletShot.h"

#include <algorithm>

// The green-shirted singer close up at a microphone, before foam: laid out like
// TabletShot.h by points of the frame, pixels of a 960x540 copy of it.
namespace Avenger::BoothShot
{
using TabletShot::View;

struct SingerPlan
{
    Vec3 mouth;
    float headingDegrees = 0.f;
    float lean = 4.f;
    float chinUp = 0.f;
};

inline PlacedSinger
    placeSinger(StagePose& pose, const LiveRoomStage& room, const SingerPlan& plan)
{
    auto back = turnY(plan.headingDegrees) * Vec3 {0.f, 0.f, -0.1f};
    return standSinger(
        pose,
        room,
        {.spot = {.feet = {plan.mouth.x + back.x, 0.f, plan.mouth.z + back.z},
                  .headingDegrees = plan.headingDegrees},
         .lean = plan.lean,
         .chinUp = plan.chinUp,
         .mouth = plan.mouth});
}

struct MicrophonePlan
{
    // The middle of the grille, the way that its front is turned from, and
    // degrees that it leans in the picture, anticlockwise.
    Vec3 capsule;
    Vec3 away;
    float lean = 0.f;

    // The pop filter's middle in the frame, and degrees that it is off being seen
    // flat, turned towards `towards` degrees anticlockwise from the picture's
    // right.
    Vec2 filter;
    float filterDepth = 0.4f;
    float off = 0.f;
    float towards = 0.f;
    float filterScale = 1.f;
};

inline Vec3 filterNormal(const View& view, const MicrophonePlan& plan)
{
    auto middle = view.pixel(plan.filter.x, plan.filter.y, plan.filterDepth);
    auto ray = normalize(middle - view.eye);
    auto towards = plan.towards * View::toRadians;
    auto side = view.right * std::cos(towards) + view.up * std::sin(towards);
    side = normalize(side - ray * dot(side, ray));
    auto off = plan.off * View::toRadians;
    return side * std::sin(off) - ray * std::cos(off);
}

// Microphone and pop filter each to its measured place; the stand comes along.
inline void placeMicrophoneAndFilter(StagePose& pose,
                                     const MicrophoneRig& rig,
                                     const View& view,
                                     const MicrophonePlan& plan)
{
    constexpr auto distance = 0.14f;
    auto away = normalize(plan.away);
    placeMicrophone(
        pose,
        rig,
        {.mouth = plan.capsule - away * (distance + rig.parts.microphone.capsuleDepth),
         .facing = away,
         .distance = distance});
    TabletShot::moveMicrophone(pose, rig, view, plan.capsule, plan.lean);

    const auto& locals = pose.getPose().locals;
    auto rigPlace = locals[rig.root.index];
    auto intoRig = rigPlace.rotation.conjugate();

    const auto& filter = rig.parts.popFilter;
    const auto& ring = pose.rest(filter.ring);
    auto clamp = locals[filter.root.index];
    auto now = clamp.rotation * ring.rotation * Vec3 {0.f, 0.f, 1.f};
    auto wanted = normalize(intoRig * filterNormal(view, plan));
    auto axis = cross(now, wanted);

    if (length(axis) > 1e-4f)
        clamp.rotation =
            Quat::fromAxisAngle(normalize(axis),
                                std::acos(std::clamp(dot(now, wanted), -1.f, 1.f)))
            * clamp.rotation;

    auto middle = view.pixel(plan.filter.x, plan.filter.y, plan.filterDepth);
    clamp.scale = Vec3 {1.f, 1.f, 1.f} * plan.filterScale;
    clamp.translation = intoRig * (middle - rigPlace.translation)
                        - clamp.rotation * (ring.translation * plan.filterScale);
    pose.place(filter.root, clamp);
}

inline Look look(LiveRoomUse use, float exposure)
{
    auto look = liveRoomLook(use);
    look.exposure = exposure;
    look.grade.contrast = 1.2f;
    look.grade.saturation = 0.85f;
    look.grade.tint = {0.98f, 1.f, 0.98f};
    return look;
}
} // namespace Avenger::BoothShot
