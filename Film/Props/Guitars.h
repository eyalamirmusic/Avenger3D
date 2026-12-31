#pragma once

#include "Film/Core/StageBuilder.h"

#include <array>
#include <functional>
#include <optional>

// The film's two electric guitars, a strap and a pick.
//
// A guitar's own axes: the neck points to +X, the player's left, the strings
// face +Z and the low strings are on the +Y side, so an unturned guitar hangs
// level in front of a player who faces +Z. The origin is where it rests on the
// thigh or the hip: the deepest point of the waist in the body's lower (treble)
// edge, halfway through its thickness. Everything in GuitarParts is relative to
// the root, in metres.
//
// Both are 1.0 long (x from -0.26 to 0.75), 0.32 (sunburst) or 0.33 (red-brown)
// across the body (y from -0.04 to 0.28) and 0.044 deep, 0.085 with the vibrato
// arm (sunburst) or 0.065 with the knobs (red-brown).
// Strings count from 0, the thick low E at the top, to 5, the thin high e.
namespace Avenger::Props
{
constexpr auto guitarStringCount = 6;

// Where things are along the neck.
struct Fretboard
{
    // From the bridge's saddles to fret `number`; 0 is the nut.
    float fretDistance(float number) const;

    // Where a fingertip presses string `string` down for fret `number` (1 and
    // up): the squashed string's top, a quarter of the way back from the fret to
    // the one before it. Fractions are fine, for slides. 0 is on the nut.
    Vec3 fretPoint(int string, float number) const;

    // Where the open string runs over the same place.
    Vec3 openPoint(int string, float number) const;

    // Straight out of the board there. It is slightly rounded across.
    Vec3 normalAt(int string, float number) const;

    // On the back of the neck, in the middle, behind the place where fingers
    // press fret `number`: the thumb's pad. It faces -Z.
    Vec3 thumbPoint(float number) const;

    // The neck's half width there, for a thumb hooked over its upper edge.
    float halfWidth(float number) const;

    // The builders' measurements. Distances run from the saddles along +X, and
    // y from the middle of the neck.
    float halfWidthAt(float distance) const;
    float surfaceAt(float y) const;
    float backAt(float distance) const;
    float stringYAt(int string, float distance) const;
    Vec3 stringPointAt(int string, float distance) const;
    float pressedDistance(float number) const;

    int frets = 22;
    float scale = 0.648f;
    float halfWidthAtNut = 0.0212f;
    float halfWidthAtEnd = 0.0282f;
    float end = 0.172f;
    float radius = 0.241f;
    float top = 0.031f;
    float thickness = 0.0055f;
    float fretHeight = 0.0011f;
    float action = 0.0038f;
    float depthAtNut = 0.0155f;
    float depthAtEnd = 0.0175f;
    float stringSpreadAtNut = 0.035f;
    float stringSpreadAtBridge = 0.0525f;

    // Of the saddles' middle, from the guitar's origin.
    Vec3 origin;
};

struct GuitarParts
{
    NodeHandle root;

    // The part of each string that sounds. Its pivot is the saddle, so a
    // fraction of a degree of turn makes it swing; a slightly shorter one still
    // reaches the fret it is pressed at.
    std::array<NodeHandle, guitarStringCount> strings;

    // Buttons on the headstock, turning about their local Y; by string.
    std::array<NodeHandle, guitarStringCount> tuners;

    // Turn about their local Y, volume first. The red-brown one has three.
    EACPModels::Vector<NodeHandle> knobs;

    // Rocks about its local Y.
    NodeHandle selector;

    // Pivot in the bridge, turning about Z to swing it aside and about Y to dip
    // it. Only the sunburst has one.
    NodeHandle vibratoArm;

    Fretboard fretboard;
    std::array<Vec3, guitarStringCount> nut;
    std::array<Vec3, guitarStringCount> saddle;

    // On each string between the neck and the bridge pickup, where the pick is.
    std::array<Vec3, guitarStringCount> pickPoints;

    // Vibrato arm's end, at rest.
    std::optional<Vec3> armTip;

    // The outer faces of the two strap buttons, and which way they point.
    Vec3 hornButton, hornDirection;
    Vec3 endButton, endDirection;

    // The body's upper edge under the picking arm, and out of the body there.
    Vec3 forearmRest, forearmNormal;

    // Where the cable leaves the plug, and its direction.
    Vec3 cable, cableDirection;
};

struct GuitarOptions
{
    TRS placement;
    NodeHandle parent;

    // A plug in the jack, for a cable of your own from `cable`.
    bool hasPlug = true;
};

// Three-colour sunburst, S-style: 22 frets, white guard, two single coils and a
// double one, vibrato bridge, six tuners in line. About 136,000 triangles.
GuitarParts addSunburstGuitar(StageBuilder& builder, const GuitarOptions& options = {});

// Dark red-brown with a carved top and cream binding: 24 frets, two black
// humbuckers, strings through the body, three tuners a side. About 133,000
// triangles.
GuitarParts addRedBrownGuitar(StageBuilder& builder, const GuitarOptions& options = {});

struct StrapOptions
{
    float width = 0.05f;

    // How far behind the shoulder it comes down the player's back.
    float backDepth = 0.22f;

    // Straight through these, from the horn to the end button, instead of the
    // usual way over the shoulder.
    EACPModels::Vector<Vec3> path;
    Vec3 colour {0.012f, 0.012f, 0.013f};
};

// A woven strap with leather ends, from the horn's button over `shoulder`, down
// the back and round to the end button. `shoulder` is the top of the player's
// left shoulder in the guitar's own space; the strap is a child of its root.
NodeHandle addGuitarStrap(StageBuilder& builder,
                          const GuitarParts& guitar,
                          const Vec3& shoulder,
                          const StrapOptions& options = {});

struct PickOptions
{
    TRS placement;
    NodeHandle parent;
    Vec3 colour {0.55f, 0.02f, 0.015f};
};

// 26 by 30 mm. The origin is where thumb and finger hold it, the tip points to
// -Y, 18 mm below, and its faces to +Z and -Z.
NodeHandle addGuitarPick(StageBuilder& builder, const PickOptions& options = {});
} // namespace Avenger::Props
