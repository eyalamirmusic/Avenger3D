#pragma once

#include "Film/Kit/Canvas/Coverage.h"

#include <vector>

// The tools the built-in typeface is drawn with. Lengths are in ems, y up from
// the baseline.
namespace Avenger
{
// Half the thickness of an upright and of a level stroke. A slanting one is in
// between.
struct GlyphPen
{
    float upright = 0.f;
    float level = 0.f;

    GlyphPen times(float factor) const { return {upright * factor, level * factor}; }
};

struct GlyphBox
{
    float left = 0.f;
    float bottom = 0.f;
    float right = 0.f;
    float top = 0.f;

    // The path down the middle of a stroke whose outer edge is this box.
    GlyphBox inset(const GlyphPen& pen) const;
};

// The middle of a stroke that turns only smoothly: each piece has to set off
// the way the last one arrived.
class GlyphPath
{
public:
    struct Sample
    {
        EACPModels::Vec2 position;
        EACPModels::Vec2 direction;
    };

    GlyphPath(float x, float y);

    GlyphPath& line(float x, float y);
    GlyphPath& cubic(EACPModels::Vec2 control1,
                     EACPModels::Vec2 control2,
                     EACPModels::Vec2 to);

    // A quarter of an oval that sets off upright and arrives level, or the
    // other way round.
    GlyphPath& uprightToLevel(float x, float y);
    GlyphPath& levelToUpright(float x, float y);

    // Along an oval, in quarters: 0 is its right end, 1 the top, 2 the left end
    // and 3 the bottom, and on from there. Counter-clockwise when `to` is the
    // larger.
    static GlyphPath arc(const GlyphBox& oval, float from, float to);
    GlyphPath& along(const GlyphBox& oval, float from, float to);

    const std::vector<Sample>& getSamples() const { return samples; }

private:
    GlyphPath() = default;

    void add(EACPModels::Vec2 position, EACPModels::Vec2 direction);
    void addCubic(const EACPModels::Vec2 (&points)[4]);

    std::vector<Sample> samples;
    EACPModels::Vec2 last;
};

// How the end of a straight slanting stroke is cut off.
enum class GlyphCut
{
    Square,
    Level,
    Upright
};

// How much thinner a stroke is where it runs into another one, which keeps the
// joints of bold letters from filling up. 1 is not at all.
struct GlyphTaper
{
    float start = 1.f;
    float end = 1.f;
};

// One glyph's outlines. Everything added is joined to what is there.
class GlyphDrawing
{
public:
    void polygon(Points points);
    void rectangle(const GlyphBox& box);

    // Strokes by the path down their middle.
    void upright(const GlyphPen& pen, float x, float bottom, float top);
    void level(const GlyphPen& pen, float y, float left, float right);
    void slanted(const GlyphPen& pen,
                 EACPModels::Vec2 from,
                 EACPModels::Vec2 to,
                 GlyphCut fromCut,
                 GlyphCut toCut);
    void stroke(const GlyphPen& pen, const GlyphPath& path, GlyphTaper taper = {});

    // Ovals by their outer edge.
    void ring(const GlyphPen& pen, const GlyphBox& outer);
    void disc(const GlyphBox& box);

    // Two slanting strokes from the outer corners at `open` that meet in a
    // point cut off to `flat` at `apex`, like a V.
    void vee(const GlyphPen& pen,
             float left,
             float right,
             float open,
             float apex,
             float flat);

    // Half a turn around the middle of a box from the origin.
    void turnOver(float width, float height);

    void add(const GlyphDrawing& other, float scale, EACPModels::Vec2 offset);

    // Counter-clockwise with y up, holes clockwise.
    const Outlines& getOutlines() const { return outlines; }

private:
    Outlines outlines;
};

// The horizontal width of a stroke that leans from one point to the other.
float levelWidth(const GlyphPen& pen, EACPModels::Vec2 from, EACPModels::Vec2 to);
} // namespace Avenger
