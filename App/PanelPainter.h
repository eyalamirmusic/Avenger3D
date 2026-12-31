#pragma once

#include "Film/Compose/PanelLayout.h"

#include <eacp/GPU/GPU.h>

namespace Avenger
{
struct PanelProgram final : eacp::GPU::ShaderProgram
{
    PanelProgram();

    void define() override;

    // The picture's size and the quad in it, in pixels.
    eacp::GPU::Uniform<eacp::GPU::Float2> pictureSize;
    eacp::GPU::Uniform<eacp::GPU::Float2> origin;
    eacp::GPU::Uniform<eacp::GPU::Float2> edgeX;
    eacp::GPU::Uniform<eacp::GPU::Float2> edgeY;

    // The part of the image that fills the quad, 0 to 1.
    eacp::GPU::Uniform<eacp::GPU::Float2> windowOrigin;
    eacp::GPU::Uniform<eacp::GPU::Float2> windowSize;

    eacp::GPU::Uniform<eacp::GPU::Float4> tint;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> image;

    EACP_SHADER(pictureSize,
                origin,
                edgeX,
                edgeY,
                windowOrigin,
                windowSize,
                tint,
                image)
};

// The same with ActiveEffects. Its colours are multiplied by its opacity, which
// every blend below needs.
struct PanelEffectProgram final : eacp::GPU::ShaderProgram
{
    explicit PanelEffectProgram(BlendKind blend);

    void define() override;

    // How much of the wipe's shape is over a point of the canvas: 0 or 1.
    eacp::GPU::Float wipeAt(const eacp::GPU::Float2& point);

    // How far into the mask's dark part a point of the panel is, 0 to 1.
    eacp::GPU::Float maskAt(const eacp::GPU::Float2& point);

    // As in PanelProgram.
    eacp::GPU::Uniform<eacp::GPU::Float2> pictureSize;
    eacp::GPU::Uniform<eacp::GPU::Float2> origin;
    eacp::GPU::Uniform<eacp::GPU::Float2> edgeX;
    eacp::GPU::Uniform<eacp::GPU::Float2> edgeY;
    eacp::GPU::Uniform<eacp::GPU::Float2> windowOrigin;
    eacp::GPU::Uniform<eacp::GPU::Float2> windowSize;
    eacp::GPU::Uniform<eacp::GPU::Float4> tint;
    eacp::GPU::Uniform<eacp::GPU::Texture2D> image;

    // The canvas's top left corner in the picture and its pixels per canvas
    // pixel; the panel's top left corner on the canvas.
    eacp::GPU::Uniform<eacp::GPU::Float3> canvas;
    eacp::GPU::Uniform<eacp::GPU::Float2> panelOrigin;

    // 1 for the wipe's kind, in the order of WipeKind; all 0 without a wipe.
    eacp::GPU::Uniform<eacp::GPU::Float3> wipeKind;
    eacp::GPU::Uniform<eacp::GPU::Float2> wipeCorner;

    // Progress, and 1 when the shape shows the panel.
    eacp::GPU::Uniform<eacp::GPU::Float2> wipeState;

    // Slat width and travel in canvas pixels, and stagger.
    eacp::GPU::Uniform<eacp::GPU::Float3> blinds;

    // Two rows that take a panel point to the ellipse's unit circle, or to the
    // share of the cap's depth in x and 0 in y.
    eacp::GPU::Uniform<eacp::GPU::Float3> maskX;
    eacp::GPU::Uniform<eacp::GPU::Float3> maskY;

    // Half the feather, 1 for a cap, level and saturation.
    eacp::GPU::Uniform<eacp::GPU::Float4> maskState;

    // Below it no colour is cut off.
    eacp::GPU::Uniform<eacp::GPU::Float> whiteClip;

    EACP_SHADER(pictureSize,
                origin,
                edgeX,
                edgeY,
                windowOrigin,
                windowSize,
                tint,
                image,
                canvas,
                panelOrigin,
                wipeKind,
                wipeCorner,
                wipeState,
                blinds,
                maskX,
                maskY,
                maskState,
                whiteClip)
};

// A panel's effects and where it is, for effects that are laid out in canvas
// pixels.
struct PanelEffectLayout
{
    const ActiveEffects& effects;
    PixelRect canvas;
    NormalisedRect panel;
};

// Draws panels into a pass of one sample a pixel. The textures have to live
// until the pass has ended.
class PanelPainter
{
public:
    PanelPainter();

    // For panels whose effects are plain. Those that follow draw the others.
    void drawImage(eacp::GPU::RenderPass& pass,
                   const PixelSize& picture,
                   const eacp::GPU::Texture& image,
                   const CropWindow& window,
                   const PanelQuad& quad,
                   float opacity);

    void drawFlat(eacp::GPU::RenderPass& pass,
                  const PixelSize& picture,
                  const PanelQuad& quad,
                  const eacp::Graphics::Color& colour);

    void drawImage(eacp::GPU::RenderPass& pass,
                   const PixelSize& picture,
                   const eacp::GPU::Texture& image,
                   const CropWindow& window,
                   const PanelQuad& quad,
                   float opacity,
                   const PanelEffectLayout& layout);

    void drawFlat(eacp::GPU::RenderPass& pass,
                  const PixelSize& picture,
                  const PanelQuad& quad,
                  const eacp::Graphics::Color& colour,
                  const PanelEffectLayout& layout);

private:
    PanelEffectProgram& programFor(BlendKind blend);
    void draw(eacp::GPU::RenderPass& pass,
              const PixelSize& picture,
              const eacp::GPU::Texture& image,
              const CropWindow& window,
              const PanelQuad& quad,
              const eacp::Graphics::Color& tint);

    PanelProgram program;
    PanelEffectProgram normal {BlendKind::Normal};
    PanelEffectProgram lighten {BlendKind::Lighten};
    PanelEffectProgram add {BlendKind::Add};
    eacp::GPU::Texture white;
};
} // namespace Avenger
