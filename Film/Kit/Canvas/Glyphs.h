#pragma once

#include "Film/Kit/Canvas/GlyphPen.h"

// The built-in typeface: a plain grotesque, drawn by code so that it is the same
// on every platform. Lengths are in ems, y up from the baseline.
namespace Avenger
{
namespace GlyphMetrics
{
inline constexpr auto capHeight = 0.716f;
inline constexpr auto xHeight = 0.52f;

// The highest and the lowest that anything reaches.
inline constexpr auto ascent = 0.76f;
inline constexpr auto descent = 0.21f;
} // namespace GlyphMetrics

struct GlyphStyle
{
    bool bold = false;

    // Thickens the strokes, not the letters' widths: 0 is the weight's own, 1
    // as thick as bold. For letters a few pixels tall.
    float reinforcement = 0.f;
};

struct Glyph
{
    // From the pen's position on the baseline.
    Outlines outlines;
    float advance = 0.f;
};

// An empty box for a character the typeface does not have.
Glyph makeGlyph(char32_t character, const GlyphStyle& style);
bool hasGlyph(char32_t character);

// Added between two neighbours, mostly below 0.
float kerning(char32_t left, char32_t right);

// Every character it has.
const std::u32string& glyphCharacters();
} // namespace Avenger
