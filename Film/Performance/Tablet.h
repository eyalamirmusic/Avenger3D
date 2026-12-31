#pragma once

#include "Film/Audio/SongMap.h"
#include "Film/Characters/Figure.h"
#include "Film/Props/IPad.h"

#include <optional>
#include <vector>

// Hands that play the tablet's touch keys and buttons in time with the film's
// music. See docs/claude/performance.md.
namespace Avenger::Performance
{
struct TabletSlide
{
    double time = 0.0;

    // In the screen's units, as everything on the glass here.
    Vec2 at;
};

// A touch that the footage shows. It is played as it is given.
struct TabletTouchSeen
{
    // On the glass from the start; the light of its key goes out at the end. The
    // finger leaves a little before that when its hand has somewhere else to be.
    double start = 0.0;
    double end = 0.0;
    Vec2 at;

    // None: the hand that is nearer, and the finger that is handier.
    std::optional<Characters::Side> hand;
    std::optional<Characters::Finger> finger;

    // Where it goes while it is down, in straight lines from `at`.
    std::vector<TabletSlide> slide;
};

// A touch on a key: `along` as in ipadKeyPosition().
TabletTouchSeen touchOnKey(double start,
                           double end,
                           Props::IPadScreen screen,
                           int key,
                           std::optional<Characters::Side> hand = {},
                           std::optional<Characters::Finger> finger = {},
                           std::optional<float> along = {});

enum class TabletRole
{
    // Over the keys, tapping and sliding.
    Plays,

    // Steadies the tablet's short edge on its own side, the thumb on top.
    Holds,

    // Lies beside the tablet's near corner on its own side.
    Rests,

    // Off the screen in a loose fist, TabletHand::lift above it.
    Lifted,

    // Out of the picture: TabletHand::away from where it would play, or without
    // that as the base pose has it.
    Away
};

struct TabletHand
{
    TabletRole role = TabletRole::Plays;

    // The part of the screen it fills in, across.
    float fromX = 0.f;
    float toX = 1024.f;

    // Where the fingers point: degrees to the picture's right from its top.
    float angle = 0.f;

    float lift = 0.07f;

    // Metres in the tablet's space.
    std::optional<Vec3> away;
};

// Another role for a while. It changes over in the `ease` seconds about both
// ends. A seen touch brings its hand back to the keys by itself.
struct TabletMoment
{
    double from = 0.0;
    double to = 0.0;
    Characters::Side hand = Characters::Side::Left;
    TabletRole role = TabletRole::Lifted;
    double ease = 0.3;
};

struct TabletLook
{
    double from = 0.0;
    double to = 0.0;

    // In the stage: the camera, say.
    Vec3 point;
};

enum class TabletStyle
{
    // One or two fingers, the others lifted and half curled.
    Lead,

    // All fingers long and just over the glass.
    Chords,

    // One finger out, the others folded away.
    Pointing
};

struct TabletPlaying
{
    // Decides where the keys are and how they light up. Showing it is the
    // caller's.
    Props::IPadScreen screen = Props::IPadScreen::LeadBlue;
    TabletStyle style = TabletStyle::Lead;

    TabletHand left {.fromX = 90.f, .toX = 470.f, .angle = 14.f};
    TabletHand right {.fromX = 540.f, .toX = 940.f, .angle = -14.f};

    // In order of time.
    std::vector<TabletTouchSeen> touches;
    std::vector<TabletMoment> moments;
    std::vector<TabletLook> looks;

    // Between the seen touches the music's onsets are played, in this time only:
    // name the shot's, it is worked out anew for each frame.
    bool fillsIn = true;
    double from = 0.0;
    double to = 1000.0;

    // 0 to 1: the share of the onsets that are played, and of the longer notes
    // that slide.
    float busy = 0.75f;
    float slides = 0.4f;

    // Nods, sways and leans, 1 as usual. 0 leaves the body and head as the base
    // has them: for hands alone.
    float body = 1.f;

    // None is theSong().
    const SongMap* song = nullptr;
};

const TabletHand& handOf(const TabletPlaying& how, Characters::Side side);

// Plays. `base` is the player at the tablet; the caller applies what this gives.
// Lights the touched keys on `pose`.
Characters::FigurePose playTablet(const Characters::FigureParts& player,
                                  const Props::IPadParts& tablet,
                                  const TRS& tabletPlace,
                                  const Characters::FigurePose& base,
                                  double filmTime,
                                  const TabletPlaying& how,
                                  StagePose& pose);

// Someone behind the tablet's near edge, facing its screen, close enough to
// play: on a seat with the tablet on the lap, or at a table.
Characters::FigurePose behindTablet(const Characters::FigureParts& player,
                                    const TRS& tabletPlace,
                                    float floorHeight = 0.f);

// What will be played, seen and filled in, in order of time.
struct TabletTouchPlayed
{
    // On the glass from `start` to `release`; its key is lit until `dark`.
    double start = 0.0;
    double release = 0.0;
    double dark = 0.0;
    Vec2 at;
    std::vector<TabletSlide> slide;
    Characters::Side hand = Characters::Side::Right;
    Characters::Finger finger = Characters::Finger::Index;
    bool isSeen = false;
};

std::vector<TabletTouchPlayed> tabletTouches(const Characters::FigureParts& player,
                                             const TabletPlaying& how);

// Where that finger is at this time, in the screen's units.
Vec2 pointOf(const TabletTouchPlayed& touch, double filmTime);

// The key there, or none above the keys and on screens without any.
std::optional<int> tabletKeyAt(Props::IPadScreen screen, Vec2 point);

// How each tablet setup of the film is played, with the touches read from the
// footage. Change what a take needs in a copy.
enum class TabletPassage
{
    // 001 and 002: the left forefinger presses start, stop, and drags the
    // sample's end. Hands alone.
    StartScreen,

    // 023, 028, 031, 053: chords with both hands on the wide keys. Hands alone.
    TouchKeys,

    // 003 to 007: both hands on the lap's tablet in short phrases.
    LapFront,

    // 107 to 110: the right hand plays, the left holds the edge.
    LapSide,

    // 111 to 116: the handheld close-up.
    CloseUp,

    // 074, 075: the right hand on the synthesiser's tablet.
    Synth,

    // 076, 077: both hands on the desk's.
    Desk,

    // 117 to 119: both, then the right while the left holds.
    DeskLap,

    // 120, 121: cross-legged.
    Floor,

    // From 172 s. Its screen changes: set `screen` to endCardScreen(filmTime).
    EndCard
};

const TabletPlaying& tabletPassage(TabletPassage passage);
} // namespace Avenger::Performance
