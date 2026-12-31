#pragma once

#include "Film/Core/Stage.h"

#include <array>
#include <optional>

// The bassist's 5-string: a natural walnut body with a long upper horn, two black
// bar pickups, a black bridge with round cut-outs and a pale 3+2 headstock.
// 1.16 long, its body 0.34 wide and 0.04 thick, scale 0.864.
//
// It is hand-held. The origin is where the body rests against the player: on the
// flat back of the body (z = 0), under the middle string, above the waist of the
// lower edge that sits on the right thigh. The neck points along +X, the player's
// left; +Y is up, towards the low B string and the player's face; the strings
// and the front face +Z, away from the player. Tilting the neck up is a turnZ of
// the root.
//
// Positions below are in this space. String 0 is the low B, nearest the player's
// face, and string 4 the G. Fret 0 is the nut; a fraction lies between frets, so
// a finger that stops fret 5 presses at about 4.7.
namespace Avenger::Props
{
inline constexpr auto bassStrings = 5;
inline constexpr auto bassFrets = 24;
inline constexpr auto bassScale = 0.864f;

namespace BassGeometry
{
inline constexpr auto saddleX = -0.14f;
inline constexpr auto nutX = saddleX + bassScale;
inline constexpr auto bodyFront = 0.04f;

// How far along the neck from the nut, in metres, in equal temperament.
float fretDistance(float fret);
float fretX(float fret);

float stringRadius(int string);

// The middle of the string where it leaves the saddle and the nut, and anywhere
// between them.
Vec3 saddle(int string);
Vec3 nut(int string);
Vec3 stringAt(int string, float x);

struct FretPosition
{
    // The middle of the string at rest, and the wood below it, where a fingertip
    // presses it down.
    Vec3 string;
    Vec3 board;

    // Out of the fretboard, which is rounded.
    Vec3 normal;
};

FretPosition fretPosition(int string, float fret);

struct NeckBack
{
    // Where the thumb lies: the middle of the neck's back, and the way out of
    // it, away from the board.
    Vec3 middle;
    Vec3 normal;

    // From the middle to either edge of the board, and from the board's face to
    // the back.
    float halfWidth = 0.f;
    float thickness = 0.f;
};

NeckBack neckBack(float fret);

// Pickup 0 is the one by the bridge. The middle of its flat top.
inline constexpr auto pickupCount = 2;
Vec3 pickupTop(int pickup);

// On the string's front, straight above the pickup's middle: the finger pad's
// place just before it plucks.
Vec3 pluckPoint(int string, int pickup);

// The upper end of a pickup's top, where the thumb is anchored.
Vec3 thumbRest(int pickup);
} // namespace BassGeometry

struct BassOptions
{
    std::string name = "Bass";
    TRS placement {};
    NodeHandle parent {};
};

inline constexpr auto bassKnobCount = 5;

struct BassParts
{
    NodeHandle root;

    // Each string is two straight parts that meet above the pickup by the neck:
    // one turns at the saddle, the other at the nut. See pluckString().
    std::array<NodeHandle, bassStrings> stringsAtSaddle;
    std::array<NodeHandle, bassStrings> stringsAtNut;

    // Turn about their own +Y: the knobs' way out of the body, the tuning keys'
    // shafts.
    std::array<NodeHandle, bassKnobCount> knobs;
    std::array<NodeHandle, bassStrings> tuners;

    // The strap buttons' ends, and their ways out of the body.
    Vec3 hornButton;
    Vec3 hornButtonOutwards;
    Vec3 tailButton;
    Vec3 tailButtonOutwards;

    // The outer face and the way out: a CableEnd.
    Vec3 jack;
    Vec3 jackOutwards;
};

BassParts addBass(StageBuilder& builder, const BassOptions& options = {});

// Moves the string sideways where its two parts meet, by an offset in the bass's
// own space; a loud note swings by about 2 mm across the neck.
void pluckString(StagePose& pose, const BassParts& bass, int string, const Vec3& offset);

enum class BassStrapStyle
{
    // Black leather with red dashed stitches and a white backing that shows at
    // the edges: most setups.
    RedStitched,

    // Light grey with a pattern of punched holes: with the sunglasses.
    LightPunched,

    // Plain dark grey-brown: the walk.
    PlainDark
};

// The chest under a strap, in the bass's space, for a player who leans: without
// it the strap is laid as over someone upright.
struct BassStrapChest
{
    struct Point
    {
        Vec3 position;
        Vec3 outwards;
    };

    // How the chest is turned: +Y to the neck, +Z to the front.
    Quat turn;

    // What the strap passes from the horn up to the shoulder.
    std::array<Point, 3> front;
};

struct BassStrapOptions
{
    BassStrapStyle style = BassStrapStyle::RedStitched;

    // The strap's inside at the top of the player's left shoulder, in the bass's
    // space.
    Vec3 shoulder {0.17f, 0.42f, -0.1f};

    // Where it crosses the middle of the player's back.
    Vec3 middleOfBack {-0.02f, 0.2f, -0.27f};

    float width = 0.07f;

    // Of the woven ones, linear, instead of the style's own.
    std::optional<Vec3> colour {};
    std::optional<BassStrapChest> chest {};
};

// From the horn's button up the chest, over the shoulder, across the back and
// around the right side to the button at the tail. A child of the bass.
NodeHandle addBassStrap(StageBuilder& builder,
                        const BassParts& bass,
                        const BassStrapOptions& options = {});
} // namespace Avenger::Props
