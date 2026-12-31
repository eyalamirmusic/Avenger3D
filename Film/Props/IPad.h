#pragma once

#include "Film/Core/Stage.h"
#include "Film/Props/IPadScreens.h"

#include <array>
#include <optional>
#include <vector>

// The tablet the film is about, with its music app.
//
// Origin at the centre of its back, the screen facing up (+Y) in landscape: the
// picture's right is +X and its bottom is +Z, so a player who faces +Z holds it
// turned by turnY(180). 0.243 x 0.190 x 0.0135 m. The home button and the dock
// connector are on the left (-X).
namespace Avenger::Props
{
inline constexpr auto ipadSize = Vec3 {0.2428f, 0.0135f, 0.1897f};
inline constexpr auto ipadDisplaySize = Vec2 {0.197f, 0.14775f};
inline constexpr auto ipadGlassHeight = 0.0133f;
inline constexpr auto ipadFingers = 10;
inline constexpr auto ipadLiveWaveforms = 4;

struct IPadOptions
{
    // Each takes 16 MB of texture: name the ones the stage shows. The first is
    // on at rest.
    std::vector<IPadScreen> screens = allIPadScreens();

    // White against white paper at 1 (see ScreenImage).
    float brightness = 1.f;

    // Candela of a shadowless light that shines up out of the screen onto hands
    // and faces, on top of the traced light of the picture itself. It stays where
    // the stage was built and keeps its colour. 0 for none.
    float spill = 0.02f;
    Vec3 spillColour {0.45f, 0.58f, 1.f};

    // White cables in the dock connector and the headphone socket.
    bool dockCable = false;
    bool audioCable = false;
};

// What lights up where one finger touches.
struct IPadTouch
{
    NodeHandle key;
    NodeHandle neck;
    NodeHandle light;
};

struct IPadScreenNode
{
    IPadScreen screen = IPadScreen::Start;
    NodeHandle node;
};

struct IPadParts
{
    bool shows(IPadScreen screen) const;

    NodeHandle root;
    std::vector<IPadScreenNode> screens;

    // Hidden at rest. Pale blue ones, and white-hot ones for the violet and
    // magenta screens: touchIPadKey() picks.
    std::array<IPadTouch, ipadFingers> touches;
    std::array<IPadTouch, ipadFingers> hotTouches;

    // Hidden at rest too. They go over IPadScreen::Start and Recording, and are
    // there only with these.
    std::array<NodeHandle, ipadLiveWaveforms> liveWaveforms;
    NodeHandle endMarker;
    NodeHandle endLine;

    // Where hands hold it: the middles of its short edges, home button left.
    NodeHandle leftGrip;
    NodeHandle rightGrip;
};

IPadParts addIPad(StageBuilder& builder,
                  const IPadOptions& options = {},
                  const TRS& placement = {},
                  NodeHandle parent = {});

// For pose(), which starts from rest every time: what is not called for stays
// hidden, and nothing needs switching off.
void showIPadScreen(StagePose& pose, const IPadParts& parts, IPadScreen screen);

// With the recording screen, a new waveform 12 times a second.
void showLiveWaveform(StagePose& pose, const IPadParts& parts, double filmTime);

// With the start screen, the sample's end dragged to a share of its length.
void showSampleEnd(StagePose& pose, const IPadParts& parts, float share);

// Lights a key under finger 0 to 9. `along` is where on it the finger is: 0 at
// its top, 1 at the edge nearest the player; ipadKeyPosition has the same.
void touchIPadKey(StagePose& pose,
                  const IPadParts& parts,
                  int finger,
                  IPadScreen screen,
                  int key,
                  std::optional<float> along = {});

// Points on the glass in the tablet's own space.
Vec3 ipadPoint(Vec2 screenUnits);
Vec3 ipadButtonPosition(IPadButton button);

// Where a fingertip lands: unless `along` says otherwise, near the lower end of
// a black key and on the wide part of a white one.
Vec3 ipadKeyPosition(IPadScreen screen, int key, std::optional<float> along = {});
} // namespace Avenger::Props
