#pragma once

#include "Film/Core/Stage.h"

#include <array>

namespace Avenger::Props
{
enum class Drum
{
    Snare,
    RackTom1,
    RackTom2,
    FloorTom
};

enum class Cymbal
{
    Splash,
    Crash1,
    SmallCrash,
    Crash3,
    Effects,
    Ride
};

inline constexpr auto drumCount = 4;
inline constexpr auto cymbalCount = 6;

// Where the tip of a stick lands. The node sits on the part, its +Y along the
// normal, and follows the part when it swings; point and normal are the same at
// rest, in the kit's own space (the space of DrumKitParts::root).
struct StrikeAnchor
{
    NodeHandle node;
    Vec3 point;
    Vec3 normal {0.f, 1.f, 0.f};
};

// A spot for a part of the drummer's body, in the kit's own space unless its
// parent moves: a foot's anchor rides on the footboard, +Z towards the toes and
// +Y out of the board.
struct BodyAnchor
{
    NodeHandle node;
    Vec3 point;
};

struct DrumParts
{
    // The middle of the batter head, +Y out of it.
    NodeHandle root;
    float radius = 0.f;

    // The middle of the head, and the hoop's edge nearest to the drummer.
    StrikeAnchor head;
    StrikeAnchor rim;
};

struct CymbalParts
{
    // Turn it about X and Z to swing it on its tilter, about Y to spin it. Its
    // origin is the hole, its +Y the way the tilter leans.
    NodeHandle cymbal;
    float radius = 0.f;

    StrikeAnchor edge;
    StrikeAnchor bow;
};

// One pedal of the double pedal with what it drives. The right one is under the
// right foot; the left one stands by the hi-hat and turns its beater through
// the drive shaft. All at rest: beaters back, footboards up.
struct KickPedalParts
{
    // Hinged at the heel, about X.
    NodeHandle footboard;

    // The axle under this foot, with its sprocket and spring lever.
    NodeHandle axle;

    // Turns about X at the bass drum and carries the beater. For the right
    // pedal it is the axle itself.
    NodeHandle beater;

    // The chain's free length, hung from the sprocket.
    NodeHandle chain;
    NodeHandle spring;

    // The left pedal's shaft, spinning about its own +Y; not valid on the right.
    NodeHandle shaft;
};

struct HiHatParts
{
    // Moves up and down: the top cymbal with its clutch and the pull rod. Built
    // closed.
    NodeHandle lift;

    // Wobbles about its hole, as CymbalParts::cymbal does.
    NodeHandle top;
    NodeHandle bottom;

    // Hinged at the heel, about X.
    NodeHandle footboard;
    float radius = 0.f;

    // The rim of the closed pair, nearest to the drummer, and the top's bow.
    StrikeAnchor edge;
    StrikeAnchor bow;
};

struct DrumKitParts
{
    const DrumParts& operator[](Drum drum) const
    {
        return drums[static_cast<std::size_t>(drum)];
    }

    const CymbalParts& operator[](Cymbal cymbal) const
    {
        return cymbals[static_cast<std::size_t>(cymbal)];
    }

    NodeHandle root;

    std::array<DrumParts, drumCount> drums;
    std::array<CymbalParts, cymbalCount> cymbals;

    // Of every cymbal, the hi-hat too. StagePose::setGlow on it stands in for a
    // pale room that the metal would reflect.
    MaterialHandle brass;

    // Its batter head's middle, where both beaters land; the normal points at
    // the drummer.
    StrikeAnchor bassDrum;

    HiHatParts hiHat;
    KickPedalParts rightPedal;
    KickPedalParts leftPedal;

    // The snare's throw-off: turn it about X to drop the wires.
    NodeHandle strainerLever;

    // The boom stand of the microphone over the snare, without the microphone and
    // its clip: hide it where it passes close to the lens. Not valid without
    // microphones.
    NodeHandle snareMicrophoneStand;

    BodyAnchor seat;
    BodyAnchor rightFoot;
    BodyAnchor leftFootOnHiHat;
    BodyAnchor leftFootOnKick;

    // Fists at ease above the snare.
    BodyAnchor rightHand;
    BodyAnchor leftHand;
};

struct DrumKitOptions
{
    TRS placement;
    NodeHandle parent;
    bool hasMicrophones = true;
    bool hasStool = true;
    bool hasStickBag = true;
};

// The whole kit as played. The origin is on the floor under the drummer's seat;
// the drummer faces +Z with the hi-hat at +X. It fills about 2.2 m across, 1.6 m
// front to back and 1.5 m up, from x -1.2 to 1.0 and z -0.3 to 1.4.
//
// Cymbals and drums stand where five of the film's views put them, solved
// together for the cameras and the kit.
DrumKitParts addDrumKit(StageBuilder& builder, const DrumKitOptions& options = {});

// Press and open are 0 to 1. They keep board, chain, spring, axle and beater
// together: use them rather than turning the parts one by one.
void poseKickPedal(StagePose& pose, const KickPedalParts& pedal, float press);
void poseHiHat(StagePose& pose, const HiHatParts& hiHat, float open);

struct DrumStickParts
{
    // Between thumb and first finger, 13 cm from the butt. The stick points
    // along +Z.
    NodeHandle root;
    NodeHandle tip;

    // From the grip to the tip.
    float reach = 0.f;
};

struct DrumStickPair
{
    DrumStickParts right;
    DrumStickParts left;
};

// Two sticks 41 cm long, each at the origin of its parent: the hands.
DrumStickPair addDrumSticks(StageBuilder& builder,
                            NodeHandle rightHand = {},
                            NodeHandle leftHand = {});
} // namespace Avenger::Props
