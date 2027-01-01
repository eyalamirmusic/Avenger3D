#pragma once

#include "Film/Audio/SongMap.h"
#include "Film/Characters/Figure.h"
#include "Film/Props/Guitars.h"

#include <optional>

// A guitarist who holds and plays either of the film's guitars, as a function of
// film time. See docs/claude/performance.md.
//
// The guitar follows the player (a gallery, a wide shot):
//
//   auto base = seatAt(player, {...});
//   auto place = holdGuitar(player, guitar, base, t, how, hold);
//   stage.place(guitar.root, place);
//   auto pose = playGuitar(player, guitar, place, base, t, how, stage);
//   applyFigurePose(stage, player, pose);
//
// Or the player comes to a guitar that a take has placed (close-ups):
//
//   auto base = guitaristAt(player, guitar, place, hold);
//   auto pose = playGuitar(player, guitar, place, base, t, how, stage);
//
// Placements are the stage's: the guitar's and the pick's nodes need parents
// without a placement, as figures do.
namespace Avenger::Performance
{
using Characters::FigureParts;
using Characters::FigurePose;
using Characters::Side;
using EACPModels::Vector;
using Props::GuitarParts;

// Hands read off the footage: see TracedGuitar.h.
struct GuitarTrace;

enum class GuitarStyle
{
    // Shapes held for a bar or so, strummed.
    Chords,

    // A line, one finger and one string at a time.
    SingleNotes,

    // Low two and three string shapes, short strokes near the bridge under the
    // heel of the hand.
    Muted,

    // Hands on the strings, not playing.
    Resting
};

// What the hands do.
struct GuitarPart
{
    GuitarStyle style = GuitarStyle::Chords;

    // Where the index finger is about, and how far it goes from there.
    float fret = 3.f;
    float wander = 3.f;

    // The size of the picking hand's strokes.
    float energy = 1.f;

    // Strokes where nothing is heard: 0 leaves them out, 1 plays every one, for
    // shots that show steady fast picking.
    float fill = 0.f;

    // Sixteenths to a stroke, and to a chord or a position of the lead hand.
    int stroke = 1;
    int change = 16;

    // Another number, another part of the same kind.
    unsigned variation = 0;
};

// A part for a while instead of the usual one.
struct GuitarMoment
{
    double from = 0.0;
    double to = 0.0;
    GuitarPart part;

    // Seconds to change over at either end, inside the moment.
    double ease = 0.25;
};

enum class GuitarLook
{
    FrettingHand,
    PickingHand,
    Ahead,

    // At `point`: the lens, another player.
    Point
};

struct GuitarGlance
{
    double from = 0.0;
    double to = 0.0;
    GuitarLook at = GuitarLook::Point;
    Vec3 point;
    std::optional<Characters::FacePose> face;
    double ease = 0.3;
};

struct GuitarPlaying
{
    GuitarPart part;
    Vector<GuitarMoment> moments;

    GuitarLook look = GuitarLook::FrettingHand;
    Vec3 lookPoint;
    Vector<GuitarGlance> glances;

    // Degrees the back bows over the guitar on top of the base pose.
    float bow = 0.f;

    // How much the body goes with the beat; 0 leaves breathing.
    float rock = 1.f;

    // A heel that lifts with the beat, in degrees; the right one.
    float footTap = 0.f;

    // Which hands play. The others stay as in the base pose: two men on one
    // guitar are two calls, one of them with `isPicking` off, which also leaves
    // the strings alone.
    bool isFretting = true;
    bool isPicking = true;

    // Of the hand on the neck. A man at the headstock's side reaches over with
    // his right one.
    Side frettingSide = Side::Left;

    // Degrees the fretting forearm comes from the headstock's side.
    float slant = 24.f;

    // Both hands follow this instead of `part` and `moments`, which then only say
    // how hard the strokes are. It has to outlive the call; `frettingSide` and
    // `slant` have no say. GuitarNotes.h makes one from the song's own notes.
    const GuitarTrace* trace = nullptr;

    // From addGuitarPick(), or none.
    NodeHandle pick;

    // The film's, if none is given.
    const SongMap* song = nullptr;

    // Sixteenths from the grid's start to a beat, for the nod.
    double beatOffset = 0.0;
};

enum class GuitarPosture
{
    // The waist on the right thigh.
    Seated,

    // On a strap.
    Standing,

    // On the stomach of someone lying back.
    LyingBack
};

struct GuitarHold
{
    GuitarPosture posture = GuitarPosture::Seated;

    // Degrees the neck rises, points away to the front, and the strings face
    // upwards. guitaristAt() uses only `forward`: the rest is the guitar's.
    float rise = 20.f;
    float forward = 18.f;
    float faceUp = 10.f;

    // The guitar's origin when standing or lying: metres above the hip joints
    // along the spine, and to the player's left.
    float height = 0.05f;
    float across = -0.06f;

    // Only for guitaristAt(). Without a facing it follows from `forward`,
    // without a seat's height from the guitar's, and without a lean he sits at
    // 14 degrees and stands at 3.
    std::optional<float> facing;
    std::optional<float> seatHeight;
    std::optional<float> lean;
    float floorHeight = 0.f;
    float recline = 50.f;
};

// Where the guitar is against the player's body, which is the base pose with
// the life that playGuitar() gives it at that time.
TRS holdGuitar(const FigureParts& player,
               const GuitarParts& guitar,
               const FigurePose& base,
               double filmTime,
               const GuitarPlaying& how = {},
               const GuitarHold& hold = {});

// The base pose of someone who holds a guitar that is there already. Only the
// posture's height can be off (a given seat, a standing man's strap):
// measureGuitar() says by how much.
FigurePose guitaristAt(const FigureParts& player,
                       const GuitarParts& guitar,
                       const TRS& guitarPlace,
                       const GuitarHold& hold = {});

// The player's pose. Turns the guitar's strings, and places the pick.
FigurePose playGuitar(const FigureParts& player,
                      const GuitarParts& guitar,
                      const TRS& guitarPlace,
                      const FigurePose& base,
                      double filmTime,
                      const GuitarPlaying& how,
                      StagePose& pose);

// A strap from the horn over the left shoulder and down the back, shaped to this
// player in this pose with the guitar there. Rigid: build one for each posture.
NodeHandle addWornStrap(StageBuilder& builder,
                        const FigureParts& player,
                        const FigurePose& pose,
                        const GuitarParts& guitar,
                        const TRS& guitarPlace,
                        const Props::StrapOptions& options = {});

// Metres. How a played pose fits the guitar.
struct GuitarFit
{
    // From the guitar's back to the shirt, and from its waist down to the right
    // thigh. Below 0 they are inside.
    float body = 0.f;
    float lap = 0.f;

    // The fingers that hold strings down, the worst of them, and the pick's tip.
    float frettingMiss = 0.f;
    float pickingMiss = 0.f;

    // From the middle of the picking forearm to the guitar's `forearmRest`: about
    // 0.045 lies on it. Seated it is 0.1, as the arm comes over the edge nearer
    // to the end button.
    float forearm = 0.f;
};

GuitarFit measureGuitar(const FigureParts& player,
                        const GuitarParts& guitar,
                        const TRS& guitarPlace,
                        const FigurePose& played,
                        double filmTime,
                        const GuitarPlaying& how);

// The film times of the strokes the picking hand plays from one time to another.
Vector<double> guitarStrokes(double from, double to, const GuitarPlaying& how);
} // namespace Avenger::Performance
