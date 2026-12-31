#pragma once

#include "Film/Core/Crop.h"
#include "Film/Core/Stage.h"

#include <EACPModelsRender/EACPModelsRender.h>

#include <optional>
#include <string>

namespace Avenger
{
// The look as the renderer's options, for a picture `height` pixels tall drawn
// with `camera`, a crop of `native`.
EACPModels::Render::RenderOptions
    renderOptionsFor(const Look& look,
                     const CameraPose& native,
                     const EACPModels::SceneCamera& camera,
                     float stageEnvironment,
                     int height,
                     double filmTime);

struct StageOnGpu;

enum class RenderQuality
{
    // Stills and rendered films.
    Final,

    // Playback in time with the music: coarser traced light, with a quarter of
    // the bounced rays, and nothing that is slow to make for a new panel.
    Live
};

// Draws one take at a time. Every panel on screen needs one of its own, for the
// renderer in it keeps the frames before; they share the stages' GPU copies,
// which each lights its own way as it draws. A sudden change of the lights
// within a take starts those frames afresh by itself (isLightingCut).
class TakeRenderer
{
public:
    explicit TakeRenderer(RenderQuality qualityToUse = RenderQuality::Final)
        : quality(qualityToUse)
    {
    }

    // False, changing nothing, when the take's stage does not exist. A change
    // of take is a cut: nothing of the frames before is blended in.
    bool setTake(const Take& takeToShow);

    // Another cut: a jump in film time or to another crop.
    void cut();

    // Fills the frame, or the texture it is redirected to, whose size is the
    // panel's times cropTargetFor(crop, method).scale; the panel then shows
    // that target's window.
    void render(eacp::GPU::Frame& frame,
                double filmTime,
                const CropWindow& crop,
                CropMethod method = CropMethod::Exact);

    // The native frame, cropped about its middle to the frame's shape.
    void render(eacp::GPU::Frame& frame, double filmTime);

    // Draws the whole stage, seen or not, and then cuts: every shader that a
    // take on it can need is made now, and not when it comes into view.
    void warmUp(eacp::GPU::Frame& frame, double filmTime, const CropWindow& crop);

    const std::string& getStageId() const { return take.stage; }

private:
    RenderQuality quality;
    bool drawsUnseen = false;
    Take take;
    const BuiltStage* stage = nullptr;
    StageOnGpu* gpuStage = nullptr;
    std::optional<StageLighting> lastLighting;
    EACPModels::Render::PoseDeformation pose;
    EACPModels::Render::Renderer renderer;
};
} // namespace Avenger
