#include "Film/Kit/Canvas/CanvasSurface.h"

#include <EACPModels/Procedural/Quads.h>

#include <eacp/Graphics/Image/Image.h>

#include <algorithm>
#include <utility>

namespace Avenger
{
namespace
{
EACPModels::Sampler clampedSampler()
{
    auto sampler = EACPModels::Sampler {};
    sampler.wrapS = EACPModels::Wrap::ClampToEdge;
    sampler.wrapT = EACPModels::Wrap::ClampToEdge;
    return sampler;
}

EACPModels::Material printed(StageBuilder& builder,
                             const std::string& name,
                             const Canvas& canvas,
                             float roughness)
{
    auto material = EACPModels::Material {};
    material.name = name;
    material.metallicFactor = 0.f;
    material.roughnessFactor = roughness;
    material.baseColourTexture = canvasTexture(builder, canvas, name);
    return material;
}
} // namespace

EACPModels::ImageData toImage(const Canvas& canvas, const std::string& name)
{
    auto bytes = canvas.toBytes();
    auto image = EACPModels::ImageData {};
    image.name = name;
    image.width = canvas.getPixelWidth();
    image.height = canvas.getPixelHeight();
    image.rgba.resize(static_cast<int>(bytes.size()));
    std::copy(bytes.begin(), bytes.end(), image.rgba.begin());
    return image;
}

EACPModels::TextureSlot canvasTexture(StageBuilder& builder,
                                      const Canvas& canvas,
                                      const std::string& name)
{
    return builder.texture(toImage(canvas, name), true, clampedSampler());
}

MaterialHandle printMaterial(StageBuilder& builder,
                             const std::string& name,
                             const Canvas& canvas,
                             float roughness)
{
    return builder.material(printed(builder, name, canvas, roughness));
}

MaterialHandle decalMaterial(StageBuilder& builder,
                             const std::string& name,
                             const Canvas& canvas,
                             float roughness)
{
    auto material = printed(builder, name, canvas, roughness);
    material.alphaMode = EACPModels::AlphaMode::Blend;
    return builder.material(std::move(material));
}

ScreenImage toScreenImage(const Canvas& canvas, const std::string& name, float brightness)
{
    return {toImage(canvas, name), brightness};
}

MaterialHandle screenMaterial(StageBuilder& builder, ScreenImage screen)
{
    auto material = EACPModels::Material {};
    material.name = screen.image.name;
    material.baseColourFactor = {0.01f, 0.01f, 0.012f, 1.f};
    material.metallicFactor = 0.f;
    material.roughnessFactor = 0.08f;
    material.emissiveFactor = {1.f, 1.f, 1.f};
    material.emissiveStrength = screen.brightness;
    material.emissiveTexture =
        builder.texture(std::move(screen.image), true, clampedSampler());
    return builder.material(std::move(material));
}

EACPModels::Primitive makePanel(float width, float height)
{
    auto panel = EACPModels::Primitive {};
    EACPModels::appendParallelogram(panel,
                                    {-0.5f * width, -0.5f * height, 0.f},
                                    {width, 0.f, 0.f},
                                    {0.f, height, 0.f});

    // Pictures start at the top left.
    for (auto& vertex: panel.vertices)
        vertex.uv0.y = 1.f - vertex.uv0.y;

    return panel;
}

void savePng(const Canvas& canvas, const std::string& path)
{
    auto bytes = canvas.toBytes();
    auto pixels = eacp::Graphics::ImageData {};
    pixels.resize(static_cast<int>(bytes.size()));
    std::copy(bytes.begin(), bytes.end(), pixels.begin());

    auto image = eacp::Graphics::Image {
        canvas.getPixelWidth(), canvas.getPixelHeight(), std::move(pixels)};
    image.save(path, eacp::Graphics::ImageFormat::png);
}
} // namespace Avenger
