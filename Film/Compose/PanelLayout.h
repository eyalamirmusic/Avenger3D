#pragma once

#include "Film/Core/Crop.h"
#include "Film/Timeline/Film.h"

namespace Avenger
{
struct PixelSize
{
    bool operator==(const PixelSize&) const = default;

    int width = 0;
    int height = 0;
};

// Whole pixels, origin top-left.
struct PixelRect
{
    bool operator==(const PixelRect&) const = default;

    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// The longest side a panel's render target may have.
inline constexpr auto longestTargetSide = 4096;

// The largest 16:9 canvas in the middle of a picture.
PixelRect canvasIn(const PixelSize& picture);

// Where the panel is. Its edges are rounded, not its size, so panels that touch
// on the original's canvas still touch.
PixelRect panelRect(const ActivePanel& panel, const PixelRect& canvas);

// What a panel's take is drawn into.
struct PanelTarget
{
    PixelSize size;

    // The part of it that the panel shows, on whole pixels unless the size had
    // to be reduced: a target pixel is then a canvas pixel.
    CropWindow window;
};

PanelTarget panelTarget(const ActivePanel& panel, const PixelRect& rect);

// The same for a panel that shows a graphic: the whole design, as finely drawn
// as the panel shows it.
PanelTarget graphicTarget(const ActivePanel& panel, const PixelRect& rect);

// A picture's place on the canvas, in pixels: its top left corner and where its
// width and height run from there.
struct PanelQuad
{
    EACPModels::Vec2 origin;
    EACPModels::Vec2 edgeX;
    EACPModels::Vec2 edgeY;
};

// Fills the rectangle with the picture mirrored, then rotated.
PanelQuad panelQuad(const PixelRect& rect, int quarterTurns, bool mirror);
} // namespace Avenger
