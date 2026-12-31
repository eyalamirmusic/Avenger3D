#pragma once

#include "Film/Kit/Canvas/Canvas.h"

#include <vector>

// What the music app on the iPad shows, drawn in units of a 1024x768 display.
// The layout was fitted to shots 001 and 028.
namespace Avenger::Props
{
inline constexpr auto ipadScreenUnits = Vec2 {1024.f, 768.f};

enum class IPadScreen
{
    // Shots 001 and 002: "The Avenger", its waveform and a "start" button.
    Start,

    // The same while it records: a glowing "stop", the magnifiers and scissors
    // dimmed. Its waveform is a set of pictures of its own.
    Recording,

    // Shots 023, 028, 031 and 053: "EP.wav" and one octave of wide keys.
    KeysBlue,

    // Shots 111 to 116 and the end card: "JR Lead" and two octaves of narrow keys.
    LeadBlue,

    // Shots 074 to 077.
    LeadViolet,

    // The end card after 191.3 s.
    LeadMagenta
};

std::vector<IPadScreen> allIPadScreens();
bool hasKeys(IPadScreen screen);

enum class IPadButton
{
    Tools,
    Lock,
    Save,
    Start,
    Classic,
    View,
    Layout,
    GrainSize,
    Speed,
    Microphone,
    PreviousFile,
    NextFile,
    Help,
    TransposeDown,
    TransposeUp,
    Overview,
    Span,
    ToEnd,
    Forward,
    ZoomIn,
    Cut,
    ZoomOut,
    Crossfade
};

// Those of the right-hand columns are on the start and recording screens only.
Box2 ipadButtonBox(IPadButton button);

// The box with the waveform's lines, on the start and recording screens.
inline constexpr auto ipadWaveBox = Box2 {74.f, 340.f, 680.f, 351.f};

// Keys are MIDI numbers, middle C 60, as the screens are laid out and whatever
// the app is transposed to.
struct IPadKeyRange
{
    int first = 0;
    int last = 0;
};

IPadKeyRange ipadKeys(IPadScreen screen);
bool isBlackKey(int key);

// A black key; of a white key the wide part below the black ones. Cut off at the
// screen's edges.
Box2 ipadKeyBox(IPadScreen screen, int key);

// The part of a white key between its black neighbours; empty for a black key.
Box2 ipadKeyNeck(IPadScreen screen, int key);

// 2048x1536 pixels.
Canvas drawIPadScreen(IPadScreen screen);

// The waveform while recording, for ipadWaveBox: a different one per frame.
Canvas drawIPadLiveWaveform(int frame);

// The blue flag under the waveform's end, mirrored from the one at its start.
inline constexpr auto ipadMarkerSize = Vec2 {30.f, 62.f};
Canvas drawIPadEndMarker();

// Whether touched keys turn white-hot rather than pale blue: violet and magenta.
bool hasHotTouches(IPadScreen screen);

// The light of a held key, to stretch over it, and of the finger on it.
Canvas drawIPadKeyLight(bool hot);
Canvas drawIPadTouchLight(bool hot);
} // namespace Avenger::Props
