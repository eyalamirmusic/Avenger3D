#pragma once

#include "Film/Audio/SongMap.h"
#include "Film/Characters/Figure.h"
#include "Film/Performance/TracedKeys.h"
#include "Film/Props/Keyboards.h"

#include <optional>
#include <string>
#include <vector>

// Playing a keyboard in time with the film's music, seated, standing or on the
// knees. See the section on keys in docs/claude/performance.md.
namespace Avenger::Performance
{
// White keys, counted from the lowest one of the keyboard as 0, as the takes'
// notes do: where the outer fingers are. Black keys between them belong to it.
struct KeyRange
{
    float first = 21.f;
    float last = 26.f;
};

enum class KeysPart
{
    // By how busy the music is: chords, broken chords or runs on the right,
    // chords and broken octaves on the left.
    Auto,

    // Struck again on the accents.
    Chords,

    // Held as long as the music allows.
    HeldChords,

    // A repeated figure on a chord, the hand staying where it is.
    BrokenChords,

    // Up and down the scale in sixteenths. Needs five white keys, and crosses
    // the thumb under where there are more.
    Runs,

    // On the keys, playing nothing.
    Still
};

struct HandPart
{
    KeyRange keys;
    KeysPart part = KeysPart::Auto;

    // The hand goes to and fro between `keys` and here, staying this many
    // sixteenths at each. For a hand that crosses the other again and again.
    std::optional<KeyRange> leapTo;
    int leapEvery = 4;

    // Film times. If there are any the hand strikes at these alone.
    std::vector<double> strikes;
};

// Another part between two film times, for one hand or both. The last one that
// holds a time counts.
struct KeysPassage
{
    double from = 0.0;
    double to = 0.0;
    std::optional<HandPart> left, right;
};

enum class HandAction
{
    // Off the keys, a hand's height over them.
    Lift,

    // Thrown up and outwards, open.
    Flourish,

    // Beside the face.
    Fist,

    Lap,

    // A loose fist over the lap, just off the front of the keys.
    OverLap,

    // On the control with this name, turning or pushing it.
    Control
};

// A hand that leaves the keys: on its way for `ease` seconds after `from`, back
// at `to`. It strikes nothing in between.
struct HandMoment
{
    Characters::Side side = Characters::Side::Left;
    double from = 0.0;
    double to = 0.0;
    HandAction action = HandAction::Lift;
    std::string control;
    double ease = 0.25;
};

// Something of the body or face, coming and going within `ease` seconds inside
// its two film times.
struct BodyMoment
{
    double from = 0.0;
    double to = 0.0;

    // The camera's eye for a look into the lens; in the stage.
    std::optional<Vec3> look;

    // Of the turn there, what the chest does. More to look over a shoulder.
    float chest = 0.15f;

    std::optional<Characters::Expression> face;

    // Degrees, more to the front, and to his left.
    float bend = 0.f;
    float sideways = 0.f;

    // 1 throws the head from side to side.
    float shake = 0.f;

    double ease = 0.25;
};

enum class KeysPosture
{
    Seated,

    // The hips sway and dip over the feet. What reaching for the keys costs in
    // height the legs make up for, so he stays as tall as the base pose.
    Standing,
    Kneeling
};

struct KeysPlaying
{
    HandPart left {.keys = {14.f, 20.f}};
    HandPart right {.keys = {24.f, 31.f}};
    std::vector<KeysPassage> passages;

    // A hand that has one follows it instead of its part and passages, and plays
    // nothing of its own. Hand moments still take it away.
    KeysTrace leftTrace, rightTrace;

    std::vector<HandMoment> handMoments;
    std::vector<BodyMoment> bodyMoments;

    // The hand on top when they cross. They do when the left is on higher keys
    // than the right.
    Characters::Side over = Characters::Side::Left;

    KeysPosture posture = KeysPosture::Seated;

    // Strikes more or fewer of the music's accents; how high the hands and
    // fingers go for them.
    float density = 1.f;
    float force = 1.f;

    // Degrees to the front, on top of the base pose.
    float bend = 4.f;

    // Degrees the head bows from the chest at most to see the hands; the eyes do
    // the rest. None is 16 when standing and no limit otherwise.
    std::optional<float> headBow;

    // Of everything that is not hands; 0 is still.
    float bodyMotion = 1.f;

    // 0 nods, 1 throws the head on every quarter.
    float headbang = 0.25f;

    // How often he looks up from his hands.
    float glances = 1.f;

    std::optional<Characters::Side> tapFoot = Characters::Side::Right;
    Characters::Expression face = Characters::Expression::Concentration;
    float faceAmount = 0.35f;

    // Other notes and other glances for the same music.
    int variation = 0;

    // None is the film's own.
    const SongMap* song = nullptr;
};

// One key going down under one finger: at the bottom from `time` to `release`.
struct KeyStrike
{
    double time = 0.0;
    double release = 0.0;
    Characters::Side side = Characters::Side::Left;
    Characters::Finger finger = Characters::Finger::Thumb;
    int note = 0;
    float strength = 0.f;
};

// The player's pose at a film time, from a base that seatAt(), standAt() or
// poseAt() gave, facing the keys; and the keys and controls moved on `pose`.
//
// `keyboardPlace` is where the keyboard's root is in the stage. If its keys were
// lifted from KeyboardParts::keyTopHeight, add as much to its height.
Characters::FigurePose playKeys(const Characters::FigureParts& player,
                                const Props::KeyboardParts& keyboard,
                                const TRS& keyboardPlace,
                                const Characters::FigurePose& base,
                                double filmTime,
                                const KeysPlaying& how,
                                StagePose& pose);

// What both hands strike between two film times, in order of time.
std::vector<KeyStrike> strikesOf(const Props::KeyboardParts& keyboard,
                                 const KeysPlaying& how,
                                 double from,
                                 double to);
} // namespace Avenger::Performance
