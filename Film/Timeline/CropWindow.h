#pragma once

#include "Film/Timeline/Shot.h"

namespace Avenger
{
// The shape of every take's native frame, which its field of view describes:
// width over height.
inline constexpr auto nativeAspect = 16.f / 9.f;

// A window of a picture, in shares of its width and height: (0, 0) is the top
// left corner and (1, 1) the bottom right. For a panel, the part of its take's
// native frame that it shows, before mirroring and rotating. It may reach past
// the edges, where the camera simply sees more of the stage.
struct CropWindow
{
    bool isInsideFrame() const;

    float centreX = 0.5f;
    float centreY = 0.5f;
    float width = 1.f;
    float height = 1.f;
};

// The panel needs a rectangle of positive size and a positive zoom.
CropWindow cropWindow(const Panel& panel);
} // namespace Avenger
