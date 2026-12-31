#pragma once

#include "Film/Audio/SongMap.h"
#include "Film/Characters/Figure.h"
#include "Film/Props/Bass.h"

#include <optional>
#include <vector>

// The bassist at work: how he and his bass are held together, how he walks with
// it, and how he plays it in time with the music. See
// docs/claude/performance.md.
//
// All places are the stage's, and everything depends on its arguments alone. The
// bass must not hang from a node with a placement of its own.
namespace Avenger::Performance
{
// ---------------------------------------------------------------------------
// The player and his bass together.

enum class BassPosture
{
    // On a bench or stool, the bass's waist on the right thigh.
    Seated,

    // On the floor or a low seat, the legs crossed.
    CrossLegged,

    // The bass on its strap.
    Standing
};

struct BassHold
{
    BassPosture posture = BassPosture::Seated;

    // Degrees: how far the neck rises, how far the front looks up, and how far
    // the neck points forwards of the player's left.
    float rise = 22.f;
    float tilt = 12.f;
    float forwards = 10.f;

    // Standing: the bass's origin above the hip joints, in metres.
    float height = 0.1f;
};

// A posed player to his bass: where the bass is. Standing, it is fixed to the
// chest, so the strap stays on the shoulder.
TRS holdBass(const Characters::FigureParts& player,
             const Characters::FigurePose& pose,
             const BassHold& how = {});

// The strap that fits this player with the bass there. For build(): a strap is
// one stiff mesh on the bass.
Props::BassStrapOptions bassStrapFor(const Characters::FigureParts& player,
                                     const Characters::FigurePose& pose,
                                     const TRS& bassPlace,
                                     Props::BassStrapStyle style);

// The same for a player who leans or twists: it also follows his chest from the
// horn up to the shoulder, and lies flat on him however he is turned.
Props::BassStrapOptions bassStrapOver(const Characters::FigureParts& player,
                                      const Characters::FigurePose& pose,
                                      const TRS& bassPlace,
                                      const Props::BassParts& bass,
                                      Props::BassStrapStyle style);

struct BehindBass
{
    BassPosture posture = BassPosture::Seated;

    // Of the seat, and of the floor under it. Standing needs only the floor.
    float seatHeight = 0.5f;
    float floorHeight = 0.f;

    // Degrees: the chest to the front, and all of him to his left of the way the
    // bass faces.
    float lean = 10.f;
    float turn = 8.f;

    // How far the middle of the hips is from the bass's origin, towards the
    // neck.
    float alongNeck = 0.09f;
};

struct BassFit
{
    Characters::FigurePose pose;

    // Where the hips came to be, on the seat's surface or the floor.
    Vec3 seat;

    // In metres. From the thigh to the bass's waist, below 0 when the bass sinks
    // in; and from the shirt to the back of the bass.
    float thighGap = 0.f;
    float bellyGap = 0.f;
};

// A placed bass to its player: seats or stands him behind it, the shirt against
// its back. The bass does not move; the gaps say how well it suits him.
BassFit playerBehind(const Characters::FigureParts& player,
                     const TRS& bassPlace,
                     const BehindBass& how = {});

// ---------------------------------------------------------------------------
// The walk.

struct WalkPoint
{
    double time = 0.0;

    // On the floor, under the hips.
    Vec3 position;
    float facing = 0.f;
};

struct BassWalk
{
    // In order of time. He stands still before the first and after the last.
    std::vector<WalkPoint> path;

    // Metres from one foot to the next; adjusted to fit the whole path.
    float step = 0.34f;
    float lean = 3.f;
};

// The walking body, its feet planted on the floor between steps. Hold the bass
// with holdBass() and play it with playBass() as for any other pose.
Characters::FigurePose walkWithBass(const Characters::FigureParts& player,
                                    const BassWalk& walk,
                                    double filmTime);

// ---------------------------------------------------------------------------
// The music.

struct BassNote
{
    double time = 0.0;
    float strength = 0.f;

    // Which of the plucking fingers: they take turns. The second is for when the
    // sixteenths in between are played too.
    bool isMiddle = false;
    bool isMiddleWhenDriving = false;

    // 0 is the low B. `position` is 0 to 1 over the frets a take allows, and
    // `stretch` the frets above the one the index finger is on.
    int string = 1;
    float position = 0.f;
    int stretch = 0;

    // Spread evenly: what drops out when he plays less busily. 0 to 1 for the
    // part itself, 1 to 2 for the sixteenths between.
    float spare = 0.f;
};

// A part invented from what the low band does.
class BassPart
{
public:
    BassPart() = default;
    explicit BassPart(const SongMap& songToFollow);

    const std::vector<BassNote>& getNotes() const { return notes; }

    // Null for a part without music.
    const SongMap* getSong() const { return song; }

private:
    const SongMap* song = nullptr;
    std::vector<BassNote> notes;
};

// The film's own, made the first time it is asked for.
const BassPart& theBassPart();

// ---------------------------------------------------------------------------
// The playing.

struct FretRegion
{
    // The lowest and highest frets that a finger presses.
    float low = 1.f;
    float high = 6.f;
};

enum class BassAct
{
    // The hands lie where they are and the strings ring out.
    Still,

    // The left hand plays in `frets` instead.
    Frets,

    // To `point`.
    LookAt,

    // Head and chest go down to the neck; the mouth smiles.
    Bow,
    Smile
};

struct BassMoment
{
    BassAct act = BassAct::Still;
    double from = 0.0;
    double to = 0.0;
    float amount = 1.f;
    FretRegion frets;
    Vec3 point;
};

enum class BassThumb
{
    // On the low B string, or on the upper end of the pickup by the neck.
    LowString,
    Pickup
};

enum class BassLook
{
    FrettingHand,
    PluckingHand,
    Ahead
};

struct BassPlaying
{
    FretRegion frets;

    // The strings that are plucked, 0 being the low B.
    int lowestString = 0;
    int highestString = 3;

    // 0 is over the pickup by the bridge, 1 over the one by the neck; between
    // and beyond are fine.
    float pluckAt = 1.f;
    BassThumb thumb = BassThumb::LowString;

    // Degrees: how far the right elbow is lifted out to the side.
    float elbowRaise = 30.f;

    // 0 has the fingers point down across the strings; 1 has them hang back to
    // the bridge from a wrist over the end of the neck.
    float slant = 0.f;

    // The share of the notes that is played, 0 to 1; up to 2 fills in all the
    // sixteenths. And how hard, 0 to 1.
    float busy = 1.f;
    float energy = 0.7f;

    std::vector<BassMoment> moments;

    // Of what is usual: how much the head nods and the body sways.
    float nod = 1.f;
    float sway = 1.f;

    // Which sixteenth of four the nod is lowest on.
    int beat = 0;
    BassLook look = BassLook::FrettingHand;

    // Off for what is outside the picture.
    bool isFretting = true;
    bool isPlucking = true;

    // The bass follows the swaying chest, as on a strap: playBass() then places
    // it. Off leaves it exactly where it is.
    bool isOnStrap = false;

    // None is theBassPart().
    const BassPart* part = nullptr;
};

// `base` is the player seated, standing or walking, with or without his hands on
// the bass, which is at `bassPlace`. Gives him playing at that time, for
// applyFigurePose(), and moves the strings.
Characters::FigurePose playBass(const Characters::FigureParts& player,
                                const Props::BassParts& bass,
                                const TRS& bassPlace,
                                const Characters::FigurePose& base,
                                double filmTime,
                                const BassPlaying& how,
                                StagePose& pose);

// Where the bass is while he does.
TRS playedBassPlace(const Characters::FigureParts& player,
                    const TRS& bassPlace,
                    const Characters::FigurePose& base,
                    double filmTime,
                    const BassPlaying& how);

// What the hands are after at a time, in the bass's space: for tests, and for a
// camera that follows a hand.
struct BassTouch
{
    // On top of the string that is plucked or pressed.
    Vec3 plucked;
    Vec3 pressed;

    // Where the right thumb rests all the time.
    Vec3 thumb;
    Characters::Finger plucking = Characters::Finger::Index;
    Characters::Finger pressing = Characters::Finger::Index;
    BassNote note;
};

// Of the last note at or before the time that these options leave in.
std::optional<BassTouch> bassTouchAt(double filmTime, const BassPlaying& how);
} // namespace Avenger::Performance
