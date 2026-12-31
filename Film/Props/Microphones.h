#pragma once

#include "Film/Core/StageBuilder.h"

// The singer's three microphones, each in its holder. To put one in front of a
// mouth on its stand, with cable and pop filter, use addVocalMicrophone() of
// MicStands.h.
//
// All three share these conventions: the origin is the holder's joint, where the
// tip of a stand's boom goes; the microphone is in front of it, its capsule
// facing +Z, towards the singer's mouth.
namespace Avenger::Props
{
enum class MicrophoneKind
{
    // Large silver condenser, sung into from the side, in a round elastic mount:
    // 0.21 tall and 0.059 thick, 0.11 x 0.15 with its mount.
    Silver,

    // Dark blue-grey, with square shoulders and two flat grilles with silver edges
    // parted by a band, in a cage with toothed clips: 0.16 x 0.055 x 0.04. A bent
    // clamp stands on the cage.
    Dark,

    // Slim satin condenser in a clip, sung into at its end: 0.165 long, 0.021
    // thick, lying along Z.
    Pencil
};

enum class Grille
{
    // Real wires, for close-ups: they cover and uncover each other as the camera
    // moves, and the edge of the grille is made of them.
    Woven,

    // A picture of wires, for wide shots: a tenth of the triangles.
    Textured
};

struct MicrophoneOptions
{
    TRS placement;
    NodeHandle parent;
    Grille grille = Grille::Woven;

    // Degrees that the dark one's clamp leans away from the microphone. Upright it
    // ends above the microphone; as it is, it is clear of a face behind.
    float clampLean = 78.f;
};

struct MicrophoneParts
{
    // At the holder's joint: turn it to aim the microphone.
    NodeHandle root;

    // The microphone alone, hanging in its elastic: shift it a millimetre or
    // two to make it tremble.
    NodeHandle body;
    NodeHandle mount;

    // In the middle of the grille, +Z towards the mouth.
    NodeHandle capsule;

    // Where the cable plugs in, -Y the way it leaves.
    NodeHandle socket;

    // The clamp on the dark one's cage, empty on the others: scale 0 for shots
    // where it is not there.
    NodeHandle filterClamp;

    // The same in the root's space, for working out where to put it.
    Vec3 capsulePosition;
    Vec3 capsuleAxis;
    Vec3 socketPosition;
    Vec3 socketDirection;

    // From the capsule's position to the outside of the grille along its axis.
    float capsuleDepth = 0.f;
};

MicrophoneParts addSilverMicrophone(StageBuilder& builder,
                                    const MicrophoneOptions& options = {});
MicrophoneParts addDarkMicrophone(StageBuilder& builder,
                                  const MicrophoneOptions& options = {});
MicrophoneParts addPencilMicrophone(StageBuilder& builder,
                                    const MicrophoneOptions& options = {});

MicrophoneParts addMicrophone(StageBuilder& builder,
                              MicrophoneKind kind,
                              const MicrophoneOptions& options = {});
} // namespace Avenger::Props
