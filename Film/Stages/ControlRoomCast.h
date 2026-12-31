#pragma once

#include "Film/Stages/ControlRoomStage.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string_view>
#include <vector>

// The people of the control room in a take: who is there, where, how he sits or
// stands, what he wears and what he holds. For use in a blocking.
//
//   const auto& stage = controlRoomStage();
//   const auto& bassist = stage.performers.of(CastMember::Bassist);
//
//   // The room first: the bench, the keyboard, a fitted instrument.
//   pose.place(stage.bench.root, stage.places.benchAtSofaFront);
//
//   // Where he is. This shows him; the rest of the cast stays hidden.
//   auto player = seated(pose, stage, CastMember::Bassist, ControlRoomSeat::Bench);
//   leanTorso(player.body, 6.f);                 // refine, then the hands
//   giveInstrument(pose, stage, CastMember::Bassist, player, HeldInstrument::Bass);
//   applyFigurePose(pose, bassist, player);      // always last
//
// Where the instrument is fitted to the footage already, the other way round:
//
//   shot.placeInstrument(pose, spot);
//   auto [player, fit] = seatedBehind(pose, stage, CastMember::Bassist, HeldInstrument::Bass);
//   applyFigurePose(pose, bassist, player);
//
// And at the red keyboard, wherever placeKeyboard() or the take has put it:
//
//   auto player = atKeyboard(pose, stage, {.isSeated = true});
//   handsOnKeys(pose, stage, player);
//   applyFigurePose(pose, stage.performers.keys, player);
//
// All places are in the stage's space. Everything that stands about is taken
// where the pose has it at the time of the call, so move furniture first.
namespace Avenger
{
// By the names in Characters/Cast.h; an empty one is what he usually wears in
// this room: the guitarist "emblem-long" without headphones, the others their
// first outfit.
struct Wearing
{
    std::string_view outfit {};
    std::string_view accessories {};
};

// ---- Where someone is. Each of these shows the member and nobody else, dresses
// him, and gives a calm pose to refine and to apply with applyFigurePose().

enum class ControlRoomSeat
{
    // By where they are in this room. In the duo (113, 118) the guitarist is at
    // the cupboards and the second man in the middle, on his left.
    SofaAtCupboards,
    SofaMiddle,
    SofaAtPiano,

    Bench,
    Stool,
    OfficeChair
};

// On the seat under the hips, +Z the way the sitter faces, as it is now.
TRS seatPlace(const StagePose& pose, const ControlRoomStage& stage, ControlRoomSeat seat);

struct Sitting
{
    // None faces as the seat does; see facingTowards().
    std::optional<float> facing;

    // From the seat's middle towards its front edge. None is 0.1 on the sofa,
    // which is deep, and 0 elsewhere.
    std::optional<float> forward;

    // As in Characters::SeatPlace.
    float lean = 8.f;
    float feetForward = 0.42f;
    float kneesApart = 0.32f;
    std::optional<Characters::FootPlace> leftFoot, rightFoot;
};

Characters::FigurePose seated(StagePose& pose,
                              const ControlRoomStage& stage,
                              Characters::CastMember member,
                              ControlRoomSeat seat,
                              const Sitting& how = {},
                              const Wearing& wearing = {});

// Where the footage has people on their feet.
enum class ControlRoomZone
{
    // The guitarist before the sofa, facing the room (059, 060, 064, 123).
    SofaFront,

    // Before the piano, facing the entrance (053, 088).
    PianoFront,

    // The bassist by the birch door, facing the entrance wall (097 to 100).
    Shelf,

    // The guitarist at the entrance wall, side-on to the shelf (083).
    Entrance,

    // The guitarist before the cupboards (078).
    Cupboards
};

// Change what the shot has otherwise and hand it to standing().
Characters::StandPlace standingPlace(ControlRoomZone zone);

Characters::FigurePose standing(StagePose& pose,
                                const ControlRoomStage& stage,
                                Characters::CastMember member,
                                const Characters::StandPlace& place,
                                const Wearing& wearing = {});

// Cross-legged; `position` is under the hips (the bassist by the amplifier, 088).
Characters::FigurePose seatedOnFloor(StagePose& pose,
                                     const ControlRoomStage& stage,
                                     Characters::CastMember member,
                                     const Vec3& position,
                                     float facing,
                                     float lean = 10.f,
                                     const Wearing& wearing = {});

// Along the sofa with the head at the piano's end (115). `recline` is from
// upright, 90 being flat.
Characters::FigurePose lyingOnSofa(StagePose& pose,
                                   const ControlRoomStage& stage,
                                   Characters::CastMember member,
                                   float recline = 58.f,
                                   const Wearing& wearing = {});

// Degrees about +Y, as every `facing` here.
float facingTowards(const Vec3& from, const Vec3& point);

// ---- At the red keyboard

struct AtKeyboard
{
    bool isSeated = true;

    // From the keyboard's middle; 0 is what the keyboard itself asks for
    // (KeyboardParts::playerPosition, 0.42), and 0.1 more for a seated player,
    // whose elbows need the room: where the fitted takes have the seat.
    float distance = 0.f;

    // Metres towards the bass end, and degrees, counter-clockwise from above.
    float towardsBass = 0.f;
    float turn = 0.f;

    // None is 20 seated and 16 standing.
    std::optional<float> lean;

    // What he sits on. `bringSeat` puts it under him; off leaves it where the
    // take has it, and he sits at its height all the same. Never the sofa.
    ControlRoomSeat seat = ControlRoomSeat::Bench;
    bool bringSeat = true;
};

// The keyboard player, facing the keys and looking at them.
Characters::FigurePose atKeyboard(StagePose& pose,
                                  const ControlRoomStage& stage,
                                  const AtKeyboard& how = {});

// Rests both hands on the keys, the middle fingers on these notes (MIDI). Gives
// the larger miss in metres.
float handsOnKeys(const StagePose& pose,
                  const ControlRoomStage& stage,
                  Characters::FigurePose& player,
                  int leftNote = 53,
                  int rightNote = 69);

// ---- With an instrument

enum class HeldInstrument
{
    RedBrownGuitar,
    SunburstGuitar,
    Bass
};

// Of the root, as it is now.
TRS instrumentPlace(const StagePose& pose,
                    const ControlRoomStage& stage,
                    HeldInstrument instrument);

// How well a player and an instrument go together, all in metres.
struct InstrumentFit
{
    TRS instrument;

    // Seated: from the right thigh up to the instrument, below 0 it is in the
    // thigh. Standing: how much higher than usual it hangs.
    float support = 0.f;

    // From the left shoulder's top to where the player's own strap was shaped
    // to lie on it: over about 0.03 it shows.
    float strap = 0.f;

    // From the middle of the seat to the hips, on the floor plan.
    float seat = 0.f;

    // What each hand misses, and how far the right forearm is off the body's
    // upper edge (below 0 it is in it; guitars only).
    float leftHand = 0.f;
    float rightHand = 0.f;
    float forearm = 0.f;
};

struct StrapLine
{
    Vec3 shoulder;
    Vec3 middleOfBack;
};

// Where a strap touches a player who holds the instrument by default, in the
// instrument's space: what the stage shapes the straps to.
StrapLine strapLineOn(const Characters::FigureParts& figure, HeldInstrument instrument, bool isSeated);

struct HandsOnInstrument
{
    bool left = true;
    bool right = true;

    // The one the fretting hand is at.
    float fret = 4.f;
    float leftElbowRaise = 0.f;
    float rightElbowRaise = 25.f;
};

// The left hand round the neck; the right one with the pick at the strings, or
// for the bass with two fingers on them. Shows the pick. Call it after anything
// that moves the body or the instrument.
void handsOnInstrument(StagePose& pose,
                       const ControlRoomStage& stage,
                       Characters::CastMember member,
                       Characters::FigurePose& player,
                       HeldInstrument instrument,
                       const HandsOnInstrument& hands = {},
                       InstrumentFit* fit = nullptr);

struct Holding
{
    // Degrees: the neck's end up; the front down (below 0 it looks up); and the
    // neck's end back (below 0 it is out in front). No rise is 20 seated and 28
    // standing.
    std::optional<float> rise;
    float lean = -6.f;
    float turn = -8.f;

    // Seated: from the hip joint along the right thigh to where it rests.
    float alongThigh = 0.21f;

    // On top of where it would be, in the player's axes.
    Vec3 shift {};

    // None shows it on someone standing only.
    std::optional<bool> hasStrap;
    Props::BassStrapStyle bassStrap = Props::BassStrapStyle::RedStitched;

    // None looks at the fretting hand.
    std::optional<Vec3> look;

    HandsOnInstrument hands;
};

// (a) Shows the instrument on the player: on his right thigh when he sits, on
// its strap when he stands. Turns his head and puts his hands on it; whoever
// moves the body afterwards calls handsOnInstrument() again.
InstrumentFit giveInstrument(StagePose& pose,
                             const ControlRoomStage& stage,
                             Characters::CastMember member,
                             Characters::FigurePose& player,
                             HeldInstrument instrument,
                             const Holding& how = {});

// The strap shaped to the instrument's player, and no other. giveInstrument()
// does it by itself; behind a fitted instrument it is the take's to call.
void wearStrap(StagePose& pose,
               const ControlRoomStage& stage,
               HeldInstrument instrument,
               bool isSeated,
               Props::BassStrapStyle bassStrap = Props::BassStrapStyle::RedStitched);

// A bass strap of a take's own, for a player who does not sit or stand as the
// straps above expect. Make one at namespace scope in the take's file: the stage
// builds it with everything else, and only wear() shows it.
class FittedBassStrap
{
public:
    // Poses the player as the take does and gives the strap that fits him, from
    // Performance::bassStrapOver(). Runs while the stage is built, so it must not
    // call controlRoomStage(); the instruments and performers it is given are
    // complete, and `scratch` is a pose to work in that nobody sees.
    using Fit = std::function<Props::BassStrapOptions(const ControlRoomStage& stage, StagePose& scratch)>;

    explicit FittedBassStrap(Fit fit);

    // Shows this strap and no other. As the player moves about the posture it was
    // made for, it follows his shoulder.
    void wear(StagePose& pose, const Characters::FigurePose& player, const TRS& bass) const;

    // For the stage, which builds them in this order.
    static const std::vector<Fit>& allFits();

private:
    std::size_t index;
};

// A bass strap is one stiff piece, shaped to a shoulder at `shaped`. Turns it
// about its two buttons and draws it in or out until it lies at `shoulder`. Both
// are in the bass's space.
void bendBassStrap(StagePose& pose,
                   const ControlRoomStage& stage,
                   NodeHandle strap,
                   const Vec3& shaped,
                   const Vec3& shoulder);

// The other man of the duo: someone on the player's left, whose right hand comes
// from below to the neck of the player's guitar. Gives the miss.
float reachForNeck(const StagePose& pose,
                   const ControlRoomStage& stage,
                   Characters::CastMember member,
                   Characters::FigurePose& other,
                   HeldInstrument instrument,
                   float fret = 5.f);

struct Behind
{
    // Degrees he faces to the left of where the instrument's front does.
    float turn = 0.f;
    float lean = 10.f;

    // Seated: from the hip joint along the right thigh to the instrument, and
    // what he sits on. `bringSeat` puts it under him; off leaves it alone and
    // takes its height only.
    float alongThigh = 0.21f;
    ControlRoomSeat seat = ControlRoomSeat::Bench;
    bool bringSeat = false;

    // Turns the bench's or the stool's top up or down, as far as it goes, before
    // the leg has to give: most of the fitted basses are 5 to 8 cm above the
    // thigh of someone on the bench as built.
    bool raiseSeat = false;
    float kneesApart = 0.32f;

    // None looks at the fretting hand.
    std::optional<Vec3> look;

    HandsOnInstrument hands;
};

struct PlayerBehind
{
    Characters::FigurePose player;
    InstrumentFit fit;
};

// (b) Puts the member where the instrument, which stays as the take has placed
// it, is on his thigh or hangs from his shoulder. A seated one lifts his right
// heel or stretches that leg to meet it; what is left over is in the fit. Shows
// neither instrument nor strap: that is the take's.
PlayerBehind seatedBehind(StagePose& pose,
                          const ControlRoomStage& stage,
                          Characters::CastMember member,
                          HeldInstrument instrument,
                          const Behind& how = {},
                          const Wearing& wearing = {});

PlayerBehind standingBehind(StagePose& pose,
                            const ControlRoomStage& stage,
                            Characters::CastMember member,
                            HeldInstrument instrument,
                            const Behind& how = {},
                            const Wearing& wearing = {});
} // namespace Avenger
