#pragma once

#include "Film/Props/Microphones.h"

// What holds the singer's microphones, music and pop filter. addVocalMicrophone()
// puts all of it in front of a mouth; the others are its parts.
namespace Avenger::Props
{
struct BoomStandOptions
{
    // The origin is on the floor under the column.
    TRS placement;
    NodeHandle parent;

    // From the floor to the joint between column and boom; at least 0.6.
    float height = 1.35f;

    // The boom, from that joint: degrees above level, degrees from +Z towards
    // +X, and metres to its tip.
    float boomAngle = 15.f;
    float boomTurn = 0.f;
    float boomLength = 0.6f;

    // How much of the boom sticks out on the other side.
    float boomBack = 0.22f;

    // Turns the three legs, whose feet are 0.3 from the column.
    float legTurn = 0.f;
};

struct BoomStandParts
{
    NodeHandle root;

    // The upper tube: shift it along Y (up by 0.3 at most).
    NodeHandle column;

    // Turn about Y, then the boom's own joint about X (negative raises it).
    NodeHandle swivel;
    NodeHandle boom;

    // Shift along Z to slide the boom through its clamp.
    NodeHandle tube;

    // At the boom's end, +Z along the boom. A microphone's root goes here.
    NodeHandle tip;

    // In the root's space.
    Vec3 jointPosition;
    Vec3 tipPosition;
};

BoomStandParts addBoomStand(StageBuilder& builder, const BoomStandOptions& options = {});

// The boom's angle, turn and length that bring its tip to `tip`, for a column of
// this height at `foot` on the floor. All in one space.
BoomStandOptions
    boomStandReaching(const Vec3& foot, float height, const Vec3& tip);

struct HangingMountOptions
{
    // The origin is on the ceiling, in the middle of the plate.
    TRS placement;
    NodeHandle parent;
    float drop = 0.5f;
};

struct HangingMountParts
{
    NodeHandle root;

    // The tube, a pendulum about the plate.
    NodeHandle tube;
    NodeHandle tip;
    Vec3 tipPosition;
};

HangingMountParts addHangingMount(StageBuilder& builder,
                                  const HangingMountOptions& options = {});

struct PopFilterOptions
{
    // The origin is in the clamp's jaws, the pipe it holds along X.
    TRS placement;
    NodeHandle parent;

    // The screen's middle and the way it faces, from the clamp.
    Vec3 centre {0.f, 0.24f, 0.14f};
    Vec3 facing {0.f, 0.f, 1.f};
    float radius = 0.08f;

    // Which way the gooseneck leaves the clamp, and where it meets the ring:
    // the side of the ring nearest to this direction.
    Vec3 leaving {0.f, -1.f, 0.3f};
    Vec3 stem {0.f, -1.f, 0.f};

    // How much of what is behind the two layers of gauze they hide, together.
    float opacity = 0.8f;
};

struct PopFilterParts
{
    NodeHandle root;

    // Ring and gauze, about the ring's middle, +Z the way it faces.
    NodeHandle ring;
    NodeHandle clamp;
};

PopFilterParts addPopFilter(StageBuilder& builder, const PopFilterOptions& options = {});

struct MusicStandOptions
{
    // The origin is on the floor under the column; the desk faces +Z, towards
    // the reader.
    TRS placement;
    NodeHandle parent;

    // To the desk's lower edge; the desk is 0.48 x 0.32.
    float height = 0.95f;

    // How far the desk leans back from upright.
    float lean = 22.f;
};

struct MusicStandParts
{
    NodeHandle root;

    // The desk's hinge, about X.
    NodeHandle desk;

    // On the lip against the desk, in its middle: X to the right, Y up the desk,
    // Z out of it. A tablet's root goes here.
    NodeHandle rest;
};

MusicStandParts addMusicStand(StageBuilder& builder, const MusicStandOptions& options = {});

// A cable through these points, with a plug at its start if wanted, whose body
// the first span follows.
NodeHandle addCable(StageBuilder& builder,
                    const EACPModels::Vector<Vec3>& points,
                    NodeHandle parent = {},
                    bool hasPlug = true,
                    float radius = 0.0031f);

enum class MicrophoneSupport
{
    Boom,
    Ceiling,

    // Only the microphone, its pop filter left out.
    None
};

struct VocalMicrophoneOptions
{
    MicrophoneKind microphone = MicrophoneKind::Silver;
    Grille grille = Grille::Woven;
    float clampLean = MicrophoneOptions {}.clampLean;

    // Everything below is in this node's space, the stage's if there is none.
    NodeHandle parent;

    // The lips, the way they face, and how far from them the grille is.
    Vec3 mouth {0.f, 1.55f, 0.f};
    Vec3 facing {0.f, 0.f, 1.f};
    float distance = 0.14f;

    // Turns the microphone about the line to the mouth: 0 stands upright, 180
    // hangs upside down, 90 lies towards the singer's right (-X).
    float roll = 0.f;

    // Leans the microphone's end towards the mouth: 90 points it at the singer.
    float tilt = 0.f;

    MicrophoneSupport support = MicrophoneSupport::Boom;

    // Where the column stands on the floor, and how high it is.
    Vec3 standAt {0.55f, 0.f, 0.75f};
    float standHeight = 1.3f;
    float ceilingHeight = 2.4f;

    bool hasPopFilter = true;

    // From the lips to the gauze, and which side of the ring its stem is on, in
    // the parent's space.
    float popFilterDistance = 0.07f;
    Vec3 popFilterStem {0.f, -1.f, 0.f};
    float popFilterRadius = 0.08f;
    float popFilterOpacity = 0.8f;

    bool hasCable = true;
};

struct VocalMicrophoneParts
{
    NodeHandle root;
    MicrophoneParts microphone;
    BoomStandParts stand;
    HangingMountParts hanger;
    PopFilterParts popFilter;
    NodeHandle cable;

    // The middle of the grille and the way it faces, in the parent's space.
    Vec3 capsulePosition;
    Vec3 capsuleAxis;
};

// A microphone in front of a mouth: works out where the holder must be, reaches
// it with a boom, clamps the pop filter to the boom and runs the cable down.
// The parts stay where they were built relative to each other: to move them all,
// move the root.
VocalMicrophoneParts addVocalMicrophone(StageBuilder& builder,
                                        const VocalMicrophoneOptions& options = {});
} // namespace Avenger::Props
