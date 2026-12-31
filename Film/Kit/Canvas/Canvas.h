#pragma once

#include "Film/Kit/Canvas/CanvasText.h"
#include "Film/Kit/Canvas/Paint.h"

#include <cstdint>
#include <string_view>
#include <vector>

namespace Avenger
{
struct Box2
{
    float x = 0.f;
    float y = 0.f;
    float width = 0.f;
    float height = 0.f;

    Vec2 centre() const { return {x + width * 0.5f, y + height * 0.5f}; }

    // Smaller by this much on every side; larger below 0.
    Box2 inset(float amount) const
    {
        return {x + amount, y + amount, width - 2.f * amount, height - 2.f * amount};
    }
};

// Points of a smooth curve that runs through all of these.
Points smoothCurve(const Points& through, bool closed);

struct PlaceOptions
{
    // Clockwise around the box's middle, in degrees.
    float rotation = 0.f;

    // Multiplies the picture's colours and alpha.
    Rgba tint {1.f, 1.f, 1.f, 1.f};
};

struct GrainOptions
{
    // Both are shares of the brightness: fine speckles, and soft blotches as of
    // uneven ink.
    float speckle = 0.06f;
    float blotches = 0.05f;

    // How large a speckle is, in the canvas's units; blotches are 24 times it.
    // At least a pixel.
    float size = 1.f;
    std::uint32_t seed = 1;
};

// A picture to draw on, y down from the top left. Drawing blends over what is
// there, in sRGB like design tools do, with soft edges.
class Canvas
{
public:
    // In pixels. Drawing takes units of `pixelsPerUnit` pixels: 1.6 draws a
    // design made for 1280x720 on 2048x1152 pixels. Starts out transparent.
    Canvas(int pixelWidth, int pixelHeight, float pixelsPerUnit = 1.f);

    // In the canvas's units.
    float getWidth() const;
    float getHeight() const;
    Box2 getBounds() const { return {0.f, 0.f, getWidth(), getHeight()}; }

    int getPixelWidth() const { return pixelWidth; }
    int getPixelHeight() const { return pixelHeight; }
    float getPixelsPerUnit() const { return scale; }

    // An empty canvas like this one, for a part to blur or shade by itself.
    Canvas makeLayer() const { return {pixelWidth, pixelHeight, scale}; }

    // Replaces everything. To leave a print's surroundings transparent, clear
    // to the print's colour with alpha 0: that keeps dark rims off its edges.
    void clear(const Rgba& colour);

    void fillRect(const Box2& box, const Paint& paint);
    void fillRoundedRect(const Box2& box, float radius, const Paint& paint);
    void fillCircle(Vec2 centre, float radius, const Paint& paint);
    void fillEllipse(const Box2& box, const Paint& paint);

    // Concave ones too. A path that crosses itself fills its loops.
    void fillPolygon(const Points& points, const Paint& paint);

    // The closed smooth curve through the points.
    void fillCurve(const Points& through, const Paint& paint);

    // Lines are centred on the shape's edge.
    void strokeRect(const Box2& box, float lineWidth, const Paint& paint);
    void strokeRoundedRect(const Box2& box,
                           float radius,
                           float lineWidth,
                           const Paint& paint);
    void strokeCircle(Vec2 centre, float radius, float lineWidth, const Paint& paint);
    void strokeEllipse(const Box2& box, float lineWidth, const Paint& paint);

    // With round ends and corners.
    void drawLine(Vec2 from, Vec2 to, float lineWidth, const Paint& paint);
    void drawPolyline(const Points& points,
                      float lineWidth,
                      const Paint& paint,
                      bool closed = false);
    void drawCurve(const Points& through,
                   float lineWidth,
                   const Paint& paint,
                   bool closed = false);

    void drawText(std::string_view text,
                  Vec2 position,
                  float size,
                  const Paint& paint,
                  const TextOptions& options = {});

    // The whole of another canvas, stretched to the box.
    void drawCanvas(const Canvas& picture,
                    const Box2& box,
                    const PlaceOptions& options = {});

    // A soft copy, in one colour, of whatever a layer of this canvas's size
    // shows: a shadow when dark and offset, a glow when bright. Draw the layer
    // itself afterwards. The blur is how far the edge fades to each side.
    void drawShadow(const Canvas& layer,
                    const Rgba& colour,
                    float blur,
                    Vec2 offset = {});

    // The same for a rounded rectangle.
    void drawBoxShadow(const Box2& box,
                       float radius,
                       const Rgba& colour,
                       float blur,
                       Vec2 offset = {});

    // Blurs everything drawn so far.
    void blur(float radius);

    // Uneven ink on everything drawn so far, the same every time.
    void addGrain(const GrainOptions& options = {});

    // By pixel, from the top left; transparent black outside.
    Rgba getPixel(int x, int y) const;

    // Straight alpha, four bytes a pixel, rows from the top.
    std::vector<std::uint8_t> toBytes() const;

private:
    void fill(const Outlines& outlines, const Paint& paint);
    void stroke(const Points& points, float lineWidth, const Paint& paint, bool closed);
    void paintThrough(const CoverageMask& mask, const Paint& paint);
    Points inPixels(const Points& points) const;
    Canvas halved() const;

    Rgba* row(int y);
    const Rgba* row(int y) const;

    int pixelWidth = 0;
    int pixelHeight = 0;
    float scale = 1.f;
    std::vector<Rgba> pixels;
};
} // namespace Avenger
