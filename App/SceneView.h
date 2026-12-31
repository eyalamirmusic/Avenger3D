#pragma once

#include "Film/Core/TakeRenderer.h"

#include <eacp/GPU/GPU.h>
#include <eacp/Graphics/Graphics.h>

#include <optional>

namespace Avenger
{
// Draws one take at one film time, in a window or off-screen: the placeholder
// take until it is told otherwise.
class SceneView final : public eacp::GPU::GPUView
{
public:
    SceneView();

    // False when the take's stage does not exist.
    bool setTake(const Take& take);

    // In seconds.
    void setFilmTime(double seconds);

    // Draws the target of a crop (cropTargetFor), whose shape the view has to
    // have. Without one, the native frame cropped to the view's shape.
    void setCrop(const std::optional<CropWindow>& window,
                 CropMethod method = CropMethod::Exact);

    void render(eacp::GPU::Frame& frame) override;

private:
    TakeRenderer renderer;
    std::optional<CropWindow> crop;
    CropMethod cropMethod = CropMethod::Exact;
    double filmTime = 0.0;
};
} // namespace Avenger
