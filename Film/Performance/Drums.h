#pragma once

#include "Film/Audio/SongMap.h"
#include "Film/Characters/Figure.h"
#include "Film/Props/DrumKit.h"

#include <optional>
#include <vector>

// The drummer playing the kit in time with the track. See "Drums" in
// docs/claude/performance.md.
//
//   auto seated = seatAtDrums(drummer, kit, kitPlace);
//   auto played = playDrums(drummer, kit, kitPlace, seated, filmTime, {}, stage);
//   applyFigurePose(stage, drummer, played);
//   placeDrumSticks(stage, drummer, played, sticks);
namespace Avenger::Performance
{
enum class DrumVoice
{
    Snare,
    RackTom1,
    RackTom2,
    FloorTom,
    HiHat,
    Ride,
    Splash,
    Crash1,
    SmallCrash,
    Effects,
    Crash3
};

enum class DrumStyle
{
    // The right hand keeps time on `timekeeper`, the left one plays the snare
    // onsets. Both share the bursts of those, round the toms when they are long.
    Groove,

    // Both hands in turn on every sixteenth, going round `round`.
    Roll,

    // Both hands in turn on `timekeeper`, a stroke every `spacing` sixteenths.
    Taps,

    // The hands at ease over the snare.
    Rest
};

struct DrumPassage
{
    double from = 0.0;
    double to = 0.0;
    DrumStyle style = DrumStyle::Groove;
    DrumVoice timekeeper = DrumVoice::HiHat;

    // A roll's drums, each for an equal part of the passage.
    std::vector<DrumVoice> round {DrumVoice::Snare};

    // How high the sticks go: 0.4 is soft, 1 usual, 1.4 wild.
    float hardness = 1.f;

    // Sixteenths from one stroke of the timekeeping hand, or of Taps, to the
    // next.
    int spacing = 2;

    // The left hand lies still, whatever the snare does.
    bool leftRests = false;

    // The right hand leaves the timekeeping to hit the snare with the left one.
    bool rightJoinsSnare = false;
};

struct DrumStroke
{
    double time = 0.0;
    DrumVoice voice = DrumVoice::Snare;
    float strength = 0.7f;

    // The passage's.
    float hardness = 1.f;
};

// A stroke the footage shows and the song map does not tell, in place of what
// that hand does around it.
struct DrumHit
{
    double time = 0.0;
    Characters::Side side = Characters::Side::Right;
    DrumVoice voice = DrumVoice::Crash1;
    float strength = 1.f;
};

// A stick held up, not playing.
struct DrumRaise
{
    double from = 0.0;
    double to = 0.0;
    Characters::Side side = Characters::Side::Right;
};

struct DrumLook
{
    double from = 0.0;
    double to = 0.0;

    // In the stage's space: the camera, say.
    Vec3 point;
};

struct DrumFace
{
    double from = 0.0;
    double to = 0.0;
    Characters::Expression expression = Characters::Expression::OpenVowel;
    float amount = 0.7f;
};

struct DrumsPlaying
{
    // These go before the film's own (filmDrumming()), which hold wherever none
    // of these does. Where there is neither he grooves on the hi-hat.
    std::vector<DrumPassage> passages;
    std::vector<DrumHit> hits;
    std::vector<DrumRaise> raises;
    std::vector<DrumLook> looks;

    // Instead of the film's own, which sing along in shots 014 and 121.
    std::vector<DrumFace> faces;

    // When the hi-hat, opened just before, snaps shut.
    std::vector<double> hatSnaps {29.24, 30.36};

    // Off leaves that part of the seated pose, and of the kit, as it is.
    bool hands = true;
    bool feet = true;

    // The ride alone, wherever the take has put it: its placement within its
    // parent, which is at `kitPlace`. Its edge nearest to the drummer takes all
    // the strokes, and the feet stay as they are.
    std::optional<TRS> loneCymbal;

    // How far body and head go along with it all: 0 is stiff.
    float liveliness = 1.f;

    // How much of the lean towards what is far away he makes: at 0 he stays up,
    // and strokes that are out of the arms' reach fall short.
    float reachLean = 1.f;

    // None is theSong().
    const SongMap* song = nullptr;
};

// Everything he strikes, in order of time.
struct DrumScore
{
    const std::vector<DrumStroke>& hand(Characters::Side side) const
    {
        return side == Characters::Side::Left ? left : right;
    }

    std::vector<DrumStroke> left, right;
    std::vector<SongOnset> rightKicks, leftKicks;

    // The left foot closes the hi-hat.
    std::vector<double> hatChicks;
};

// What the footage shows him do, shot by shot.
const std::vector<DrumPassage>& filmDrumming();

DrumScore drumScore(const DrumsPlaying& how = {});

// On the stool, the feet on the pedals, in the black shirt. `kitPlace` is where
// the kit's root is in the stage.
Characters::FigurePose seatAtDrums(const Characters::FigureParts& player,
                                   const Props::DrumKitParts& kit,
                                   const TRS& kitPlace);

// The drummer at that time, and the kit's pedals, hi-hat and cymbals on `pose`.
// `seated` is where and how he sits; its outfit and accessories stay.
Characters::FigurePose playDrums(const Characters::FigureParts& player,
                                 const Props::DrumKitParts& kit,
                                 const TRS& kitPlace,
                                 const Characters::FigurePose& seated,
                                 double filmTime,
                                 const DrumsPlaying& how,
                                 StagePose& pose);

// Where the stick is in the posed hand, in the stage. The fingers of the pose
// tell how far it has rocked, so nothing else is needed.
TRS drumStickIn(const Characters::FigureParts& player,
                const Characters::FigurePose& played,
                Characters::Side side);

// For sticks without a parent. Where they hang from nodes of the stage's, place
// those nodes at drumStickIn().
void placeDrumSticks(StagePose& pose,
                     const Characters::FigureParts& player,
                     const Characters::FigurePose& played,
                     const Props::DrumStickPair& sticks);

// Where the tip of that hand's stick lands, in the stage. `pose` is any of the
// kit's stage.
Vec3 strokePoint(const Props::DrumKitParts& kit,
                 const TRS& kitPlace,
                 const Characters::FigurePose& seated,
                 Characters::Side side,
                 const DrumStroke& stroke,
                 const DrumsPlaying& how,
                 const StagePose& pose);
} // namespace Avenger::Performance
