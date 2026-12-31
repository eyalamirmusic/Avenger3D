#pragma once

#include "Film/Timeline/Effects.h"

#include <string>
#include <vector>

namespace Avenger
{
// The original video's frame, which every panel rectangle is authored in.
constexpr auto canvasWidth = 1280.f;
constexpr auto canvasHeight = 720.f;

struct NormalisedRect
{
    float x = 0.f;
    float y = 0.f;
    float w = 0.f;
    float h = 0.f;
};

// Pixels on the 1280x720 canvas, origin top-left.
struct PanelRect
{
    float x = 0.f;
    float y = 0.f;
    float w = 0.f;
    float h = 0.f;

    // The same rectangle with 0..1 across the canvas, origin still top-left.
    NormalisedRect normalised() const;
    bool isInsideCanvas() const;
    bool isCloseTo(const PanelRect& other, float pixels) const;
};

// Every take has a native 16:9 frame: what its camera films. A panel shows a
// crop window of that frame, with the panel rectangle's aspect (its width and
// height swapped when quarterTurns is odd). At zoom 1 that is the largest such
// window that fits the native frame, centred. Zoom shrinks it by 1 / zoom about
// its centre, then the pan moves its centre. The window's picture is mirrored,
// then rotated, then drawn into the rectangle. See CropWindow.h.
struct Panel
{
    PanelRect rect;
    std::string take;

    // 90 degree clockwise steps, 0 to 3.
    int quarterTurns = 0;

    // Flipped left to right, before the rotation.
    bool mirror = false;

    // At least 1.
    float zoom = 1.f;

    // Fractions of the native frame, +x right and +y down.
    float panX = 0.f;
    float panY = 0.f;

    float opacity = 1.f;

    PanelEffects effects {};
};

// On screen from start (inclusive) to end (exclusive), in seconds of film.
// Panels are drawn in order, later ones on top.
//
// A shot in which one panel is cut, or goes away, while the others play on is
// written as consecutive parts, each a Shot of its own with the same number.
struct Shot
{
    // From 0 to 1: how far the shot's fades let it show at a film time.
    float fadeAt(double time) const;

    // The original video's number for the shot.
    int number = 0;

    // Counts from 1 within the number.
    int part = 1;
    double start = 0.0;
    double end = 0.0;
    std::vector<Panel> panels;

    // Seconds spent coming from black at the start and going to it at the end.
    double fadeIn = 0.0;
    double fadeOut = 0.0;

    // Seconds of black before the fade in begins, and seconds after the shot's
    // end when the fade out would reach black, which the cut then prevents.
    double fadeInDelay = 0.0;
    double fadeOutOverrun = 0.0;
};
} // namespace Avenger
