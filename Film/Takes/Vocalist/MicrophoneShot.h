#pragma once

#include "Film/Core/Take.h"
#include "Film/Performance/Vocals.h"
#include "Film/Stages/LiveRoomCast.h"
#include "Film/Takes/Vocalist/MouthFit.h"

#include <algorithm>
#include <cmath>
#include <numbers>

// The green-shirted singer close behind a pop filter and a microphone, laid out
// by what is measured in the footage: points of the frame at a depth from the
// lens. The cameras are solved from the cupboards, the banner and the board.
//
// Points of the frame are pixels of a 960x540 copy of the native picture.
namespace Avenger::MicrophoneShot
{
inline constexpr auto toRadians = std::numbers::pi_v<float> / 180.f;

struct Lens
{
    Vec3 eye;

    // Degrees: the way it looks about +Y from +Z, up, and as CameraPose::roll.
    float heading = 0.f;
    float pitch = 0.f;
    float roll = 0.f;
    float fieldOfView = 48.f;

    Quat turn() const { return turnY(heading + 180.f) * turnX(pitch) * turnZ(-roll); }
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

    CameraPose camera() const
    {
        return {.eye = eye,
                .target = eye + forward(),
                .roll = roll,
                .fieldOfView = fieldOfView};
    }
};

struct SingerPlan
{
    Vec3 mouth;

    // Degrees that he is turned from the lens to the picture's right.
    float turn = 0.f;
    float chinUp = 0.f;

    // Degrees to the front, and that the shoulders hang down.
    float lean = 10.f;
    float shouldersDown = 14.f;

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
                     .chinUp = plan.chinUp,
                     .mouth = plan.mouth});

    for (auto side: {Characters::Side::Left, Characters::Side::Right})
    {
        using Characters::Joint;
        auto down = turnZ(-Characters::signOf(side) * plan.shouldersDown);
        auto& collar = singer.pose.body[Characters::on(side, Joint::LeftCollar)];
        auto& arm = singer.pose.body[Characters::on(side, Joint::LeftUpperArm)];
        collar = down * collar;
        arm = down.conjugate() * arm;
    }

    lightSinger(pose,
                room,
                singer.mouth,
                turnY(heading + plan.lightTurn) * Vec3 {0.f, 0.f, 1.f},
                plan.light);
    pose.setLightColour(room.singerLight, {0.92f, 0.97f, 1.f});
    return singer;
}

struct MicrophonePlan
{
    // The middle of the grille, and the way from the singer to it.
    Vec3 capsule;
    Vec3 away;

    // Degrees that it leans in the picture, anticlockwise.
    float lean = 0.f;

    // The pop filter's middle, and the way its microphone side faces.
    Vec3 filter;
    Vec3 filterNormal;
};

// The microphone and the pop filter each to its measured place. The stand comes
// along under the microphone.
inline void placeMicrophoneAndFilter(StagePose& pose,
                                     const MicrophoneRig& rig,
                                     const Lens& lens,
                                     const MicrophonePlan& plan)
{
    constexpr auto distance = 0.14f;
    const auto& microphone = rig.parts.microphone;
    auto away = normalize(plan.away);
    placeMicrophone(pose,
                    rig,
                    {.mouth = plan.capsule - away * (distance + microphone.capsuleDepth),
                     .facing = away,
                     .distance = distance});

    const auto& locals = pose.getPose().locals;
    auto rigPlace = locals[rig.root.index];
    auto intoRig = rigPlace.rotation.conjugate();

    auto body = locals[microphone.root.index];
    auto lean = Quat::fromAxisAngle(intoRig * (lens.forward() * -1.f), plan.lean * toRadians);
    auto capsule = body.translation + body.rotation * microphone.capsulePosition;
    body.translation = capsule + lean * (body.translation - capsule);
    body.rotation = lean * body.rotation;
    pose.place(microphone.root, body);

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

    clamp.translation = intoRig * (plan.filter - rigPlace.translation)
                        - clamp.rotation * ring.translation;
    pose.place(filter.root, clamp);
}

// The banner with its upper corner on the picture's left where the footage has
// it: by the edge of the pale board under the cupboards.
inline void hangBanner(StagePose& pose, const LiveRoomStage& room)
{
    pose.place(room.banner, at({3.81f, 1.42f, -1.748f}, turnY(180.f)));
}

inline Look look(float exposure)
{
    auto look = liveRoomLook(LiveRoomUse::Vocal);
    look.exposure = exposure;
    look.environmentIntensity *= 2.f;
    look.grade.contrast = 1.08f;
    look.grade.saturation = 0.76f;
    look.grade.tint = {0.96f, 1.f, 1.04f};
    look.grade.lift = {0.008f, 0.01f, 0.014f};
    return look;
}
} // namespace Avenger::MicrophoneShot
