#pragma once

#include "Film/Core/StageBuilder.h"

// The bright control room of the film: its shell, fixed furnishings and light.
//
// Coordinates. The bible (reference/storyboard/bible.md, 1.1) measures this room
// and the live room next door from one floor corner, X along the entrance wall
// and Z towards the piano, left-handed. The project is right-handed, so
//
//     project (x, y, z) = bible (x, y, -z)
//
// and controlRoomPoint() does that. Nothing is mirrored: the sofa is at x = 0
// with the piano at -Z, z = -4.6, and a prop with its default facing (+Z) looks
// away from the piano wall, the bible's -Z.
//
// Origin: the floor corner between the entrance wall and the sofa wall. Inside
// it is 3.6 (x) by 2.5 (y) by 4.6 m (z from 0 to -4.6); the wall shared with the
// live room is 0.15 thick, from x = 3.6 to 3.75. The backdrop behind its window
// reaches x = 5.5.
//
// Walls are one-sided: a camera outside the room looks through the nearest one.
// What hangs on a wall belongs to its node and goes with it at scale 0.
namespace Avenger::Sets
{
inline constexpr auto controlRoomSize = Vec3 {3.6f, 2.5f, 4.6f};
inline constexpr auto controlRoomSharedWall = 0.15f;

// From the bible's coordinates to the project's.
constexpr Vec3 controlRoomPoint(float x, float y, float z)
{
    return {x, y, -z};
}

// Where something else belongs. The node's +Z is the facing.
struct ControlRoomAnchor
{
    NodeHandle node;

    // Relative to the room's root, on the floor (or on what it lies on).
    Vec3 position;
    Vec3 facing;

    // Degrees for turnY(), the same as the facing.
    float yaw = 0.f;

    // Width across the facing, height, depth; 0 where the bible gives none.
    Vec3 size;
};

struct ControlRoomAnchors
{
    // Furniture and props that are modelled elsewhere.
    ControlRoomAnchor sofa;
    ControlRoomAnchor piano;
    ControlRoomAnchor officeChair;
    ControlRoomAnchor pianoBench;
    ControlRoomAnchor amplifier;
    ControlRoomAnchor redPedal;
    ControlRoomAnchor bluePedal;

    // The red keyboard's three places. Each faces as its player does: the keys
    // are on the side it faces away from.
    ControlRoomAnchor keyboardAtKeysStand;
    ControlRoomAnchor keyboardAtPiano;
    ControlRoomAnchor keyboardAtDesk;

    // The bible's zones: where the performer stands or sits, on the floor.
    ControlRoomAnchor sofaZone;
    ControlRoomAnchor sofaZonePianoEnd;
    ControlRoomAnchor sofaFront;
    ControlRoomAnchor sofaFrontSeated;
    ControlRoomAnchor keysStand;
    ControlRoomAnchor pianoFront;
    ControlRoomAnchor pianoFrontStanding;
    ControlRoomAnchor desk;
    ControlRoomAnchor deskTop;
    ControlRoomAnchor shelf;
    ControlRoomAnchor shelfSeated;
    ControlRoomAnchor entrance;
    ControlRoomAnchor cupboard;
    ControlRoomAnchor pedals;

    // Other places the toy and the basket turn up at.
    ControlRoomAnchor pianoLid;
    ControlRoomAnchor sofaSeat;
};

struct ControlRoomOptions
{
    // The lamps, the fill and the environment. Off for a stage that lights
    // itself.
    bool lights = true;

    // The stand-in for the live room. Off when the real one is on the stage.
    bool backdrop = true;

    // Degrees the birch door stands open into the room; about 45 in shot 090.
    float liveRoomDoorAngle = 0.f;

    // The orange toy on the counter. Off for a stage that brings the doll of
    // Props/Piano.h.
    bool toy = true;

    // The side of a deep cupboard at the sofa's end, which only some of the
    // guitarist's shots have.
    bool cupboardSide = false;
};

struct ControlRoomParts
{
    NodeHandle root;

    NodeHandle floor;
    NodeHandle ceiling;
    NodeHandle sofaWall;
    NodeHandle pianoWall;
    NodeHandle windowWall;
    NodeHandle entranceWall;
    NodeHandle backdrop;

    // Doors turn about Y at their hinges: pose.turn(liveRoomDoor, turnY(90))
    // opens it into the room by 90 degrees from how it was built. The entrance
    // door opens outwards with a positive angle.
    NodeHandle liveRoomDoor;
    NodeHandle entranceDoor;

    // Slides along its Z: pushed in at shift {0, 0, -0.28}.
    NodeHandle keyboardTray;

    // Loose things: place them at another anchor, relative to the root. The toy
    // is not valid when the options leave it out.
    NodeHandle toy;
    NodeHandle greenBasket;

    // The white crate with its cables and the black base under it. The green
    // basket stands on it, but is a node of its own: hide both.
    NodeHandle crate;

    // Not valid when the options leave it out.
    NodeHandle cupboardSide;

    // What glows: the ceiling lamps' covers, and the day behind the curtain of
    // the outside window. For StagePose::scaleGlow().
    MaterialHandle lampCover;
    MaterialHandle daylight;

    ControlRoomAnchors anchors;
};

ControlRoomParts addControlRoom(StageBuilder& builder,
                                const ControlRoomOptions& options = {});
} // namespace Avenger::Sets
