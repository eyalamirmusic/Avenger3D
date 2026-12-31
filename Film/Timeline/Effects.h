#pragma once

#include <optional>
#include <string>
#include <vector>

// What the original's editor did to single panels, on top of plain cuts.
namespace Avenger
{
enum class Easing
{
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut
};

// When an effect goes from nothing to all of it, in seconds of film. It may
// begin before its panel is on screen or end after it. As it is by default, the
// effect is complete all the time.
struct EffectTime
{
    // 0 until the start, 1 from the end on.
    float progressAt(double time) const;

    double start = 0.0;
    double end = 0.0;
    Easing easing = Easing::Linear;
};

// The panel's opacity goes from one level to another, and keeps it.
struct Fade
{
    EffectTime time;
    float from = 1.f;
    float to = 0.f;
};

enum class WipeKind
{
    // Upright slats, opening from their left edges.
    Blinds,

    // A box with the canvas's shape growing out of a corner of it.
    Box,

    // A slanted line crossing the canvas, from a corner to the opposite one.
    Diagonal
};

enum class Corner
{
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight
};

// A shape that grows until it covers the whole canvas, not only the panel. The
// panel is gone where the shape is, or with `reveals` is only there.
struct Wipe
{
    WipeKind kind = WipeKind::Box;
    EffectTime time;
    bool reveals = false;

    // Not for blinds.
    Corner corner = Corner::TopLeft;

    // For blinds: how many there are across the canvas.
    int slats = 16;

    // For blinds. 0 opens all slats together; at 1 the rightmost slat starts
    // when the leftmost is open.
    float stagger = 0.f;

    // For blinds: how many slats' width they travel to the right meanwhile.
    float drift = 0.f;
};

enum class BlendKind
{
    Normal,

    // The brighter of the panel and what is below it, for each colour.
    Lighten,

    // The sum of both.
    Add
};

// Applies from its start on.
struct Blend
{
    BlendKind kind = BlendKind::Normal;
    EffectTime time;

    // The brightest the panel's own colours can be; anything above is cut off.
    float whiteClip = 1.f;
};

enum class MaskShape
{
    // Darkens everything outside an ellipse.
    Ellipse,

    // Darkens a strip along one edge of the panel.
    Cap
};

enum class PanelEdge
{
    Top,
    Bottom,
    Left,
    Right
};

// Darkens a part of the panel. Lengths are canvas pixels from the panel's top
// left corner, as it is seen: after its mirroring and turning.
struct Mask
{
    MaskShape shape = MaskShape::Ellipse;
    EffectTime time;

    // For an ellipse.
    float centreX = 0.f;
    float centreY = 0.f;
    float radiusX = 0.f;
    float radiusY = 0.f;

    // Clockwise.
    float degrees = 0.f;

    // For a cap: the edge it lies along and how far it reaches from there.
    PanelEdge edge = PanelEdge::Top;
    float depth = 0.f;

    // The width of the soft edge, as a share of the radii or the depth. Its
    // middle is on the shape's outline.
    float feather = 0.1f;

    // What is left of the brightness and of the colour in the dark part.
    float level = 0.f;
    float saturation = 1.f;
};

// Multiplies the panel's colours.
struct Multiply
{
    EffectTime time;
    float red = 1.f;
    float green = 1.f;
    float blue = 1.f;
};

// As written down. Continuity does not depend on it.
struct PanelEffects
{
    std::vector<Fade> fades;
    std::optional<Wipe> wipe;
    std::optional<Blend> blend;
    std::optional<Mask> mask;
    std::optional<Multiply> multiply;
};

struct ActiveWipe
{
    Wipe wipe;
    float progress = 0.f;
};

// PanelEffects at one time, with all that depends on time worked out.
struct ActiveEffects
{
    // Nothing but the panel's opacity changes how it is drawn.
    bool isPlain() const;

    std::optional<ActiveWipe> wipe;
    BlendKind blend = BlendKind::Normal;
    float whiteClip = 1.f;

    // Its level and saturation are those of this time.
    std::optional<Mask> mask;

    float red = 1.f;
    float green = 1.f;
    float blue = 1.f;
};

// The fades alone: they belong to the panel's opacity.
float fadeAt(const PanelEffects& effects, double time);

ActiveEffects effectsAt(const PanelEffects& effects, double time);

// What is wrong with them, for a panel that is on screen from start to end.
std::vector<std::string>
    problemsWith(const PanelEffects& effects, double start, double end);
} // namespace Avenger
