#pragma once

#include "Film/Core/StageBuilder.h"

// The dark keyboard studio: 5.2 (x) by 4.8 (z) by 2.6 (y) metres. The origin is
// on the floor in the middle of the room.
//
// Seen from the usual camera, which stands near z = 1.5 and looks along -Z: the
// grey cupboard wall is at the back (-Z), the keyboard rack and the synth zone
// are on the left (-X), the records, the desk and the floor seat on the right
// (+X), and the large dark window is on the front wall behind that camera. The
// walls are one-sided, so a camera outside looks through them.
namespace Avenger::Sets
{
inline constexpr auto jordanStudioSize = Vec3 {5.2f, 2.6f, 4.8f};

// How bright each pool of light is; 1 is as filmed, 0 leaves the light out.
struct JordanStudioLighting
{
    float workstation = 1.f;
    float rack = 1.f;
    float desk = 1.f;
    float synth = 1.f;
    float fill = 1.f;

    // The film's key moves between setups: in 047, 063 and 124 it comes from
    // the left of the camera, as here; in 013 and 020 his shadow falls to the
    // left, so it hangs at about {1.2, 2.2, 1.4}.
    Vec3 workstationKeyFrom {-1.45f, 2.3f, 1.05f};
};

struct JordanStudioOptions
{
    // The cupboard door left of the closed one, in degrees: about 95 shows the
    // open shelves (shots 047, 048, 051, 053), 0 is as in all the others.
    float cupboardDoorAngle = 95.f;

    JordanStudioLighting lighting;

    // Also dims the stage's environment light, which a black room needs.
    bool dimEnvironment = true;
};

// A place for something that is not part of the set. The node is a child of the
// root; `position` and `facing` say where it is, in the set's space.
struct StudioAnchor
{
    NodeHandle node;
    Vec3 position;

    // Degrees about +Y from +Z. A performer's +Z is where he looks. An
    // instrument's or tablet's +Z is the side its player is on.
    float facing = 0.f;
};

struct JordanStudioParts
{
    NodeHandle root;

    // Hinged at its left edge: turnY(-angle) opens it from closed.
    NodeHandle cupboardDoor;

    // One low seat serves `floor` and `desk`, the other `synth`.
    NodeHandle seat;
    NodeHandle synthStool;

    // The upright monitor beside the workstation, turned about its ball joint.
    NodeHandle monitor;

    // Performers, their feet or seat above this point of the floor.
    StudioAnchor workstationZone;
    StudioAnchor workstationKneelZone;
    StudioAnchor floorZone;
    StudioAnchor synthZone;
    StudioAnchor deskZone;

    // Cross-legged on the open carpet (shots 120.3 and 121.2).
    StudioAnchor carpetZone;

    // Instruments, on the floor under the middle of their footprint. The
    // keyboards of Props/Keyboards.h have their player at -Z, so they need
    // another turnY(180) under these. The room's cables meet a workstation with
    // its keys at 1.12.
    StudioAnchor workstation;
    StudioAnchor synth;

    // The tablet, at the middle of its back.
    StudioAnchor tabletOnWorkstation;
    StudioAnchor tabletOnLap;
    StudioAnchor tabletOnSynthKeys;
    StudioAnchor tabletOnDeskKeys;
};

JordanStudioParts addJordanStudio(StageBuilder& builder,
                                  const JordanStudioOptions& options = {});
} // namespace Avenger::Sets
