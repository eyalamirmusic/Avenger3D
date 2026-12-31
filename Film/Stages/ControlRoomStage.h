#pragma once

#include "Film/Characters/Cast.h"
#include "Film/Core/Look.h"
#include "Film/Core/Stage.h"
#include "Film/Props/Amp.h"
#include "Film/Props/Bass.h"
#include "Film/Props/Cables.h"
#include "Film/Props/Guitars.h"
#include "Film/Props/Keyboards.h"
#include "Film/Props/Pedals.h"
#include "Film/Props/Piano.h"
#include "Film/Props/Seats.h"
#include "Film/Props/Sofa.h"
#include "Film/Sets/ControlRoom.h"

#include <array>
#include <vector>

// The stage "control-room": the bright room with everything that stands, lies or
// is played in it, and its light sets. Every take filmed there uses this one
// stage, and picks in its blocking who and what is there.
//
// Coordinates are those of Sets/ControlRoom.h: metres, the origin at the floor
// corner between the entrance wall and the sofa wall, project (x, y, z) = bible
// (x, y, -z). The room and all below are children of the stage itself or of the
// room's root, which is not moved: every place is in the stage's space.
//
// As the stage's own pose() has it: the General lights; the red keyboard at the
// sofa at seated height; the bench at the piano, the chair by the desk; both
// pedals on the floor in front of the sofa; stool and amplifier parked at the
// entrance wall; the doll on the piano; the sofa empty; hand-held things, the
// performers and the deep cupboard's side at the sofa's end (room.cupboardSide)
// hidden.
namespace Avenger
{
inline constexpr auto controlRoomStageId = "control-room";

// How the room is lit. In brackets the setups each set is meant for.
enum class ControlRoomLights
{
    // Bright, flat, cool white from the two ceiling lamps, on by default.
    // [keys: sofa-front-left-canted, crossed-hands-front, hands-high-front,
    // high-front-left, front-high, hands-bass-end-high, treble-end-canted,
    // hands-top-down, front-right-bent-over, back-right-high,
    // treble-end-face-by-keys, front-right-canted; bassist: low-from-bridge,
    // overhead, seated-front, from-headstock, profile-sofa, seated-by-amp,
    // on-piano-stool; guitarist: sunburst-body-sofa-blue-top,
    // seated-past-headstock, seated-overhead, seated-body-front,
    // seated-high-front, fretboard-close-neck-side, duo-sofa-front,
    // standing-past-headstock, standing-front-right-full,
    // leaning-profile-canted; pedal: red-topdown-shoe, blue-topdown-shoe]
    General,

    // The same, warm white and even.
    // [keys/sofa-front-standing; bassist: standing-walk, plucking-ecu;
    // guitarist/standing-front-handheld]
    Warm,

    // One hard, cold blue lamp above the sofa and little else.
    // [guitarist: bowed-high-front-cold, fretboard-front-level,
    // sofa-recline-high]
    Cold,

    // Backlight: a blown-out window by the piano, the room in half shadow.
    // [keys/arms-from-below; bassist/standing-sunglasses;
    // guitarist/standing-from-guitar-tail]
    Window,

    // A soft white pool in front of the piano, dark all around.
    // [keys: side-right-face-to-camera, hands-synth-knobs-dark;
    // bassist/pickups-ecu-piano]
    Pool,

    // One dim warm lamp over the pedals.
    // [pedal/red-from-player-barefoot]
    Dim
};

inline constexpr auto controlRoomLightSets = 6;

// Groups of lights. One is on at a time; the backdrop's lamp, behind the window
// to the live room, belongs to none and stays on. Each has at most two spots
// with shadow maps, so a take can add two spots of its own.
struct ControlRoomLightSets
{
    // In the order of ControlRoomLights.
    std::array<NodeHandle, controlRoomLightSets> sets;
    NodeHandle backdrop;

    NodeHandle of(ControlRoomLights lights) const
    {
        return sets[static_cast<std::size_t>(lights)];
    }
};

enum class KeyboardPlace
{
    // In front of the sofa, the player's back to it (shots 011, 029, 123, 127).
    // The default.
    Sofa,

    // The player's back to the piano (019 to 025, 035 to 039).
    Piano,

    // The player beside the desk (063, 079, 090, 092, 109).
    Desk
};

// What the sofa has on it. Each belongs to a session.
enum class SofaDressing
{
    Nothing,

    // Brown bag and a hand-held microphone: 011, 016 to 018.
    BagAndMicrophone,

    // Silver laptop on a checked cloth: 029 to 031.
    Laptop,

    // Drum head, flight case and media player: 043, 059, 094 to 101.
    GuitarSession,

    // Blue software box and a leaflet: 123, 127, 130.
    SoftwareBox
};

// Where the one orange doll is.
enum class DollPlace
{
    // Lying on the lid: 037 to 039. The default.
    PianoLid,

    // 043.
    Sofa,

    // On the birch counter between the sofa and the cupboards: 115, 123.
    Counter
};

// Placements for StagePose::place(), in the stage's space.
struct ControlRoomPlaces
{
    // By KeyboardPlace; use placeKeyboard(), which sets the height as well.
    std::array<TRS, 3> keyboard;

    // Where the player of each stands or sits, on the floor, facing the keys.
    std::array<TRS, 3> keyboardPlayer;

    // The bench: under the piano (default); where the keyboard player sits at
    // the sofa (029); where the bassist sits before the sofa (045, 061, 068).
    TRS benchAtPiano;
    TRS benchAtKeyboard;
    TRS benchAtSofaFront;

    // The stool: at the entrance wall, out of every shot (default); where the
    // bassist sits on it (110, 115).
    TRS stoolParked;
    TRS stoolAtShelf;

    // The office chair: by the desk (default); as the keyboard player's seat at
    // the sofa (011, 016 to 018); at the picture's left edge in 037.
    TRS chairAtDesk;
    TRS chairAtKeyboard;
    TRS chairByPiano;

    // The amplifier: at the entrance wall, out of every shot (default); beside
    // the bassist on the floor (088, 125, 129); at the sofa's end (081).
    TRS ampParked;
    TRS ampAtShelf;
    TRS ampBySofa;

    // On the floor before the sofa, the switches towards it.
    TRS redPedal;
    TRS bluePedal;

    // Without a player. No shot has a guitar alone; these are for wides.
    TRS redBrownGuitarAtRest;
    TRS sunburstGuitarAtRest;
    TRS bassAtRest;
    TRS pickAtRest;
};

// Everyone who appears here, each once with all they wear, and hidden until a
// take shows them. ControlRoomCast.h puts them in their places, in their clothes
// and at their instruments, and has an example.
struct ControlRoomPerformers
{
    // Throws std::invalid_argument for someone who is never in this room.
    const Characters::FigureParts& of(Characters::CastMember member) const;

    Characters::FigureParts keys;
    Characters::FigureParts bassist;
    Characters::FigureParts guitarist;
    Characters::FigureParts secondMan;

    // Shaped to the shoulder of who plays the instrument, when he holds it as
    // giveInstrument() does by default; it shows them. Children of the
    // instruments, hidden on their own. The bass's go by Props::BassStrapStyle.
    struct Straps
    {
        std::array<NodeHandle, 3> bass;
        NodeHandle redBrown;
        NodeHandle sunburst;
    };

    Straps seatedStraps;
    Straps standingStraps;

    // Bass straps for one posture each, which a take has asked for with a
    // FittedBassStrap (ControlRoomCast.h); it shows them.
    struct FittedStrap
    {
        NodeHandle node;

        // Where it lies on the shoulder, in the bass's space.
        Vec3 shoulder;
    };

    std::vector<FittedStrap> fittedBassStraps;
};

struct ControlRoomStage
{
    Sets::ControlRoomParts room;

    Props::SofaParts sofa;
    Props::PianoParts piano;
    Props::PianoBenchParts bench;
    Props::StoolParts stool;
    Props::OfficeChairParts officeChair;

    // Built at standing height. At another height the instrument moves in the
    // root's space: add keyboardLift() to the y of its key and control points.
    Props::RedKeyboardParts keyboard;
    Props::AmpParts amp;
    Props::PedalParts redPedal;
    Props::PedalParts bluePedal;

    // Hand-held: hidden until a take shows the root. The straps are children of
    // their instruments, hidden on their own: show them too. They have a shape
    // of their own that suits nobody exactly, for shots without a player;
    // performers.seatedStraps and .standingStraps are shaped to the players.
    Props::GuitarParts redBrownGuitar;
    NodeHandle redBrownStrap;
    Props::GuitarParts sunburstGuitar;
    NodeHandle sunburstStrap;
    Props::BassParts bass;

    // By Props::BassStrapStyle; show one.
    std::array<NodeHandle, 3> bassStraps;
    NodeHandle pick;

    // See dressSofa() and placeDoll().
    std::array<NodeHandle, 5> sofaDressings;

    // Parts of the GuitarSession, to hide on their own.
    NodeHandle drumHead;
    NodeHandle mediaPlayer;
    NodeHandle dollOnPiano;
    Props::DollParts doll;

    // The silver flight case, part of the GuitarSession; on the piano in 088.
    NodeHandle flightCase;
    NodeHandle flightCaseOnPiano;

    // On the floor: between the pedals and around them, and by the desk.
    NodeHandle pedalCables;
    NodeHandle deskCables;

    ControlRoomLightSets lights;
    ControlRoomPlaces places;
    ControlRoomPerformers performers;
};

// Builds the stage the first time. Never call it from build() or pose().
const ControlRoomStage& controlRoomStage();

// Switches exactly one set on, and the lamps' and the window's glow with it.
void useLights(StagePose& pose, const ControlRoomStage& stage, ControlRoomLights lights);

// Exposure, surrounding light and grade that belong to a set, for the take.
Look controlRoomLook(ControlRoomLights lights);

// Of the white keys' tops above the floor: 0.95 standing (063, 079, 090, 109,
// 123, 127, 130), 0.85 seated (all others).
inline constexpr auto standingKeyHeight = 0.95f;
inline constexpr auto seatedKeyHeight = 0.85f;

inline constexpr float keyboardLift(float keyTopHeight)
{
    return keyTopHeight - standingKeyHeight;
}

void placeKeyboard(StagePose& pose,
                   const ControlRoomStage& stage,
                   KeyboardPlace place,
                   float keyTopHeight);

void dressSofa(StagePose& pose, const ControlRoomStage& stage, SofaDressing dressing);
void placeDoll(StagePose& pose, const ControlRoomStage& stage, DollPlace place);
} // namespace Avenger
