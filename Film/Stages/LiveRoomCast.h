#pragma once

#include "Film/Characters/Cast.h"
#include "Film/Stages/LiveRoomStage.h"

#include <optional>
#include <string_view>

// The people of the live room at their places: one call for each in a take's
// blocking, after useLiveRoom(). Outfit names are those of Cast.h.
//
//   seatDrummer(pose, room, {.outfit = "blue-plain"});
//
//   auto singer = standSinger(pose, room, {.spot = room.positions.vocalWindow,
//                                          .outfit = "red"});
//   bringMicrophone(pose, room, room.microphones.silverSlung, singer,
//                   {.toHisLeft = 40.f});
//
//   standGuitarist(pose, room, {.spot = room.positions.guitarByAmp});
//
// To animate someone, change the pose these give and show it again; the last
// call wins:
//
//   auto drummer = seatDrummer(pose, room);
//   strikeWith(room, drummer, Side::Right, snare.head.point, {.lift = 0.1f});
//   showDrummer(pose, room, drummer);
//
// Keep what is passed to standSinger() still over time: the microphone stands
// where that calm pose has the lips, and the singing moves around it.
//
// Points are the stage's; none of this remembers anything.
namespace Avenger
{
// ------------------------------------------------------------------ drummer

struct DrummerPlace
{
    std::string_view outfit = "black-slogan";

    // None are the ones that go with the outfit; so for everybody.
    std::string_view accessories {};

    // Degrees to the front. In the fills of kit-head-height-front-left his head
    // is 0.3 m further to the front than this gives.
    float lean = 9.f;

    // Or on the left pedal of the bass drum.
    bool isLeftFootOnHiHat = true;

    // How far down the feet are, 0 to 1. The pedals themselves are the take's:
    // poseKickPedal(press), poseHiHat(1 - press). Without one the left foot is as
    // the kit is built: the hi-hat closed, the beater back.
    float rightPress = 0.f;
    std::optional<float> leftPress;
};

// Hips on the stool, feet on the pedals, both sticks low over the snare.
Characters::FigurePose drummerAtKit(const LiveRoomStage& stage,
                                    const DrummerPlace& place = {});

// Degrees that each stick's tip is lifted within the hand.
struct StickRock
{
    float right = 0.f;
    float left = 0.f;
};

// This pose, with the sticks in its hands.
void showDrummer(StagePose& pose,
                 const LiveRoomStage& stage,
                 const Characters::FigurePose& drummer,
                 const StickRock& rock = {});

// Both of the above.
Characters::FigurePose seatDrummer(StagePose& pose,
                                   const LiveRoomStage& stage,
                                   const DrummerPlace& place = {});

struct StrikeOptions
{
    // Metres that the tip stays over the point.
    float lift = 0.f;

    // Degrees below level that the stick points: none suits the height.
    std::optional<float> pitch;

    // Degrees that it turns from the line from the elbow, to his left.
    float turn = 0.f;

    // As it will be given to showDrummer().
    float rock = 0.f;
};

// Brings a stick's tip to a point of the kit's own space, as the strike anchors
// have it. Gives how far the tip stays away, in metres. Lean or twist the torso
// first (leanTorso, or leanTowards here) for the far cymbals.
float strikeWith(const LiveRoomStage& stage,
                 Characters::FigurePose& drummer,
                 Characters::Side side,
                 const Vec3& kitPoint,
                 const StrikeOptions& options = {});

// Leans and twists the torso to bring that side's shoulder nearer to a point of
// the kit; 1 is as far as he goes. Before either hand's strikeWith().
void leanTowards(Characters::FigurePose& drummer,
                 Characters::Side side,
                 const Vec3& kitPoint,
                 float amount = 1.f);

Vec3 stickTip(const LiveRoomStage& stage,
              const Characters::FigurePose& drummer,
              Characters::Side side,
              float rock = 0.f);

// ------------------------------------------------------------------- singer

struct SingerPlace
{
    // One of stage.positions, or feet and heading of your own. Its mouth is not
    // used: he is taller than that.
    LiveRoomSpot spot;

    std::string_view outfit = "green-check";
    std::string_view accessories {};

    // Degrees: to the front, and the chin up.
    float lean = 4.f;
    float chinUp = 0.f;

    // Where his lips have to be, instead of over the spot's feet and as high as
    // he is (1.52). Lower ones bend his knees, higher ones lift his feet off the
    // floor.
    std::optional<Vec3> mouth;
};

struct PlacedSinger
{
    Characters::FigurePose pose;
    Vec3 mouth;

    // Level, the way his body faces.
    Vec3 facing;
};

PlacedSinger singerAt(const LiveRoomStage& stage, const SingerPlace& place);

void showSinger(StagePose& pose,
                const LiveRoomStage& stage,
                const Characters::FigurePose& singer);

PlacedSinger standSinger(StagePose& pose,
                         const LiveRoomStage& stage,
                         const SingerPlace& place);

struct MicrophoneForSinger
{
    // Degrees off the way he faces, as seen from the lips.
    float toHisLeft = 0.f;
    float down = 0.f;

    // From the lips to the grille; the pop filter is 7 cm nearer. Nods of 8
    // degrees and sways of 2 cm stay clear of it at this distance. Give more to
    // wilder singing.
    float distance = 0.15f;

    // Of the light in his face; 0 leaves it alone.
    float light = 1.f;
};

void bringMicrophone(StagePose& pose,
                     const LiveRoomStage& stage,
                     const MicrophoneRig& rig,
                     const PlacedSinger& singer,
                     const MicrophoneForSinger& options = {});

// Arms flung open, hands spread: full-body-high. 0 leaves the arms as they are.
void openArms(const LiveRoomStage& stage,
              Characters::FigurePose& singer,
              float amount = 1.f);

// ---------------------------------------------------------------- guitarist

struct GuitarHands
{
    // Where the left index finger is, and metres the pick is off the strings.
    float fret = 5.f;
    float pickLift = 0.f;
};

struct GuitaristPlace
{
    // As the singer's. Not used by guitaristBehind().
    LiveRoomSpot spot;

    std::string_view outfit = "emblem-shorts";
    std::string_view accessories {};
    float lean = 2.f;

    // Where he looks; none is his left hand.
    std::optional<Vec3> lookTo;

    // Seated only. The set's folding chair comes along, whose seat is this high.
    float seatHeight = 0.465f;
    bool hasChair = true;

    GuitarHands hands;
};

struct PlacedGuitarist
{
    Characters::FigurePose pose;

    // Of held.guitarHold, in the stage.
    TRS guitar;

    // Metres that the pick and the fretting hand stay off their places.
    float pickMiss = 0.f;
    float fretMiss = 0.f;

    // guitaristBehind() only: how far the guitar is from where it would hang or
    // rest on him, and by how many degrees it is turned.
    Vec3 off;
    float turnedOff = 0.f;
};

// On a strap that fits this pose and any lean or twist of the torso.
PlacedGuitarist standGuitarist(StagePose& pose,
                               const LiveRoomStage& stage,
                               const GuitaristPlace& place);

// The guitar on his right thigh, without a strap.
PlacedGuitarist seatGuitarist(StagePose& pose,
                              const LiveRoomStage& stage,
                              const GuitaristPlace& place);

enum class GuitarPosture
{
    Standing,
    Seated
};

// The other way round: `guitar` is where the take has put held.guitarHold, which
// is left alone, as is the strap; he stands or sits where it fits him best.
PlacedGuitarist guitaristBehind(StagePose& pose,
                                const LiveRoomStage& stage,
                                const TRS& guitar,
                                GuitarPosture posture,
                                const GuitaristPlace& place = {});

// Where the guitar goes on a posed player.
TRS guitarOnStrap(const LiveRoomStage& stage, const Characters::FigurePose& player);
TRS guitarOnThigh(const LiveRoomStage& stage, const Characters::FigurePose& player);

// Both hands to a guitar that is there: sets pickMiss and fretMiss. After the
// torso and the head, before showGuitarist().
void playGuitar(const LiveRoomStage& stage,
                PlacedGuitarist& player,
                const GuitarHands& hands = {});

// This pose, with the pick in its hand. Leaves the guitar alone.
void showGuitarist(StagePose& pose,
                   const LiveRoomStage& stage,
                   const Characters::FigurePose& guitarist);

// ----------------------------------------------------- for the stage's build()

// The three figures and where the drummer's feet go.
LiveRoomPerformers addLiveRoomPerformers(StageBuilder& builder,
                                         const Props::DrumKitParts& kit);

// The strap's way over the guitarist's shoulder, in the guitar's space.
EACPModels::Vector<Vec3> strapPathFor(const Characters::FigureParts& guitarist,
                                      const Props::GuitarParts& guitar);
} // namespace Avenger
