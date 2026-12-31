#pragma once

#include "Film/Core/Stage.h"
#include "Film/Core/StageBuilder.h"

#include <string>
#include <string_view>

// The film's electronic keyboards. All of them stand with the origin on the
// floor at the centre of their footprint, and their player on the -Z side
// facing +Z, as performers do: bass keys at +X, treble at -X, the control panel
// beyond the keys at +Z.
//
// Every point in these structs is in the space of the struct's `root` node, at
// rest.
namespace Avenger::Props
{
using EACPModels::Vector;

struct KeyboardKey
{
    // Pivots at the back of the key: turnX() with a positive angle presses it.
    NodeHandle node;

    // As MIDI counts: 60 is middle C.
    int note = 0;
    bool isBlack = false;

    // On the key's top, where a fingertip rests, and the same in the space of
    // the key's own node, for a finger that follows the key down.
    Vec3 fingertip;
    Vec3 fingertipOnKey;

    // How far the fingertip goes down, in metres, and the turn that takes it.
    float travel = 0.f;
    float pressedDegrees = 0.f;
};

enum class ControlKind
{
    // Turns about its node's Y; so does a data wheel.
    Knob,

    // Goes down along its node's Y.
    Button,

    // Slides along its node's Z.
    Slider,

    // Turns about its node's X: pitch and modulation wheels, joysticks.
    Wheel
};

// Something on a panel that a hand can move, its node's origin where it meets
// the panel (a wheel's is its axle).
struct KeyboardControl
{
    std::string name;
    ControlKind kind = ControlKind::Knob;
    NodeHandle node;

    // Where a fingertip touches it.
    Vec3 touch;
};

struct KeyBedOptions
{
    int lowestNote = 28;
    int highestNote = 100;
    Vec3 feltColour {0.09f, 0.006f, 0.008f};
};

// Origin at the back edge of the white keys' tops, in the middle of the range;
// treble at +X, the key fronts at +Z. Key points are in the root's space.
struct KeyBedParts
{
    NodeHandle root;
    Vector<KeyboardKey> keys;

    // Over all keys, and from their back to their front.
    float width = 0.f;
    float depth = 0.f;
};

// Keys, felt and the dark tray under them, for any range of notes.
KeyBedParts addKeyBed(StageBuilder& builder,
                      const KeyBedOptions& options = {},
                      const TRS& placement = {},
                      NodeHandle parent = {});

struct KeyboardParts
{
    // The key with this note, or null; the control with this name, or null.
    const KeyboardKey* findKey(int note) const;
    const KeyboardControl* findControl(std::string_view name) const;

    NodeHandle root;

    // The keyboard without its stand, for a tilt or a wobble. Its own axes are
    // the player's: +X to the treble, +Z towards the player.
    NodeHandle instrument;

    // In pitch order, from the bass.
    Vector<KeyboardKey> keys;
    Vector<KeyboardControl> controls;

    // Of the white keys' tops above the floor.
    float keyTopHeight = 0.f;

    // In the middle of the white keys' tops, all keys together.
    Vec3 keyboardCentre;

    // On the floor, where the player stands or the seat's middle goes.
    Vec3 playerPosition;

    // Of the instrument alone: width, height, depth.
    Vec3 size;
};

// `amount` 0 is at rest, 1 all the way down.
void pressKey(StagePose& pose, const KeyboardKey& key, float amount);

struct RedKeyboardOptions
{
    // Of the white keys' tops: 0.85 seated, 0.95 standing.
    float keyTopHeight = 0.9f;
    bool stand = true;
};

struct RedKeyboardParts : KeyboardParts
{
    NodeHandle stand;
    NodeHandle display;

    // The drawbars' lamps, inside the case and so unseen until lightDrawbars().
    NodeHandle drawbarLights;
};

// The first three drawbars glow, as in shots 063 and 090; they are pale otherwise.
void lightDrawbars(StagePose& pose, const RedKeyboardParts& keyboard);

// A 73 key stage keyboard, E to E, on an X stand: 1.08 x 0.36 x 0.12.
// Controls: "pitch-stick", "mod-wheel", "program-dial", "filter-dial",
// "synth-knob-1".., "effect-knob-1".., "part-button-1".. and more.
RedKeyboardParts addRedKeyboard(StageBuilder& builder,
                                const RedKeyboardOptions& options = {},
                                const TRS& placement = {},
                                NodeHandle parent = {});

struct WorkstationOptions
{
    // Standing or on a high seat; about 1.12 for the kneeling shots.
    float keyTopHeight = 0.95f;
    bool stand = true;

    // The one with a blank white screen that lies on its bass end.
    bool tablet = true;
};

struct WorkstationParts : KeyboardParts
{
    NodeHandle stand;
    NodeHandle display;
    NodeHandle tablet;
};

// An 88 key workstation, A to C, 1.45 x 0.44 x 0.14, on a tall black stand.
// Controls: "joystick", "data-wheel", "fader-1" to "fader-8", "pad-knob-1"..,
// "button-1"...
WorkstationParts addWorkstation(StageBuilder& builder,
                                const WorkstationOptions& options = {},
                                const TRS& placement = {},
                                NodeHandle parent = {});

struct SynthStationOptions
{
    // Of the white keys' tops, on the lower keyboard and on the synthesiser.
    float lowerKeyTopHeight = 0.75f;
    float upperKeyTopHeight = 1.05f;
    bool desk = true;

    // The one that lies on the lower keyboard, with its glowing music app.
    bool tablet = true;
};

struct SynthStationParts
{
    NodeHandle root;

    // The analogue synthesiser, 44 keys, F to C, 0.84 x 0.44 x 0.27, and the 73
    // key one below it, 1.2 x 0.34 x 0.09. Both use the station's root.
    KeyboardParts synth;
    KeyboardParts lower;

    NodeHandle desk;
    NodeHandle tablet;

    // The middle of the tablet's glass, where fingers play.
    Vec3 tabletCentre;
};

// Synthesiser over keyboard on a desk of 1.5 x 0.8.
SynthStationParts addSynthStation(StageBuilder& builder,
                                  const SynthStationOptions& options = {},
                                  const TRS& placement = {},
                                  NodeHandle parent = {});
} // namespace Avenger::Props
