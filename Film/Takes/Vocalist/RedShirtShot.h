#pragma once

#include "Film/Takes/Vocalist/WindowShot.h"

// The red-shirted singer close up at the dark microphone, before the foam of the
// east wall. Laid out like WindowShot.h: his mouth is put where the footage has it
// in the frame, and the rest as points of the frame at a depth from the lens.
//
// The lens looks east, so north is on the picture's left.
namespace Avenger::RedShirtShot
{
using WindowShot::Lens;
using WindowShot::MicrophonePlan;
using WindowShot::placeMicrophoneAndFilter;

// Under the lamp, this far from the foam behind him.
inline Vec3 mouthBefore(float metresToFoam)
{
    return {6.95f - metresToFoam, 1.52f, -3.05f};
}

// The lens moved to where a point of the stage is at this pixel and depth.
inline Lens lensOn(const Vec3& point, float x, float y, float depth, Lens lens)
{
    lens.eye = {};
    lens.eye = point - lens.pixel(x, y, depth);
    return lens;
}

struct SingerPlan
{
    Vec3 mouth;

    // Degrees that he is turned from the lens to the picture's right.
    float turn = 0.f;
    float lean = 4.f;
    float chinUp = 0.f;

    // Of the light in his face, and degrees it comes from the picture's right of
    // the way he faces.
    float light = 0.75f;
    float lightTurn = 0.f;
};

inline PlacedSinger
    placeSinger(StagePose& pose, const LiveRoomStage& room, const Lens& lens, const SingerPlan& plan)
{
    auto heading = lens.heading + 180.f + plan.turn;
    auto back = turnY(heading) * Vec3 {0.f, 0.f, -0.1f};
    auto singer =
        standSinger(pose,
                    room,
                    {.spot = {.feet = {plan.mouth.x + back.x, 0.f, plan.mouth.z + back.z},
                              .headingDegrees = heading},
                     .outfit = "red",
                     .lean = plan.lean,
                     .chinUp = plan.chinUp,
                     .mouth = plan.mouth});
    lightSinger(pose,
                room,
                singer.mouth,
                turnY(heading + plan.lightTurn) * Vec3 {0.f, 0.f, 1.f},
                plan.light);
    return singer;
}

// Before sing(): one shoulder up by these degrees, the arm hanging as it did.
inline void raiseShoulder(Characters::FigurePose& singer, Characters::Side side, float degrees)
{
    using Characters::Joint;
    auto up = turnZ(Characters::signOf(side) * degrees);
    auto& collar = singer.body[Characters::on(side, Joint::LeftCollar)];
    auto& arm = singer.body[Characters::on(side, Joint::LeftUpperArm)];
    collar = up * collar;
    arm = up.conjugate() * arm;
}

// After placeMicrophoneAndFilter(): the microphone and its mount this much of their
// size, the middle of the grille staying where it is. In some shots the real one
// looks smaller beside his face than the prop does.
inline void scaleMicrophone(StagePose& pose, const MicrophoneRig& rig, float scale)
{
    const auto& microphone = rig.parts.microphone;
    auto body = pose.getPose().locals[microphone.root.index];
    body.translation =
        body.translation + body.rotation * (microphone.capsulePosition * (1.f - scale));
    body.scale = Vec3 {1.f, 1.f, 1.f} * scale;
    pose.place(microphone.root, body);
}

// The pale wood beside the foam: the room's birch door, taken off its hinges and
// stood upright facing the lens, one of its edges through this point. Turned away
// about that edge, degrees to the picture's right, it gets less of his light and is
// darker.
enum class BoardEdge
{
    Left,
    Right
};

inline void standBoard(StagePose& pose,
                       const LiveRoomStage& room,
                       const Lens& lens,
                       const Vec3& point,
                       BoardEdge edge,
                       float turnedAway = 0.f)
{
    const auto& wall = pose.rest(room.room.west);
    auto intoWall = wall.rotation.conjugate();

    // The leaf runs along +X from its hinges.
    auto turn = turnY(lens.heading + 180.f + turnedAway);

    if (edge == BoardEdge::Right)
        turn = turnY(lens.heading + turnedAway);

    auto foot = Vec3 {point.x, 0.f, point.z};
    pose.place(room.room.birchDoor,
               at(intoWall * (foot - wall.translation), intoWall * turn));
}

inline Look look(float exposure)
{
    auto look = WindowShot::look(exposure);
    look.grade.contrast = 1.14f;
    look.grade.saturation = 0.84f;
    return look;
}
} // namespace Avenger::RedShirtShot
