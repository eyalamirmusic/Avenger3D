#pragma once

#include <EACPModels/Common.h>

#include <vector>

// Turns outlines into how much of each pixel they cover. Everything here is in
// pixels, y down.
namespace Avenger
{
using Points = std::vector<EACPModels::Vec2>;

// Closed loops. Where they overlap they add up when they run the same way round
// and cut holes when they run opposite ways.
using Outlines = std::vector<Points>;

// How much of each pixel of a rectangle is covered, 0 to 1. A canvas's worth of
// room is `width` by `height`; outside `left`, `top` and the mask's own size,
// nothing is.
class CoverageMask
{
public:
    CoverageMask() = default;
    CoverageMask(int left, int top, int width, int height);

    // Holding the points and `margin` around them, cut to the canvas.
    static CoverageMask around(const Outlines& outlines,
                               float margin,
                               int canvasWidth,
                               int canvasHeight);

    bool isEmpty() const { return width <= 0 || height <= 0; }

    float* row(int y) { return values.data() + index(y); }
    const float* row(int y) const { return values.data() + index(y); }

    // Exact areas, joined to what is there.
    void addFill(const Outlines& outlines);

    // Each outline by itself, along with the holes that follow it. Outlines
    // that share an edge then stay as soft there as one alone.
    void addPieces(const Outlines& outlines);

    // A line of this width with round ends and corners through the points.
    void addStroke(const Points& points, float strokeWidth, bool closed);

    // Leaves only what the other, equally large, mask does not cover.
    void cutOut(const CoverageMask& other);

    // Spreads it out by a Gaussian of this standard deviation.
    void blur(float sigma);

    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;

private:
    std::size_t index(int y) const
    {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width);
    }

    void addSegment(EACPModels::Vec2 from, EACPModels::Vec2 to, float radius);

    std::vector<float> values;
};

enum class BlurEdges
{
    // Nothing beyond the edge, or the edge's own values for ever.
    Empty,
    Stretched
};

// Blurs width by height values in place.
void gaussianBlur(std::vector<float>& values,
                  int width,
                  int height,
                  float sigma,
                  BlurEdges edges);
} // namespace Avenger
