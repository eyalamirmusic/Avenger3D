#pragma once

#include "Film/Core/StageBuilder.h"
#include "Film/Kit/Canvas/Canvas.h"

#include <string>

namespace Avenger
{
// A canvas as StageBuilder::texture() takes it, with srgb true.
EACPModels::ImageData toImage(const Canvas& canvas, const std::string& name);

// Into a texture slot, without wrapping round at the edges.
EACPModels::TextureSlot canvasTexture(StageBuilder& builder,
                                      const Canvas& canvas,
                                      const std::string& name);

// The canvas as print on an opaque surface. Transparent parts show the canvas's
// colour there, so fill the background with the surface's own.
MaterialHandle printMaterial(StageBuilder& builder,
                             const std::string& name,
                             const Canvas& canvas,
                             float roughness = 0.8f);

// The same with its transparent parts left out, to lay just in front of a
// surface: a logo on cloth, a decal.
MaterialHandle decalMaterial(StageBuilder& builder,
                             const std::string& name,
                             const Canvas& canvas,
                             float roughness = 0.8f);

// A picture that glows by itself, and how brightly: at 1, white is as bright as
// a white wall that is lit just right for exposure 1.
struct ScreenImage
{
    EACPModels::ImageData image;
    float brightness = 1.f;
};

ScreenImage
    toScreenImage(const Canvas& canvas, const std::string& name, float brightness = 1.f);

// A dark glossy pane with the picture shining through it.
MaterialHandle screenMaterial(StageBuilder& builder, ScreenImage screen);

// An upright rectangle around the origin facing +Z, metres, that shows a whole
// canvas the right way up.
EACPModels::Primitive makePanel(float width, float height);

// Writes a PNG, for looking at a canvas without rendering a stage. Throws when
// it cannot.
void savePng(const Canvas& canvas, const std::string& path);
} // namespace Avenger
