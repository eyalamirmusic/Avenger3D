#pragma once

#include "Film/Characters/Figure.h"
#include "Film/Core/Stage.h"
#include "Film/Props/IPad.h"
#include "Film/Props/Keyboards.h"
#include "Film/Sets/JordanStudio.h"

#include <array>
#include <vector>

// The stage "jordan-studio": the dark keyboard studio with its workstation,
// synth station, tablet and light sets. Every take filmed there uses this one
// stage, and picks in its blocking who and what is there.
//
// Coordinates are those of Sets/JordanStudio.h: metres, the origin on the floor
// in the middle of the room, the cupboard wall at -Z. The room's root is not
// moved, so its anchors and all places below are in the stage's space.
//
// As the stage's own pose() has it: the WorkstationLeft lights, the cupboard
// shut, and tablet, dark table and performer hidden.
namespace Avenger
{
inline constexpr auto jordanStudioStageId = "jordan-studio";

// Of the workstation's white keys above the floor, in every shot. The fit of
// shots 020 (standing) and 124 (kneeling) gives the same stand height for both:
// in 124 he and the camera are lower. Put him at set.workstationZone or at
// set.workstationKneelZone; the instrument stays.
inline constexpr auto jordanWorkstationKeyHeight = 1.12f;

// How the room is lit. In brackets the setups each set is meant for.
enum class JordanStudioLights
{
    // A hard warm-white key from the front left of the usual camera. The
    // default. [profile-shelves, profile-monitor, kneeling-profile]
    WorkstationLeft,

    // The same from the front right, and the window's cool accent.
    // [profile-standing-wide, profile-high-close, keys-high-side]
    WorkstationRight,

    // The screen, and barely enough else to see edges by.
    // [ipad/start-screen, ipad/touch-keys-hands, ipad-closeup-handheld]
    Tablet,

    // One hard warm lamp behind his left shoulder.
    // [over-right-shoulder-synth]
    Synth,

    // Cool white from above, on the low seat and on the carpet.
    // [ipad-lap-high-front, ipad-lap-side-pushin, floor-ipad-lap]
    Floor,

    // A dull orange lamp over the desk, as in the end card after 178 s. Before
    // that, and in 076 and 077, the same key 6 times as strong and whiter
    // (scaleLight, and setLightColour with about {1, 0.9, 0.78}).
    // [over-left-shoulder-high, over-left-shoulder-close,
    // over-left-shoulder-low]
    Desk
};

inline constexpr auto jordanStudioLightSets = 6;

struct JordanStudioLightSet
{
    // All its lights, and the one that matters most.
    NodeHandle group;
    NodeHandle key;
};

// Where the tablet can be. Its picture's bottom is always towards the player.
// The three laps are fixed places, which fitted cameras hang on: lapTablet() in
// JordanStudioCast.h is where it lies on the lap of a posed figure.
enum class JordanTabletPlace
{
    // On the lower keyboard of the synth station (shot 074).
    SynthKeys,

    // On the black keyboard beside the desk (076, 077, the end card).
    DeskKeys,

    // Held before and below that keyboard, for set.deskZone (117 to 119).
    DeskLap,

    // For someone on the low seat, at set.floorZone (003 to 007, 107 to 116).
    SeatLap,

    // For someone cross-legged at set.carpetZone (120, 121).
    CarpetLap,

    // On the dark table, for the shots with hands alone (001, 002, 023, 028,
    // 031, 053). The table comes and goes with it.
    DarkTable
};

inline constexpr auto jordanTabletPlaces = 6;

struct JordanStudioStage
{
    const JordanStudioLightSet& lightsOf(JordanStudioLights which) const;

    // For StagePose::place() of the tablet's root, in the stage's space.
    const TRS& placeOf(JordanTabletPlace place) const;

    // The room, its door, seats and monitor, and the anchors of the zones.
    Sets::JordanStudioParts set;

    // Every point in these is in the space of the prop's own root.
    Props::WorkstationParts workstation;
    Props::SynthStationParts synthStation;

    // A child of the stage itself.
    Props::IPadParts tablet;
    NodeHandle tabletSpill;

    // Its white dock cable; hidden unless a take shows it.
    std::vector<NodeHandle> tabletCable;

    // What each of tablet.screens glows with, in the same order.
    std::vector<MaterialHandle> screenGlows;

    // A dark table, and on it the pale board and white computer keys at the left
    // edge of shots 001 and 002, which are hidden with the table.
    NodeHandle darkTable;
    NodeHandle tableKeyboard;

    std::array<TRS, jordanTabletPlaces> places;
    std::array<JordanStudioLightSet, jordanStudioLightSets> lights;

    // The performer: a plain group that never moves, hidden by pose(), and the
    // figure under it. JordanStudioCast.h poses and shows him.
    NodeHandle jordan;
    Characters::FigureParts jordanFigure;
};

// Builds the stage if need be, so the handles are always valid. Not for use
// inside the stage's own build().
const JordanStudioStage& jordanStudioStage();

// Switches this set on and all others off. The tablet's own light is not in any.
void useLights(StagePose& pose,
               const JordanStudioStage& stage,
               JordanStudioLights which);

// Shows the tablet there, with the dark table or without.
void placeTablet(StagePose& pose,
                 const JordanStudioStage& stage,
                 JordanTabletPlace place);

void showTabletCable(StagePose& pose, const JordanStudioStage& stage);

// What a screen throws on hands and faces.
Vec3 tabletSpillColour(Props::IPadScreen screen);

// Shows this screen alone, `glow` times as bright as built, and gives the
// tablet's light the same strength and the screen's colour. Not where it is:
// that is placeTablet().
void showTabletScreen(StagePose& pose,
                      const JordanStudioStage& stage,
                      Props::IPadScreen screen,
                      float glow = 1.f);

// The end card's app, blue and from 191.3 s magenta: which screen it is on (also
// for touchIPadKey), and the same shown, with its light and a lighting cue.
inline constexpr auto endCardTurnsMagenta = 191.3;
Props::IPadScreen endCardScreen(double filmTime);
void showEndCardScreen(StagePose& pose,
                       const JordanStudioStage& stage,
                       double filmTime,
                       float glow = 1.f);

// Degrees: 0 is shut, as built; 95 shows the open shelves (047, 048, 051, 053).
void openCupboard(StagePose& pose,
                  const JordanStudioStage& stage,
                  float degrees = 95.f);
} // namespace Avenger
