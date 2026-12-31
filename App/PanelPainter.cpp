#include "App/PanelPainter.h"

#include "Film/Compose/MaskRows.h"

#include <algorithm>

namespace Avenger
{
namespace GPU = eacp::GPU;
using eacp::Array;
using eacp::Graphics::Color;

namespace
{
struct CornerVertex
{
    float corner[2];
};

constexpr CornerVertex unitQuad[] = {{{0.f, 0.f}},
                                     {{1.f, 0.f}},
                                     {{1.f, 1.f}},
                                     {{0.f, 0.f}},
                                     {{1.f, 1.f}},
                                     {{0.f, 1.f}}};

GPU::Texture makeWhitePixel()
{
    constexpr unsigned char pixel[] = {255, 255, 255, 255};
    return GPU::Device::shared().makeTexture({.width = 1, .height = 1}, pixel);
}

// For colours already multiplied by their opacity. The canvas stays opaque.
GPU::BlendState blendStateOf(BlendKind blend)
{
    auto isMix = blend == BlendKind::Normal;

    return {.enabled = true,
            .sourceColor = GPU::BlendFactor::One,
            .destinationColor = isMix ? GPU::BlendFactor::OneMinusSourceAlpha
                                      : GPU::BlendFactor::One,
            .colorOperation = blend == BlendKind::Lighten
                                  ? GPU::BlendOperation::Max
                                  : GPU::BlendOperation::Add,
            .sourceAlpha = GPU::BlendFactor::Zero,
            .destinationAlpha = GPU::BlendFactor::One};
}

// Where the image goes, and which part of it.
void place(auto& program,
           const PixelSize& picture,
           const GPU::Texture& image,
           const CropWindow& window,
           const PanelQuad& quad)
{
    program.pictureSize = Array {static_cast<float>(picture.width),
                                 static_cast<float>(picture.height)};
    program.origin = Array {quad.origin.x, quad.origin.y};
    program.edgeX = Array {quad.edgeX.x, quad.edgeX.y};
    program.edgeY = Array {quad.edgeY.x, quad.edgeY.y};
    program.windowOrigin = Array {window.centreX - window.width * 0.5f,
                                  window.centreY - window.height * 0.5f};
    program.windowSize = Array {window.width, window.height};
    program.image = image;
}

void setWipe(PanelEffectProgram& program, const std::optional<ActiveWipe>& active)
{
    auto [wipe, progress] = active.value_or(ActiveWipe {});
    auto isKind = [&](WipeKind kind)
    { return active && wipe.kind == kind ? 1.f : 0.f; };
    auto isRight =
        wipe.corner == Corner::TopRight || wipe.corner == Corner::BottomRight;
    auto isBottom =
        wipe.corner == Corner::BottomLeft || wipe.corner == Corner::BottomRight;
    auto slat = canvasWidth / static_cast<float>(wipe.slats);

    program.wipeKind = Array {isKind(WipeKind::Blinds),
                              isKind(WipeKind::Box),
                              isKind(WipeKind::Diagonal)};
    program.wipeCorner =
        Array {isRight ? canvasWidth : 0.f, isBottom ? canvasHeight : 0.f};
    program.wipeState = Array {progress, wipe.reveals ? 1.f : 0.f};
    program.blinds = Array {slat, slat * wipe.drift * progress, wipe.stagger};
}

void setMask(PanelEffectProgram& program,
             const std::optional<Mask>& active,
             const PanelRect& panel)
{
    // Without a mask its dark part is as bright as the rest.
    auto mask = active.value_or(Mask {.radiusX = 1.f, .radiusY = 1.f, .level = 1.f});
    auto rows = maskRows(mask, panel);

    program.maskX = Array {rows.x[0], rows.x[1], rows.x[2]};
    program.maskY = Array {rows.y[0], rows.y[1], rows.y[2]};
    program.maskState = Array {std::max(mask.feather * 0.5f, 1e-4f),
                               mask.shape == MaskShape::Cap ? 1.f : 0.f,
                               mask.level,
                               mask.saturation};
}

void setEffects(PanelEffectProgram& program, const PanelEffectLayout& layout)
{
    const auto& [effects, canvas, normalised] = layout;
    auto panel = PanelRect {normalised.x * canvasWidth,
                            normalised.y * canvasHeight,
                            normalised.w * canvasWidth,
                            normalised.h * canvasHeight};

    program.canvas = Array {static_cast<float>(canvas.x),
                            static_cast<float>(canvas.y),
                            static_cast<float>(canvas.width) / canvasWidth};
    program.panelOrigin = Array {panel.x, panel.y};
    program.whiteClip = effects.whiteClip;
    setWipe(program, effects.wipe);
    setMask(program, effects.mask, panel);
}
} // namespace

PanelEffectProgram::PanelEffectProgram(BlendKind blend)
{
    image.sampling.filter = GPU::TextureFilter::Linear;
    compile();
    setVertices(unitQuad);
    prepare({.colorFormat = GPU::PixelFormat::BGRA8Unorm,
             .blend = blendStateOf(blend)});
}

GPU::Float PanelEffectProgram::wipeAt(const GPU::Float2& point)
{
    auto progress = wipeState.x();

    auto shifted = point.x() - blinds.y();
    auto slatLeft = floor(shifted / blinds.x()) * blinds.x();
    auto slatOnCanvas = max(slatLeft + blinds.y(), 0.f) / canvasWidth;
    auto open = clamp(progress * (1.f + blinds.z()) - blinds.z() * slatOnCanvas,
                      0.f,
                      1.f);
    auto inBlinds = 1.f - step(open * blinds.x(), shifted - slatLeft);

    auto across = abs(point.x() - wipeCorner.x()) / canvasWidth;
    auto down = abs(point.y() - wipeCorner.y()) / canvasHeight;
    auto inBox = 1.f - step(progress, max(across, down));
    auto inDiagonal = 1.f - step(progress * 2.f, across + down);

    return wipeKind.x() * inBlinds + wipeKind.y() * inBox
           + wipeKind.z() * inDiagonal;
}

GPU::Float PanelEffectProgram::maskAt(const GPU::Float2& point)
{
    auto x = maskX.x() * point.x() + maskX.y() * point.y() + maskX.z();
    auto y = maskY.x() * point.x() + maskY.y() * point.y() + maskY.z();
    auto outside = smoothstep(
        1.f - maskState.x(), 1.f + maskState.x(), sqrt(x * x + y * y));

    return mix(outside, 1.f - outside, maskState.y());
}

void PanelEffectProgram::define()
{
    auto corner = vertexInput(&CornerVertex::corner);

    auto place = origin + corner.x() * edgeX + corner.y() * edgeY;
    setPosition(float4(place.x() / pictureSize.x() * 2.f - 1.f,
                       1.f - place.y() / pictureSize.y() * 2.f,
                       0.f,
                       1.f));

    auto point = varying(float2((place.x() - canvas.x()) / canvas.z(),
                                (place.y() - canvas.y()) / canvas.z()));
    auto texel = sample(image, varying(windowOrigin + corner * windowSize));

    auto graded = float3(min(texel.x() * tint.x(), whiteClip),
                         min(texel.y() * tint.y(), whiteClip),
                         min(texel.z() * tint.z(), whiteClip));

    auto dark = maskAt(point - panelOrigin);
    auto grey =
        graded.x() * 0.299f + graded.y() * 0.587f + graded.z() * 0.114f;
    auto saturation = mix(1.f, maskState.w(), dark);
    auto level = mix(1.f, maskState.z(), dark);
    auto colour = (grey + (graded - grey) * saturation) * level;

    auto wiped = wipeAt(point);
    auto opacity = tint.w() * mix(1.f - wiped, wiped, wipeState.y());
    setFragment(float4(colour * opacity, opacity));
}

PanelProgram::PanelProgram()
{
    image.sampling.filter = GPU::TextureFilter::Linear;
    compile();
}

void PanelProgram::define()
{
    auto corner = vertexInput(&CornerVertex::corner);

    auto place = origin + corner.x() * edgeX + corner.y() * edgeY;
    setPosition(float4(place.x() / pictureSize.x() * 2.f - 1.f,
                       1.f - place.y() / pictureSize.y() * 2.f,
                       0.f,
                       1.f));

    // The renderer's alpha means nothing here: a panel is as solid as its tint.
    auto colour = sample(image, varying(windowOrigin + corner * windowSize));
    setFragment(float4(colour.x() * tint.x(),
                       colour.y() * tint.y(),
                       colour.z() * tint.z(),
                       tint.w()));
}

PanelPainter::PanelPainter()
    : white(makeWhitePixel())
{
    program.setVertices(unitQuad);
    program.prepare(1,
                    false,
                    GPU::PrimitiveTopology::Triangles,
                    GPU::BlendMode::AlphaBlend,
                    GPU::PixelFormat::BGRA8Unorm);
}

void PanelPainter::drawImage(GPU::RenderPass& pass,
                             const PixelSize& picture,
                             const GPU::Texture& image,
                             const CropWindow& window,
                             const PanelQuad& quad,
                             float opacity)
{
    draw(pass, picture, image, window, quad, Color {1.f, 1.f, 1.f, opacity});
}

void PanelPainter::drawFlat(GPU::RenderPass& pass,
                            const PixelSize& picture,
                            const PanelQuad& quad,
                            const Color& colour)
{
    draw(pass, picture, white, {}, quad, colour);
}

void PanelPainter::draw(GPU::RenderPass& pass,
                        const PixelSize& picture,
                        const GPU::Texture& image,
                        const CropWindow& window,
                        const PanelQuad& quad,
                        const Color& tint)
{
    place(program, picture, image, window, quad);
    program.tint = Array {tint.r, tint.g, tint.b, tint.a};
    pass.draw(program);
}

PanelEffectProgram& PanelPainter::programFor(BlendKind blend)
{
    if (blend == BlendKind::Lighten)
        return lighten;

    return blend == BlendKind::Add ? add : normal;
}

void PanelPainter::drawImage(GPU::RenderPass& pass,
                             const PixelSize& picture,
                             const GPU::Texture& image,
                             const CropWindow& window,
                             const PanelQuad& quad,
                             float opacity,
                             const PanelEffectLayout& layout)
{
    const auto& effects = layout.effects;
    auto& chosen = programFor(effects.blend);

    place(chosen, picture, image, window, quad);
    chosen.tint = Array {effects.red, effects.green, effects.blue, opacity};
    setEffects(chosen, layout);
    pass.draw(chosen);
}

void PanelPainter::drawFlat(GPU::RenderPass& pass,
                            const PixelSize& picture,
                            const PanelQuad& quad,
                            const Color& colour,
                            const PanelEffectLayout& layout)
{
    const auto& effects = layout.effects;
    auto& chosen = programFor(effects.blend);

    place(chosen, picture, white, {}, quad);
    chosen.tint = Array {colour.r * effects.red,
                         colour.g * effects.green,
                         colour.b * effects.blue,
                         colour.a};
    setEffects(chosen, layout);
    pass.draw(chosen);
}
} // namespace Avenger
