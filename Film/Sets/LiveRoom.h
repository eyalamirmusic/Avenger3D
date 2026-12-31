#pragma once

#include "Film/Core/Stage.h"

// The live room: the dark, foam-lined recording room of the drum, vocal and
// sunburst-guitar shots. See 1.2 in reference/storyboard/bible.md.
//
// It is built in the bible's coordinates, which it shares with the control room:
// the bible's (x, y, z) is the stage's (x, y, -z), as the bible's z runs away
// from the viewer and the stage's towards it. So the room takes up x 3.75 to
// 6.95, y 0 to 2.5 and z -5.2 to -1.4, and the origin is the control room's
// corner, not this room's middle. The bible's "facing -X" is the stage's -X, its
// "facing -Z" the stage's +Z, which is the way performers face by default.
//
// Walls are named as on the bible's plan, z up: west is the window wall, north
// has the sockets, south the cupboards. All but the west one are one-sided, so a
// camera may stand outside and look in.
namespace Avenger::Sets
{
// A point of the bible's plan in the stage's space.
Vec3 fromBible(float x, float y, float z);

// Who the room is lit and dressed for.
enum class LiveRoomUse
{
    Drums,
    Guitar,
    Vocal,

    // The singer from low in front, with a cold light behind him.
    VocalBacklit
};

struct LiveRoomOptions
{
    // Off to light the room yourself; the lamp still glows.
    bool lights = true;

    // A simple bright room beyond the window. Off when the stage holds the
    // control room as well.
    bool backdrop = true;

    // The set's own simple banner and picture. Off to hang others at bannerPlace
    // and picturePlace; their nodes are not valid then.
    bool wallArt = true;
};

// The middle of the banner on the cupboards' fronts (1.0 x 0.9) and of the
// picture over the cream ledge (0.5 x 0.36), facing into the room.
TRS bannerPlace();
TRS picturePlace();

// Where a performer or a thing goes: a node on the floor whose +Z is its front.
struct LiveRoomAnchor
{
    NodeHandle node;
    Vec3 position;

    // About +Y; 0 faces +Z.
    float headingDegrees = 0.f;
};

struct LiveRoomAnchors
{
    // The drummer's stool, and the snare drum's centre.
    LiveRoomAnchor drums, drumKit;

    LiveRoomAnchor guitarNe, guitarWindow;
    LiveRoomAnchor vocalWindow, vocalDoor, vocalBanner, vocalFoam, vocalCorner;
    LiveRoomAnchor amplifier;

    // On the control room's side of the glass, for the hand with the tablet.
    LiveRoomAnchor windowHand;
};

// What was only there for one kind of shot.
struct LiveRoomDressing
{
    // Drums.
    NodeHandle mat, stickBag, carpetRoll, yellowTag;

    // Guitar.
    NodeHandle gigBag;

    // Vocals.
    NodeHandle foldingChair, blackBag;
};

// One set of lights for each use, a group each: the lamp's beam (RoomKey, a spot
// with a shadow), what it spreads (RoomSpill, a point light) and the window's
// glow (WindowGlow, a rect light), those two without shadows. The vocal set is
// on unless a take asks for another.
struct LiveRoomLights
{
    NodeHandle drums, guitar, vocal, vocalBacklit;
};

struct LiveRoomParts
{
    NodeHandle root;

    // Their local space: x along the wall to the right as seen from inside, y up,
    // z into the room, from the wall's left end on the floor.
    NodeHandle west, north, east, south;

    // Turns about its hinges (+Y); negative angles open it into the control room.
    NodeHandle birchDoor;

    NodeHandle greyDoor, window, glass, backdrop, ceiling, lamp;
    NodeHandle cupboards, banner, picture, socketStrip, jackBox;
    NodeHandle windowCable, cupboardCables, hangingCord;

    LiveRoomLights lights;
    LiveRoomDressing dressing;
    LiveRoomAnchors anchors;
};

LiveRoomParts addLiveRoom(StageBuilder& builder, const LiveRoomOptions& options = {});

// For pose() or a take's blocking: shows what was there in this use's shots and
// hides what was not.
void dressLiveRoom(StagePose& pose, const LiveRoomParts& parts, LiveRoomUse use);

// The same for the lights: one set on, the others off.
void lightLiveRoom(StagePose& pose, const LiveRoomParts& parts, LiveRoomUse use);

// For Look::environmentIntensity, which no pose can change: how much light there
// is around in this use, times what suits the vocal one.
float liveRoomSurroundings(LiveRoomUse use);
} // namespace Avenger::Sets
