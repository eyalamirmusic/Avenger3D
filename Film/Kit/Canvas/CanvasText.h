#pragma once

#include "Film/Kit/Canvas/Coverage.h"
#include "Film/Kit/Canvas/Paint.h"

#include <string_view>

namespace Avenger
{
enum class TextAlign
{
    Left,
    Centre,
    Right
};

// Which height of the text the given position is.
enum class TextAnchor
{
    // The first line's baseline.
    Baseline,

    // The top of the box that measureText() gives.
    Top,

    // Halfway up the capitals, of all lines together: for labels on buttons.
    Middle
};

struct TextOptions
{
    TextAlign align = TextAlign::Left;
    TextAnchor anchor = TextAnchor::Baseline;
    bool bold = false;
    bool italic = false;

    // Extra room between letters, in text sizes: 0.1 is wide.
    float letterSpacing = 0.f;

    // From one baseline to the next, in text sizes.
    float lineHeight = 1.25f;

    // Clockwise around the position, in degrees.
    float rotation = 0.f;

    // A line around the letters, in the canvas's units; 0 is none. A hollow
    // text is only that line.
    float outline = 0.f;
    Rgba outlineColour {0.f, 0.f, 0.f, 1.f};
    bool hollow = false;
};

struct TextSize
{
    float width = 0.f;
    float height = 0.f;
};

// `size` is the text size of design tools; capitals are 0.716 of it tall. The
// text is UTF-8, its lines parted by '\n'.
TextSize
    measureText(std::string_view text, float size, const TextOptions& options = {});

// The text size at which the text is this wide.
float textSizeForWidth(std::string_view text,
                       float width,
                       const TextOptions& options = {});

// The letters' outlines in pixels, for a canvas of this many pixels per unit.
Outlines layOutText(std::string_view text,
                    Vec2 position,
                    float size,
                    const TextOptions& options,
                    float pixelsPerUnit);
} // namespace Avenger
